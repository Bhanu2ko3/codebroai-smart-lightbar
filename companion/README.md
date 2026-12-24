# CodeBro LightBar Pro — PC Sync Companions (`companion/`)

Real-time **System Tray App**, **CLI**, **Screen Ambilight**, **Music Beat Sync**, and **Build Alert** tools for your ESP32 LightBar (`v2.2.1+`).

---

## 1. Ubuntu Top-Bar System Tray App & Global CLI (Recommended)

Install once (creates the **Ubuntu Top-Bar Tray App**, **Autostart**, **App Menu Launcher**, and global **`lightbar`** CLI command):

```bash
./companion/install_ubuntu.sh
lightbar tray
```

### Features in the Top Bar (`display-brightness-symbolic` icon)
- **🎬 Screen Ambilight (`60 FPS`)** — 1-click Wayland/X11 movie & game sync
- **🎵 Music Beat Sync** — `Spectrum`, `Bass Pulse`, or `Beat Fire`
- **⏹ Stop Active Sync** — cleanly returns LightBar to built-in patterns
- **💡 Toggle ON / OFF** & **⚡ 8 Quick Presets**
- **🌐 Open Web UI (`http://lightbar.local`)**

### Global CLI (`lightbar`)
```bash
lightbar tray              # Start top-bar tray icon
lightbar screen            # Start Screen Ambilight in terminal
lightbar music --mode bass # Start Music Sync (spectrum | bass | fire)
lightbar toggle            # Toggle LightBar ON / OFF
lightbar coding            # Switch to Coding preset (warm | night | cinema)
```

---

## 2. Terminal Build / Command Alert (`notify.sh`)

Flash the LightBar **green** on success or **red** on failure after long commands:

```bash
./companion/notify.sh npm run build
```

*(For Windows/macOS/X11 screen capture without Wayland, install `pip install -r companion/requirements.txt` first.)*
