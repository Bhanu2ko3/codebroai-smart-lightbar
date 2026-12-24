#!/usr/bin/env python3
"""CodeBro LightBar Pro — Real-Time Music & System Audio Beat Sync (UDP).

Captures live system audio output on Ubuntu/Linux PipeWire via `pw-record`
(no microphone or external pip packages needed!) and streams 50 FPS
Bass / Mids / Treble reactive lighting to the ESP32 LightBar over UDP (port 21324).
"""

import argparse
import colorsys
import json
import math
import socket
import struct
import subprocess
import sys
import time
import urllib.request

DEFAULT_HOST = "lightbar.local"
FALLBACK_IP = "192.168.1.18"
DEFAULT_PORT = 21324
DEFAULT_LEDS = 35
SAMPLE_RATE = 16000
CHUNK_SAMPLES = 320  # 20ms chunks -> 50 FPS
NO_PROXY_OPENER = urllib.request.build_opener(urllib.request.ProxyHandler({}))


def resolve_host(host: str) -> str:
    try:
        return socket.gethostbyname(host)
    except socket.gaierror:
        if host == DEFAULT_HOST:
            print(f"[Info] '{host}' blocked by VPN DNS; using fallback IP {FALLBACK_IP}")
            return FALLBACK_IP
        print(f"[Error] Could not resolve '{host}'. Pass --ip <ESP32_IP> directly.")
        sys.exit(1)


def fetch_led_count(ip: str, fallback: int) -> int:
    try:
        with NO_PROXY_OPENER.open(f"http://{ip}/state", timeout=1.5) as resp:
            data = json.loads(resp.read().decode("utf-8"))
            nl = int(data.get("nl", fallback))
            if 1 <= nl <= 150:
                return nl
    except Exception:
        pass
    return fallback


def hsv_to_rgb(h: float, s: float, v: float) -> tuple[int, int, int]:
    r, g, b = colorsys.hsv_to_rgb(h % 1.0, max(0.0, min(1.0, s)), max(0.0, min(1.0, v)))
    return (int(r * 255), int(g * 255), int(b * 255))


def main():
    parser = argparse.ArgumentParser(description="CodeBro LightBar Pro — System Audio Beat Sync")
    parser.add_argument("--ip", default=DEFAULT_HOST, help="ESP32 IP or hostname (default: lightbar.local)")
    parser.add_argument("--port", type=int, default=DEFAULT_PORT, help="UDP port (default: 21324)")
    parser.add_argument("--leds", type=int, default=0, help="Number of WS2812B LEDs (0 = auto-detect)")
    parser.add_argument("--mode", choices=["spectrum", "bass", "fire"], default="spectrum",
                        help="Audio visual mode: spectrum (default), bass, fire")
    parser.add_argument("--sensitivity", type=float, default=1.0, help="Sensitivity multiplier (default: 1.0)")
    parser.add_argument("--debug", action="store_true", help="Print live Bass/Mid/Treble levels")
    args = parser.parse_args()

    target_ip = resolve_host(args.ip)
    if args.leds <= 0:
        args.leds = fetch_led_count(target_ip, DEFAULT_LEDS)

    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)

    cmd = [
        "pw-record",
        "--latency", "20ms",
        "--rate", str(SAMPLE_RATE),
        "--channels", "1",
        "--format", "s16",
        "-P", "{ stream.capture.sink=true }",
        "-",
    ]

    proc = subprocess.Popen(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    chunk_bytes = CHUNK_SAMPLES * 2

    # Strip optional 44-byte WAV header if pw-record emits one
    first = proc.stdout.read(4)
    if first == b"RIFF":
        proc.stdout.read(40)
    elif len(first) < 4:
        err = proc.stderr.read().decode("utf-8", errors="ignore")
        print(f"[Error] pw-record failed to start: {err}")
        sys.exit(1)

    print(f"Audio Beat Sync LIVE ({args.mode}, {args.leds} LEDs) -> {target_ip}:{args.port} (Ctrl+C to stop)", flush=True)

    # 1-pole IIR filter states for Bass (<220Hz), Mids (220-2kHz), Treble (>2kHz)
    lp_bass = 0.0
    lp_mid = 0.0
    alpha_bass = 0.08
    alpha_mid = 0.45

    agc_peak = 800.0
    bass_env = mid_env = treb_env = 0.0
    hue_phase = 0.0
    last_dbg = 0.0
    prev_leds = [(0.0, 0.0, 0.0)] * args.leds

    try:
        while True:
            raw = proc.stdout.read(chunk_bytes)
            if len(raw) < chunk_bytes:
                break

            samples = struct.unpack(f"<{CHUNK_SAMPLES}h", raw)
            b_sq = m_sq = t_sq = 0.0

            for s in samples:
                x = float(s)
                lp_bass += alpha_bass * (x - lp_bass)
                lp_mid += alpha_mid * (x - lp_mid)
                mid_sig = lp_mid - lp_bass
                treb_sig = x - lp_mid
                b_sq += lp_bass * lp_bass
                m_sq += mid_sig * mid_sig
                t_sq += treb_sig * treb_sig

            bass_rms = math.sqrt(b_sq / CHUNK_SAMPLES)
            mid_rms = math.sqrt(m_sq / CHUNK_SAMPLES)
            treb_rms = math.sqrt(t_sq / CHUNK_SAMPLES)

            # Fast attack, slow decay Auto-Gain Control (AGC)
            frame_max = max(bass_rms, mid_rms, treb_rms, 250.0)
            if frame_max > agc_peak:
                agc_peak = agc_peak * 0.7 + frame_max * 0.3
            else:
                agc_peak = max(350.0, agc_peak * 0.992)

            gain = args.sensitivity / agc_peak
            bass_n = min(1.0, (bass_rms * gain) ** 1.35)
            mid_n = min(1.0, (mid_rms * gain) ** 1.25)
            treb_n = min(1.0, (treb_rms * gain) ** 1.20)

            # Smooth envelope (fast attack, silky decay)
            bass_env = bass_n if bass_n > bass_env else bass_env * 0.80 + bass_n * 0.20
            mid_env = mid_n if mid_n > mid_env else mid_env * 0.78 + mid_n * 0.22
            treb_env = treb_n if treb_n > treb_env else treb_env * 0.72 + treb_n * 0.28

            hue_phase = (hue_phase + 0.003 + bass_env * 0.012) % 1.0
            n = args.leds
            half = n / 2.0
            target_leds = [(0, 0, 0)] * n

            if args.mode == "spectrum":
                # Center-out VU + color zones: Bass (center warm), Mids (mid cyan/green), Treble (outer violet/white)
                for i in range(n):
                    dist = abs((i + 0.5) - half) / max(1.0, half)  # 0.0 center -> 1.0 edge
                    if dist < 0.38:
                        lvl = bass_env * max(0.0, 1.0 - (dist / 0.42) * (1.0 - bass_env))
                        c = hsv_to_rgb(0.02 + dist * 0.15, 0.95, 0.06 + 0.94 * lvl)
                    elif dist < 0.72:
                        lvl = mid_env
                        c = hsv_to_rgb(0.38 + (dist - 0.38) * 0.45, 0.90, 0.05 + 0.95 * lvl)
                    else:
                        lvl = treb_env
                        c = hsv_to_rgb(0.72 + (dist - 0.72) * 0.35, 0.75, 0.04 + 0.96 * lvl)
                    target_leds[i] = c

            elif args.mode == "bass":
                # Full-bar reactive kick-drum pulse with slow shifting hue
                c = hsv_to_rgb(hue_phase, 0.92, 0.08 + 0.92 * bass_env)
                for i in range(n):
                    target_leds[i] = c

            elif args.mode == "fire":
                # Center-out beat fire
                for i in range(n):
                    dist = abs((i + 0.5) - half) / max(1.0, half)
                    reach = bass_env * 0.85 + mid_env * 0.30
                    intensity = max(0.05, min(1.0, (reach - dist * 0.75) * 1.6))
                    target_leds[i] = hsv_to_rgb(0.02 + intensity * 0.08, 1.0 - intensity * 0.2, intensity)

            pkt = bytearray(b"CB\x01")
            for i, (r, g, b) in enumerate(target_leds):
                pr, pg, pb = prev_leds[i]
                nr = pr + (r - pr) * 0.45
                ng = pg + (g - pg) * 0.45
                nb = pb + (b - pb) * 0.45
                prev_leds[i] = (nr, ng, nb)
                pkt.extend((round(nr), round(ng), round(nb)))

            sock.sendto(pkt, (target_ip, args.port))

            if args.debug and (time.perf_counter() - last_dbg > 0.5):
                last_dbg = time.perf_counter()
                print(f"[Audio] Bass={bass_env:.2f} Mid={mid_env:.2f} Treb={treb_env:.2f} Peak={agc_peak:.0f}", flush=True)

    except KeyboardInterrupt:
        print("\nAudio Sync stopped. LightBar will resume its built-in pattern in ~2.5s.")
    finally:
        proc.terminate()
        proc.wait()


if __name__ == "__main__":
    main()
