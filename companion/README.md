# CodeBro LightBar Pro — PC Sync Companions (`companion/`)

Real-time **Screen Ambilight** and **Music Beat Sync** scripts streaming over local `UDP` (`port 21324`) to your ESP32 LightBar (`v2.1.0+`).

---

## 1. Screen / Movie Ambilight (`screen_sync.py`)

Streams `60 FPS` spatial-blurred screen colors to all `35` (auto-detected) `WS2812B` LEDs:

```bash
# Ubuntu Wayland (uses native PipeWire + GStreamer, no extra pip packages needed)
/usr/bin/python3 companion/screen_sync.py

# Options
/usr/bin/python3 companion/screen_sync.py --reverse        # Flip left/right direction
/usr/bin/python3 companion/screen_sync.py --smooth 0.08    # Extra-slow cinematic fade
/usr/bin/python3 companion/screen_sync.py --ip 192.168.1.18
```

*(For Windows/macOS/X11, install `pip install -r companion/requirements.txt` first.)*

---

## 2. Music & System Audio Beat Sync (`audio_sync.py`)

Captures live laptop system audio output via PipeWire (`pw-record`, **no microphone needed**) and drives `50 FPS` Bass / Mids / Treble visualizations:

```bash
# Mode 1: Center-Out Spectrum (Bass=Center Red/Orange, Mids=Cyan/Green, Treble=Outer Violet)
/usr/bin/python3 companion/audio_sync.py

# Mode 2: Bass Pulse (Full-bar kick-drum pulse with shifting hues)
/usr/bin/python3 companion/audio_sync.py --mode bass

# Mode 3: Beat Fire (Center-out fire reactive to bass)
/usr/bin/python3 companion/audio_sync.py --mode fire
```

Stop either script anytime with `Ctrl+C` — the LightBar automatically returns to its built-in pattern within `~2.5 seconds`.
