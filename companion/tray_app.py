#!/usr/bin/env python3
"""CodeBro LightBar Pro — Ubuntu Top-Bar System Tray App.

Lightweight GTK3 + AyatanaAppIndicator3 tray controller (~15MB RAM)
for 1-click Screen Ambilight, Music Beat Sync, Quick Presets, and Power.
"""

import os
import signal
import socket
import subprocess
import sys
import threading
import urllib.request
import json
import webbrowser

import gi
gi.require_version("Gtk", "3.0")
gi.require_version("AyatanaAppIndicator3", "0.1")
from gi.repository import Gtk, GLib, AyatanaAppIndicator3

APP_ID = "codebro-lightbar-pro"
COMPANION_DIR = os.path.dirname(os.path.abspath(__file__))
HOST = os.environ.get("LIGHTBAR_HOST", "lightbar.local")
FALLBACK_IP = os.environ.get("LIGHTBAR_IP", "192.168.1.18")
NO_PROXY_OPENER = urllib.request.build_opener(urllib.request.ProxyHandler({}))


def get_target_host() -> str:
    try:
        return socket.gethostbyname(HOST)
    except socket.gaierror:
        return FALLBACK_IP


class LightBarTray:
    def __init__(self):
        self.proc = None
        self.mode_name = "Idle"

        self.indicator = AyatanaAppIndicator3.Indicator.new(
            APP_ID,
            "display-brightness-symbolic",
            AyatanaAppIndicator3.IndicatorCategory.APPLICATION_STATUS,
        )
        self.indicator.set_status(AyatanaAppIndicator3.IndicatorStatus.ACTIVE)
        self.indicator.set_title("CodeBro LightBar Pro")

        self.menu = Gtk.Menu()
        self._build_menu()
        self.indicator.set_menu(self.menu)

    def _build_menu(self):
        self.status_item = Gtk.MenuItem(label="● Status: Idle")
        self.status_item.set_sensitive(False)
        self.menu.append(self.status_item)
        self.menu.append(Gtk.SeparatorMenuItem())

        items = [
            ("🎬  Screen Ambilight (60 FPS)", lambda _: self.start_sync("Screen Ambilight", ["screen_sync.py"])),
            ("🎵  Music Sync — Spectrum",     lambda _: self.start_sync("Music (Spectrum)", ["audio_sync.py", "--mode", "spectrum"])),
            ("🔊  Music Sync — Bass Pulse",   lambda _: self.start_sync("Music (Bass)", ["audio_sync.py", "--mode", "bass"])),
            ("🔥  Music Sync — Beat Fire",    lambda _: self.start_sync("Music (Fire)", ["audio_sync.py", "--mode", "fire"])),
        ]
        for label, cb in items:
            mi = Gtk.MenuItem(label=label)
            mi.connect("activate", cb)
            self.menu.append(mi)

        self.stop_item = Gtk.MenuItem(label="⏹  Stop Active Sync")
        self.stop_item.set_sensitive(False)
        self.stop_item.connect("activate", lambda _: self.stop_sync())
        self.menu.append(self.stop_item)

        self.menu.append(Gtk.SeparatorMenuItem())

        pwr_item = Gtk.MenuItem(label="💡  Toggle LightBar ON / OFF")
        pwr_item.connect("activate", lambda _: self.toggle_power())
        self.menu.append(pwr_item)

        # Quick Presets submenu
        preset_menu = Gtk.Menu()
        presets = [
            ("Coding", 0), ("Warm Read", 1), ("Night", 2), ("Cinema", 3),
            ("Gaming", 4), ("Sunset", 5), ("Focus", 6), ("Party", 7),
        ]
        for name, pid in presets:
            pi = Gtk.MenuItem(label=name)
            pi.connect("activate", lambda _, idx=pid: self.http_bg(f"/preset?id={idx}"))
            preset_menu.append(pi)

        preset_root = Gtk.MenuItem(label="⚡  Quick Presets")
        preset_root.set_submenu(preset_menu)
        self.menu.append(preset_root)

        web_item = Gtk.MenuItem(label="🌐  Open Web UI (lightbar.local)")
        web_item.connect("activate", lambda _: webbrowser.open(f"http://{get_target_host()}"))
        self.menu.append(web_item)

        self.menu.append(Gtk.SeparatorMenuItem())

        quit_item = Gtk.MenuItem(label="❌  Quit")
        quit_item.connect("activate", self.on_quit)
        self.menu.append(quit_item)

        self.menu.show_all()

    def _set_status(self, text: str, sync_running: bool):
        self.mode_name = text
        self.status_item.set_label(f"● Status: {text}")
        self.stop_item.set_sensitive(sync_running)

    def stop_sync(self):
        if self.proc is not None and self.proc.poll() is None:
            self.proc.terminate()
            try:
                self.proc.wait(timeout=2)
            except subprocess.TimeoutExpired:
                self.proc.kill()
        self.proc = None
        self._set_status("Idle", False)

    def start_sync(self, label: str, script_args: list[str]):
        self.stop_sync()
        script_path = os.path.join(COMPANION_DIR, script_args[0])
        cmd = ["/usr/bin/python3", script_path] + script_args[1:]
        self.proc = subprocess.Popen(cmd, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        self._set_status(label, True)
        GLib.timeout_add(1000, self._watch_proc)

    def _watch_proc(self):
        if self.proc is not None and self.proc.poll() is not None:
            self.proc = None
            self._set_status("Idle", False)
            return False
        return self.proc is not None

    def http_bg(self, path: str):
        def _req():
            try:
                NO_PROXY_OPENER.open(f"http://{get_target_host()}{path}", timeout=2).read()
            except Exception:
                pass
        threading.Thread(target=_req, daemon=True).start()

    def toggle_power(self):
        def _tog():
            try:
                ip = get_target_host()
                with NO_PROXY_OPENER.open(f"http://{ip}/state", timeout=2) as r:
                    st = json.loads(r.read().decode("utf-8"))
                nxt = 0 if st.get("p", 1) else 1
                NO_PROXY_OPENER.open(f"http://{ip}/set?p={nxt}", timeout=2).read()
            except Exception:
                pass
        threading.Thread(target=_tog, daemon=True).start()

    def on_quit(self, _):
        self.stop_sync()
        Gtk.main_quit()


def main():
    signal.signal(signal.SIGINT, signal.SIG_DFL)
    LightBarTray()
    Gtk.main()


if __name__ == "__main__":
    main()
