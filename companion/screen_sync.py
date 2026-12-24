#!/usr/bin/env python3
"""CodeBro LightBar Pro — Real-Time Screen Ambilight Companion (UDP Sync).

Supports:
  - Ubuntu / Linux Wayland natively via xdg-desktop-portal + GStreamer pipewiresrc (using /usr/bin/python3)
  - X11 / Windows / macOS via mss

Auto-detects LED count from http://<host>/state (fallback: 35 LEDs).
"""

import argparse
import json
import os
import socket
import subprocess
import sys
import time
import urllib.request

DEFAULT_HOST = "lightbar.local"
FALLBACK_IP = "192.168.1.18"
DEFAULT_PORT = 21324
DEFAULT_LEDS = 35
W_CAP, H_CAP = 70, 40
NO_PROXY_OPENER = urllib.request.build_opener(urllib.request.ProxyHandler({}))


def resolve_host(host: str) -> str:
    try:
        return socket.gethostbyname(host)
    except socket.gaierror:
        if host == DEFAULT_HOST:
            print(f"[Info] '{host}' blocked by VPN DNS; using fallback IP {FALLBACK_IP}")
            return FALLBACK_IP
        print(f"[Error] Could not resolve '{host}'. Pass --ip <ESP32_IP> directly (e.g. if VPN is active).")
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


def sample_zones(rgb_bytes: bytes, width: int, height: int, num_leds: int, reverse: bool) -> list[tuple[int, int, int]]:
    """Average horizontal zones across the top 55% of the captured frame."""
    row_limit = max(1, int(height * 0.55))
    row_step = max(1, row_limit // 12)
    zone_w = max(1, width // num_leds)
    step_x = max(1, zone_w // 3)
    colors = []

    for led in range(num_leds):
        x_start = min(width - 1, (led * width) // num_leds)
        x_end = min(width, max(x_start + 1, ((led + 1) * width) // num_leds))
        r_sum = g_sum = b_sum = count = 0

        for y in range(0, row_limit, row_step):
            row_off = y * width * 3
            for x in range(x_start, x_end, step_x):
                idx = row_off + (x * 3)
                r_sum += rgb_bytes[idx]
                g_sum += rgb_bytes[idx + 1]
                b_sum += rgb_bytes[idx + 2]
                count += 1

        if count:
            colors.append((r_sum // count, g_sum // count, b_sum // count))
        else:
            colors.append((0, 0, 0))

    if reverse:
        colors.reverse()

    # Gentle 3-tap spatial blur for buttery Philips Ambilight wall diffusion
    if len(colors) >= 3:
        blurred = [colors[0]]
        for i in range(1, len(colors) - 1):
            r = (colors[i - 1][0] + colors[i][0] * 2 + colors[i + 1][0]) // 4
            g = (colors[i - 1][1] + colors[i][1] * 2 + colors[i + 1][1]) // 4
            b = (colors[i - 1][2] + colors[i][2] * 2 + colors[i + 1][2]) // 4
            blurred.append((r, g, b))
        blurred.append(colors[-1])
        return blurred
    return colors


def open_wayland_portal_stream():
    """Request a Wayland ScreenCast stream via xdg-desktop-portal and return (pw_fd, node_id)."""
    import gi
    gi.require_version("Gio", "2.0")
    from gi.repository import Gio, GLib

    bus = Gio.bus_get_sync(Gio.BusType.SESSION, None)
    portal = Gio.DBusProxy.new_sync(
        bus, Gio.DBusProxyFlags.NONE, None,
        "org.freedesktop.portal.Desktop",
        "/org/freedesktop/portal/desktop",
        "org.freedesktop.portal.ScreenCast",
        None,
    )

    loop = GLib.MainLoop()
    result_box = {}
    token_idx = 0

    def next_token(prefix: str) -> str:
        nonlocal token_idx
        token_idx += 1
        return f"{prefix}_{os.getpid()}_{token_idx}"

    def call_portal(method: str, build_params):
        req_token = next_token("req")
        sender = bus.get_unique_name()[1:].replace(".", "_")
        req_path = f"/org/freedesktop/portal/desktop/request/{sender}/{req_token}"
        out = {}

        def on_resp(conn, sender_name, obj_path, iface, sig, params):
            code, res = params.unpack()
            out["code"] = code
            out["res"] = res
            loop.quit()

        sub_id = bus.signal_subscribe(
            "org.freedesktop.portal.Desktop",
            "org.freedesktop.portal.Request",
            "Response",
            req_path,
            None,
            Gio.DBusSignalFlags.NO_MATCH_RULE,
            on_resp,
        )
        portal.call_sync(method, build_params(req_token), Gio.DBusCallFlags.NONE, -1, None)
        loop.run()
        bus.signal_unsubscribe(sub_id)
        return out.get("code", 1), out.get("res", {})

    # 1. CreateSession
    sess_token = next_token("sess")
    code, res = call_portal(
        "CreateSession",
        lambda rt: GLib.Variant("(a{sv})", ({
            "handle_token": GLib.Variant("s", rt),
            "session_handle_token": GLib.Variant("s", sess_token),
        },)),
    )
    if code != 0:
        raise RuntimeError("CreateSession cancelled or failed.")
    session_handle = res["session_handle"]

    # 2. SelectSources (Monitor = 1)
    code, _ = call_portal(
        "SelectSources",
        lambda rt: GLib.Variant("(oa{sv})", (session_handle, {
            "handle_token": GLib.Variant("s", rt),
            "types": GLib.Variant("u", 1),
            "multiple": GLib.Variant("b", False),
        })),
    )
    if code != 0:
        raise RuntimeError("SelectSources cancelled or failed.")

    # 3. Start (triggers the GNOME "Share Screen" dialog once)
    print("Please select your screen in the 'Share Screen' dialog...", flush=True)
    code, res = call_portal(
        "Start",
        lambda rt: GLib.Variant("(osa{sv})", (session_handle, "", {
            "handle_token": GLib.Variant("s", rt),
        })),
    )
    if code != 0 or not res.get("streams"):
        raise RuntimeError("Screen share was cancelled.")

    node_id = res["streams"][0][0]

    # 4. OpenPipeWireRemote -> returns Unix FD
    res_fd, fd_list = portal.call_with_unix_fd_list_sync(
        "OpenPipeWireRemote",
        GLib.Variant("(oa{sv})", (session_handle, {})),
        Gio.DBusCallFlags.NONE,
        -1,
        None,
        None,
    )
    pw_fd = os.dup(fd_list.get(res_fd.unpack()[0]))
    print(f"Portal stream ready (node_id={node_id}, fd={pw_fd})", flush=True)
    return pw_fd, node_id, portal


def sample_zones_native(buf_bytes: bytes, width: int, height: int, fmt: str, num_leds: int, reverse: bool, top_only: bool) -> list[tuple[int, int, int]]:
    """Sample horizontal zones across the screen (full scene 0-88% by default, or top 50%)."""
    bpp = 3 if fmt == "RGB" else 4
    is_bgr = fmt.startswith("BGR")
    row_limit = max(1, int(height * (0.50 if top_only else 0.88)))
    row_step = max(1, row_limit // 16)
    colors = []

    for led in range(num_leds):
        x_start = min(width - 1, (led * width) // num_leds)
        x_end = min(width, max(x_start + 1, ((led + 1) * width) // num_leds))
        step_x = max(1, (x_end - x_start) // 4)
        r_sum = g_sum = b_sum = count = 0

        for y in range(0, row_limit, row_step):
            row_off = y * width * bpp
            for x in range(x_start, x_end, step_x):
                idx = row_off + (x * bpp)
                if is_bgr:
                    b_sum += buf_bytes[idx]
                    g_sum += buf_bytes[idx + 1]
                    r_sum += buf_bytes[idx + 2]
                else:
                    r_sum += buf_bytes[idx]
                    g_sum += buf_bytes[idx + 1]
                    b_sum += buf_bytes[idx + 2]
                count += 1

        if count:
            colors.append((r_sum // count, g_sum // count, b_sum // count))
        else:
            colors.append((0, 0, 0))

    if reverse:
        colors.reverse()

    # Gentle 3-tap spatial blur for buttery Philips Ambilight wall diffusion
    if len(colors) >= 3:
        blurred = [colors[0]]
        for i in range(1, len(colors) - 1):
            r = (colors[i - 1][0] + colors[i][0] * 2 + colors[i + 1][0]) // 4
            g = (colors[i - 1][1] + colors[i][1] * 2 + colors[i + 1][1]) // 4
            b = (colors[i - 1][2] + colors[i][2] * 2 + colors[i + 1][2]) // 4
            blurred.append((r, g, b))
        blurred.append(colors[-1])
        return blurred
    return colors


def run_wayland_sync(sock, target_ip: str, args):
    import gi
    gi.require_version("Gst", "1.0")
    from gi.repository import Gst

    Gst.init(None)
    pw_fd, node_id, _portal_ref = open_wayland_portal_stream()

    # Use path={node_id} do-timestamp=true with videoconvert -> appsink (no videoscale)
    pipeline_str = (
        f"pipewiresrc fd={pw_fd} path={node_id} do-timestamp=true ! "
        f"videoconvert ! video/x-raw,format=BGRx ! "
        f"appsink name=sink emit-signals=false max-buffers=1 drop=true sync=false"
    )
    pipeline = Gst.parse_launch(pipeline_str)
    sink = pipeline.get_by_name("sink")
    bus = pipeline.get_bus()

    ret = pipeline.set_state(Gst.State.PLAYING)
    if ret == Gst.StateChangeReturn.FAILURE:
        msg = bus.pop_filtered(Gst.MessageType.ERROR)
        if msg:
            err, dbg = msg.parse_error()
            print(f"[GStreamer Error] {err}: {dbg}", flush=True)
        pipeline.set_state(Gst.State.NULL)
        os.close(pw_fd)
        raise RuntimeError("Failed to start GStreamer pipewiresrc pipeline.")

    smooth = max(0.05, min(1.0, args.smooth))
    prev = [(0.0, 0.0, 0.0)] * args.leds
    target = [(0, 0, 0)] * args.leds
    last_dbg = 0.0
    got_first = False
    frame_interval = 1.0 / max(1, args.fps)

    print(f"Wayland Ambilight LIVE: {args.leds} LEDs @ {args.fps} FPS -> {target_ip}:{args.port} (Ctrl+C to stop)", flush=True)

    try:
        while True:
            t0 = time.perf_counter()
            msg = bus.pop_filtered(Gst.MessageType.ERROR | Gst.MessageType.EOS)
            if msg:
                if msg.type == Gst.MessageType.ERROR:
                    err, dbg = msg.parse_error()
                    print(f"[GStreamer Error] {err}: {dbg}", flush=True)
                break

            # Pull latest frame non-blocking (1ms timeout) so we always interpolate smoothly at target FPS
            sample = sink.emit("try-pull-sample", 1 * Gst.MSECOND)
            if sample is not None:
                caps_struct = sample.get_caps().get_structure(0)
                ok_w, w = caps_struct.get_int("width")
                ok_h, h = caps_struct.get_int("height")
                fmt = caps_struct.get_string("format") or "BGRx"
                if ok_w and ok_h:
                    buf = sample.get_buffer()
                    ok, map_info = buf.map(Gst.MapFlags.READ)
                    if ok:
                        try:
                            target = sample_zones_native(map_info.data, w, h, fmt, args.leds, args.reverse, args.top_only)
                        finally:
                            buf.unmap(map_info)
                        if not got_first:
                            got_first = True
                            print(f"First screen frame captured ({w}x{h} {fmt})! Syncing lights...", flush=True)

            if got_first:
                pkt = bytearray(b"CB\x01")
                for i, (r, g, b) in enumerate(target):
                    pr, pg, pb = prev[i]
                    nr = pr + (r - pr) * smooth
                    ng = pg + (g - pg) * smooth
                    nb = pb + (b - pb) * smooth
                    prev[i] = (nr, ng, nb)
                    pkt.extend((round(nr), round(ng), round(nb)))

                sock.sendto(pkt, (target_ip, args.port))
                if args.debug and (time.perf_counter() - last_dbg > 1.0):
                    last_dbg = time.perf_counter()
                    mid = len(prev) // 2
                    print(f"[Debug] L={tuple(map(int, prev[0]))} MID={tuple(map(int, prev[mid]))} R={tuple(map(int, prev[-1]))}", flush=True)

            elapsed = time.perf_counter() - t0
            if elapsed < frame_interval:
                time.sleep(frame_interval - elapsed)
    except KeyboardInterrupt:
        print("\nScreen Sync stopped. LightBar will resume its built-in pattern in ~2.5s.")
    finally:
        pipeline.set_state(Gst.State.NULL)
        try:
            os.close(pw_fd)
        except OSError:
            pass


def run_mss_sync(sock, target_ip: str, args):
    import mss
    frame_interval = 1.0 / max(1, args.fps)
    smooth = max(0.05, min(1.0, args.smooth))
    prev = [(0.0, 0.0, 0.0)] * args.leds
    last_dbg = 0.0

    print(f"Streaming {args.leds} LEDs @ {args.fps} FPS -> {target_ip}:{args.port} (Ctrl+C to stop)")

    with mss.MSS() as sct:
        mon = sct.monitors[args.monitor]
        try:
            while True:
                t0 = time.perf_counter()
                shot = sct.grab(mon)
                raw = sample_zones(shot.rgb, shot.width, shot.height, args.leds, args.reverse)

                pkt = bytearray(b"CB\x01")
                for i, (r, g, b) in enumerate(raw):
                    pr, pg, pb = prev[i]
                    nr = pr + (r - pr) * smooth
                    ng = pg + (g - pg) * smooth
                    nb = pb + (b - pb) * smooth
                    prev[i] = (nr, ng, nb)
                    pkt.extend((round(nr), round(ng), round(nb)))

                sock.sendto(pkt, (target_ip, args.port))
                if args.debug and (time.perf_counter() - last_dbg > 1.0):
                    last_dbg = time.perf_counter()
                    mid = len(prev) // 2
                    print(f"[Debug] L={tuple(map(int, prev[0]))} MID={tuple(map(int, prev[mid]))} R={tuple(map(int, prev[-1]))}")
                elapsed = time.perf_counter() - t0
                if elapsed < frame_interval:
                    time.sleep(frame_interval - elapsed)
        except KeyboardInterrupt:
            print("\nScreen Sync stopped. LightBar will resume its built-in pattern in ~2.5s.")


def main():
    parser = argparse.ArgumentParser(description="CodeBro LightBar Pro — Screen Ambilight UDP Sync")
    parser.add_argument("--ip", default=DEFAULT_HOST, help="ESP32 IP or hostname (default: lightbar.local)")
    parser.add_argument("--port", type=int, default=DEFAULT_PORT, help="UDP port (default: 21324)")
    parser.add_argument("--leds", type=int, default=0, help="Number of WS2812B LEDs (0 = auto-detect from ESP32)")
    parser.add_argument("--fps", type=int, default=60, help="Target frames per second (default: 60)")
    parser.add_argument("--smooth", type=float, default=0.14, help="Smoothing factor 0.05-1.0 (default: 0.14)")
    parser.add_argument("--monitor", type=int, default=1, help="Monitor index for mss on X11 (default: 1)")
    parser.add_argument("--reverse", action="store_true", help="Reverse left-to-right LED direction")
    parser.add_argument("--top-only", action="store_true", help="Sample only the top 50%% of the screen")
    parser.add_argument("--debug", action="store_true", help="Print sampled RGB values every second")
    parser.add_argument("--test-udp", action="store_true", help="Send test color sweep to verify ESP32 UDP receiver")
    args = parser.parse_args()

    target_ip = resolve_host(args.ip)
    if args.leds <= 0:
        args.leds = fetch_led_count(target_ip, DEFAULT_LEDS)

    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)

    if args.test_udp:
        print(f"Sending UDP test sweep ({args.leds} LEDs) to {target_ip}:{args.port} (Ctrl+C to stop)...")
        step = 0
        try:
            while True:
                pkt = bytearray(b"CB\x01")
                for _ in range(args.leds):
                    r = 255 if (step % 3 == 0) else 0
                    g = 255 if (step % 3 == 1) else 0
                    b = 255 if (step % 3 == 2) else 0
                    pkt.extend((r, g, b))
                sock.sendto(pkt, (target_ip, args.port))
                step += 1
                time.sleep(0.6)
        except KeyboardInterrupt:
            print("\nTest stopped.")
        return

    if os.environ.get("XDG_SESSION_TYPE") == "wayland":
        run_wayland_sync(sock, target_ip, args)
    else:
        run_mss_sync(sock, target_ip, args)


if __name__ == "__main__":
    main()
