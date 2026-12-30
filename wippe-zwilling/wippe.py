#!/usr/bin/env python3
"""Digitaler Zwilling der Wippe.

  python wippe.py start             baut, oeffnet den Browser, baut bei jedem Speichern neu
  python wippe.py test              prueft deinen Filter und PID
  python wippe.py test --referenz   prueft die mitgelieferte Referenz
  python wippe.py seite             schreibt build/wippe.html als eine einzelne Datei

Einmalig vorher: pip install -r requirements.txt   (bringt den C++-Compiler mit)
"""
import base64
import http.server
import json
import subprocess
import sys
import threading
import time
import webbrowser
from pathlib import Path

WURZEL = Path(__file__).resolve().parent
BAU = WURZEL / "build"
PORT = 8123
QUELLORDNER = ["lib/Regler/src", "referenz", "zwilling"]
# gnu++11 wie im Arduino-Framework fuer den ESP32: was hier baut, nutzt nichts Neueres.
FLAGS = ["-std=gnu++11", "-O2", "-Wall", "-Wextra", "-Wdouble-promotion", "-fno-exceptions", "-fno-rtti"]
FLAGS += ["-I" + o for o in QUELLORDNER]


def kompiliere(quelle, ziel, extra):
    BAU.mkdir(exist_ok=True)
    befehl = [sys.executable, "-m", "ziglang", "c++", *FLAGS, *extra, quelle, "-o", str(ziel)]
    e = subprocess.run(befehl, cwd=WURZEL, capture_output=True, text=True, encoding="utf-8", errors="replace")
    if "No module named ziglang" in e.stderr:
        sys.exit("Der Compiler fehlt. Bitte einmal ausfuehren: pip install -r requirements.txt")
    return e.returncode == 0, e.stderr


def baue_wasm():
    ziel = BAU / "wippe.wasm"
    ok, text = kompiliere("zwilling/web_api.cpp", ziel, ["-target", "wasm32-wasi", "-mexec-model=reactor", "-s"])
    return (ziel.read_bytes() if ok else None), text


def seite(wasm, lokal):
    html = (WURZEL / "web/index.html").read_text(encoding="utf-8")
    html = html.replace("__WASM_BASE64__", base64.b64encode(wasm or b"").decode())
    return html.replace("__LOKAL__", "true" if lokal else "false")


def stand():
    return max(p.stat().st_mtime_ns for o in QUELLORDNER for p in (WURZEL / o).iterdir())


def befehl_start():
    print("Baue den Zwilling (beim ersten Mal etwa eine halbe Minute) ...")
    zustand = {"version": 1, "fehler": ""}
    gesehen = stand()
    wasm, text = baue_wasm()
    print(text or "Fertig.")
    zustand["fehler"] = "" if wasm else text
    halter = {"wasm": wasm}

    class Anfrage(http.server.BaseHTTPRequestHandler):
        def do_GET(self):
            pfad = self.path.split("?")[0]
            if pfad == "/":
                self.antwort(seite(halter["wasm"], True).encode(), "text/html; charset=utf-8")
            elif pfad == "/stand":
                self.antwort(json.dumps(zustand).encode(), "application/json")
            elif pfad == "/wasm" and halter["wasm"]:
                self.antwort(halter["wasm"], "application/wasm")
            else:
                self.send_error(404)

        def antwort(self, daten, typ):
            self.send_response(200)
            self.send_header("Content-Type", typ)
            self.send_header("Cache-Control", "no-store")
            self.send_header("Content-Length", str(len(daten)))
            self.end_headers()
            self.wfile.write(daten)

        def log_message(self, *_):
            pass

    try:
        server = http.server.ThreadingHTTPServer(("127.0.0.1", PORT), Anfrage)
    except OSError:
        sys.exit(f"Port {PORT} ist belegt. Laeuft der Zwilling schon in einem anderen Fenster?")
    threading.Thread(target=server.serve_forever, daemon=True).start()
    adresse = f"http://localhost:{PORT}"
    print(f"Der Zwilling laeuft: {adresse}   (Ende mit Strg+C)")
    if "--ohne-browser" not in sys.argv:
        webbrowser.open(adresse)
    try:
        while True:
            time.sleep(0.4)
            jetzt = stand()
            if jetzt == gesehen:
                continue
            gesehen = jetzt
            wasm, text = baue_wasm()
            if wasm:
                halter["wasm"] = wasm
            zustand.update(fehler="" if wasm else text, version=zustand["version"] + 1)
            print(time.strftime("%H:%M:%S"), "neu gebaut" if wasm else "FEHLER beim Bauen")
            if text:
                print(text)
    except KeyboardInterrupt:
        print("\nBeendet.")


def befehl_test():
    ziel = BAU / ("tests.exe" if sys.platform == "win32" else "tests")
    ok, text = kompiliere("tests/test_main.cpp", ziel, ["-Wno-double-promotion"])
    if text:
        print(text)
    if not ok:
        return 2
    return subprocess.run([str(ziel), *sys.argv[2:]]).returncode


def befehl_seite():
    wasm, text = baue_wasm()
    if text:
        print(text)
    if not wasm:
        return 2
    (BAU / "wippe.html").write_text(seite(wasm, False), encoding="utf-8")
    print("Geschrieben:", BAU / "wippe.html")
    return 0


BEFEHLE = {"start": befehl_start, "test": befehl_test, "seite": befehl_seite}
if __name__ == "__main__":
    if len(sys.argv) < 2 or sys.argv[1] not in BEFEHLE:
        sys.exit(__doc__)
    sys.exit(BEFEHLE[sys.argv[1]]())
