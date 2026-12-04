#!/usr/bin/env python3
"""A mock PicoGUS card for working on the web page without hardware.

usage: mock_card.py [port] [features]

Serves the page from ../www, packed the way the firmware build packs it (and
packed again on every request, so edit and reload), and answers the web
server's HTTP API with made-up values. GET /log returns the requests made.

    python3 sw/web/test/mock_card.py 8080
    python3 sw/web/test/mock_card.py 8080 gus,mpu,joy,multifw,tone     (GUS mode)
"""
import json
import os
import sys
import time
import urllib.parse
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "..", "scripts"))
import web_pack  # noqa: E402

PORT = int(sys.argv[1]) if len(sys.argv) > 1 else 8080
FEATURES = sys.argv[2].split(",") if len(sys.argv) > 2 else ["sb", "opl", "mpu", "joy", "cd", "multifw", "tone"]
MODE = 1 if "gus" in FEATURES else 4 if "tandy" in FEATURES else 5 if "sb" in FEATURES else 2 if "opl" in FEATURES else 3

state = {
    "fw": "picogus-sb v4.2.0-beta.2", "mode": MODE, "board": 0, "chip": "RP2040", "uptime": 3725,
    "features": FEATURES,
    "net": {"ssid": "RetroLAN", "link": 3, "rssi": -58, "ip": "192.168.1.42", "mac": "28:cd:c1:00:11:22",
            "pauseMaxUs": 4120, "pauseRecentUs": 830, "loadPermille": 7,
            "stackUsed": 2316, "stackSize": 4096},
    "s": {"joy": 1, "gusport": 0x240, "gusbuf": 4, "gusdma": 0, "gus44k": 0, "sbport": 0x220, "sbirq": 5, "sbdma": 1,
          "sbtype": 6, "sbfixtc": 0, "sblockmixer": 0, "oplport": 0x388, "oplwait": 0, "mpuport": 0x330, "mpudelay": 0,
          "mpufake": 0, "mpuwait": 0, "tandyport": 0x2c0, "cmsport": 0x220, "mouseport": 0, "mouseproto": 0,
          "mouserate": 60, "mousesen": 256, "cdport": 0x250, "cdauto": 1, "mainvol": 100, "oplvol": 100, "sbvol": 90,
          "cdvol": 100, "gusvol": 100, "psgvol": 80},
    "savePending": 0, "midiFree": 1023, "midiHeld": 0,
    # the OPL modes make their audio in the core 1 loop, and report its buffer
    **({"audio": {"name": "OPL", "underruns": 0, "size": 256, "low": 131}} if "opl" in FEATURES else {}),
    "upload": {"kind": 0, "state": 0, "done": 0, "total": 0, "error": ""},
}
if "cd" in FEATURES:
    state["cd"] = {"index": 2, "image": "TOMBRAID.CUE", "status": 0, "error": ""}
# the pin check: a good card the first time, a solder bridge to ground after that
# as a PicoGUS v2.1 in a running PC answers
PINS = ([{"gpio": 16, "name": "DAC data (DIN)", "at": "U10 pin 14", "f": 0},
         {"gpio": 17, "name": "DAC bit clock (BCK)", "at": "U10 pin 13", "f": 0},
         {"gpio": 18, "name": "DAC word clock (LRCK)", "at": "U10 pin 15", "f": 0},
         {"gpio": 24, "name": "Wavetable volume data", "at": "U13 pin 4", "f": 0},
         {"gpio": 25, "name": "Wavetable volume clock", "at": "U13 pin 5", "f": 0}]
        + [{"gpio": 6 + i, "name": f"ISA address {i}", "at": at, "f": 32, "s": 7} for i, at in enumerate(
            ["U1 pin 4", "U1 pin 7", "U1 pin 12", "U1 pin 9", "U2 pin 4", "U2 pin 7", "U2 pin 12", "U2 pin 9", "U7 pin 14", "U7 pin 12"])]
        + [{"gpio": 4, "name": "ISA write (IOW)", "at": "U4 pin 6", "f": 32, "s": 6},
           {"gpio": 5, "name": "ISA read (IOR)", "at": "U4 pin 3", "f": 32, "s": 6},
           {"gpio": 19, "name": "DMA acknowledge (DACK)", "at": "U3 pin 6", "f": 32, "s": 2},
           {"gpio": 20, "name": "DMA terminal count (TC)", "at": "U7 pin 18", "f": 32, "s": 1},
           {"gpio": 27, "name": "Address/data switch", "at": "U1, U2 pin 1", "f": 16, "s": 1},
           {"gpio": 21, "name": "Interrupt (IRQ)", "at": "U7 pin 15", "f": 16, "s": 1},
           {"gpio": 22, "name": "DMA request (DRQ)", "at": "U7 pin 17", "f": 16},
           {"gpio": 26, "name": "Bus wait (IOCHRDY)", "at": "U6 pin 4", "f": 16, "s": 1},
           {"gpio": 28, "name": "MIDI out", "at": "U4 pin 12", "f": 16, "s": 2},
           {"gpio": 2, "name": "Boot ROM select 0", "at": "U17 pin 14", "f": 16, "s": 2},
           {"gpio": 3, "name": "Boot ROM select 1", "at": "U17 pin 2", "f": 16, "s": 1}])
pin_checks = [0]
IMAGES = ["DOOM2.ISO", "TOMBRAID.CUE", "<b>WC3 & co</b>.CUE"] + [f"GAME{i:02}.ISO" for i in range(1, 22)]
log = []
cd_polls = [0]
# self test: what plays and until when
test = {"tone": 0, "tone_end": 0.0, "tone_sent": 0, "midi_ch": 1, "midi_end": 0.0, "midi_sent": 0}


def test_state():
    now = time.monotonic()
    tone_ms = max(0, int((test["tone_end"] - now) * 1000))
    out = {"audio": {"rate": 44100, "data": 16, "clock": 17, "pins": 1, "on": 1} if "tone" in FEATURES
           else {"rate": 0, "data": -1, "clock": -1, "pins": 0, "on": 0},
           "tone": {"ch": test["tone"] if tone_ms else 0, "ms": tone_ms, "sent": test["tone_sent"]}}
    if "mpu" in FEATURES:
        out["midi"] = {"busy": int(now < test["midi_end"]), "held": state["midiHeld"], "ch": test["midi_ch"],
                       "sent": test["midi_sent"]}
    return out


class Handler(BaseHTTPRequestHandler):
    def log_message(self, *args):
        pass

    def send(self, code, obj=None, body=None, ctype="application/json"):
        data = body if body is not None else json.dumps(obj).encode()
        self.send_response(code)
        self.send_header("Content-Type", ctype)
        self.send_header("Content-Length", str(len(data)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(data)

    def do_GET(self):
        path = self.path.split("?")[0]
        if path in ("/", "/index.html"):
            page = web_pack.build_page(os.path.join(HERE, "..", "www")).encode("utf-8")
            self.send(200, body=page, ctype="text/html; charset=utf-8")
        elif path == "/api/status":
            state["uptime"] += 3
            self.send(200, state)
        elif path == "/api/cd":
            cd_polls[0] += 1
            if cd_polls[0] % 2:
                self.send(200, {"busy": True})
            else:
                self.send(200, {"current": state["cd"]["index"], "images": IMAGES, "truncated": False, "error": ""})
        elif path == "/api/test":
            self.send(200, test_state())
        elif path == "/log":
            self.send(200, log)
        else:
            self.send(404, {"error": "not found"})

    def do_POST(self):
        body = self.rfile.read(int(self.headers.get("Content-Length", 0)))
        path = self.path
        if path.startswith("/api/upload/"):
            log.append({"path": path, "bytes": len(body)})
            if path.endswith("syx"):
                return self.send(200, {"ok": True, "messages": body.count(b"\xf7")})
            if not body.startswith(b"UF2\n"):
                return self.send(400, {"error": "not a UF2 file"})
            return self.send(200, {"ok": True, "reboot": True})
        form = dict(urllib.parse.parse_qsl(body.decode(), keep_blank_values=True))
        log.append({"path": path, "form": form})
        if path == "/api/set":
            for key, value in form.items():
                if key not in state["s"]:
                    return self.send(400, {"error": "invalid value"})
                state["s"][key] = int(value, 0)
            return self.send(200, state)
        if path == "/api/defaults":
            state["s"].update(sbvol=90, mainvol=100, sbirq=5, sbport=0x220)
            return self.send(200, state)
        if path == "/api/mode":
            state["mode"] = int(form["mode"])
            return self.send(200, {"ok": True})
        if path == "/api/wifi":
            state["net"]["ssid"] = form.get("ssid", "")
            return self.send(200, {"ok": True})
        if path == "/api/cd/load":
            index = int(form["index"])
            state["cd"].update(index=index, image=IMAGES[index - 1] if index else "")
            return self.send(200, {"ok": True})
        if path == "/api/midi":
            hexstr = form.get("hex", "").replace(" ", "")
            if not hexstr or len(hexstr) % 2:
                return self.send(400, {"error": "invalid hex"})
            return self.send(200, {"ok": True})
        if path == "/api/test/tone":
            ch, ms = int(form.get("ch", -1)), int(form.get("ms", 2000))
            if not 0 <= ch <= 3 or not 0 <= ms <= 10000:
                return self.send(400, {"error": "invalid value"})
            if "tone" not in FEATURES:
                return self.send(409, {"error": "This mode has no audio output."})
            test.update(tone=ch, tone_end=time.monotonic() + (ms / 1000 if ch else 0))
            test["tone_sent"] += 44100 * ms // 1000 if ch else 0
            return self.send(200, test_state())
        if path == "/api/test/pins":
            pin_checks[0] += 1
            if pin_checks[0] == 1:
                return self.send(200, {"pins": PINS})
            bad = [dict(p) for p in PINS]
            bad[1]["f"] = 5
            bad[3]["to"], bad[4]["to"] = 25, 24
            bad[13]["f"] = 96           # address 8: nothing drives the pin
            bad[20]["f"] = 18           # the interrupt line is held high
            bad[9].update(s=2)          # address 4 has not changed
            return self.send(200, {"pins": bad})
        if path == "/api/test/midi":
            ch = int(form.get("ch", 1))
            if not 1 <= ch <= 16:
                return self.send(400, {"error": "invalid value"})
            if time.monotonic() < test["midi_end"]:
                return self.send(409, {"error": "The test notes are still playing."})
            test.update(midi_ch=ch, midi_end=time.monotonic() + 1.0)
            test["midi_sent"] += 77
            return self.send(200, test_state())
        if path in ("/api/save", "/api/reboot"):
            return self.send(200, {"ok": True})
        self.send(404, {"error": "not found"})


if __name__ == "__main__":
    print(f"mock PicoGUS card on http://127.0.0.1:{PORT}/")
    ThreadingHTTPServer(("127.0.0.1", PORT), Handler).serve_forever()
