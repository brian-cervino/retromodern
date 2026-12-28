#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Pictures of the web sequencer playing a song's chorus, for the overview video: video_seq.py SITE SONG.hlsong OUTDIR -> NNN.jpg, t.json (their seconds)
SITE: the site's address, served from this computer. A throwaway Chrome with its own empty profile, without sound."""
import base64, json, os, shutil, socket, struct, subprocess, sys, tempfile, time, urllib.request
CHROME = os.environ.get("CHROME", "/Applications/Google Chrome.app/Contents/MacOS/Google Chrome")
PORT = 9377


class Page:
    def __init__(s, prof):
        s.p = subprocess.Popen([CHROME, "--headless=new", f"--remote-debugging-port={PORT}", f"--user-data-dir={prof}", "--window-size=1280,860", "--no-first-run",
                                "--autoplay-policy=no-user-gesture-required", "--mute-audio", "about:blank"], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        for _ in range(60):
            try:
                tabs = json.load(urllib.request.urlopen(f"http://127.0.0.1:{PORT}/json"))
                url = next(t for t in tabs if t["type"] == "page")["webSocketDebuggerUrl"]
                break
            except Exception:
                time.sleep(.2)
        s.k, s.n = socket.create_connection(("127.0.0.1", PORT)), 0
        s.k.sendall(f"GET {url.split(str(PORT), 1)[1]} HTTP/1.1\r\nHost: 127.0.0.1:{PORT}\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Key: {base64.b64encode(os.urandom(16)).decode()}\r\nSec-WebSocket-Version: 13\r\n\r\n".encode())
        b = b""
        while b"\r\n\r\n" not in b:
            b += s.k.recv(1)

    def read(s, n):
        b = b""
        while len(b) < n:
            c = s.k.recv(n - len(b))
            assert c, "Chrome closed the line"
            b += c
        return b

    def cmd(s, m, **p):
        s.n += 1
        d, key = json.dumps({"id": s.n, "method": m, "params": p}).encode(), os.urandom(4)
        s.k.sendall(b"\x81" + (bytes([128 | len(d)]) if len(d) < 126 else bytes([254]) + struct.pack(">H", len(d))) + key + bytes(c ^ key[i % 4] for i, c in enumerate(d)))
        while True:
            n = s.read(2)[1] & 127
            n = struct.unpack(">H", s.read(2))[0] if n == 126 else struct.unpack(">Q", s.read(8))[0] if n == 127 else n
            r = json.loads(s.read(n))
            if r.get("id") == s.n:
                assert "error" not in r, r
                return r["result"]

    def js(s, x):
        r = s.cmd("Runtime.evaluate", expression=x, returnByValue=True)
        assert "exceptionDetails" not in r, r
        return r["result"].get("value")


site, song, out = sys.argv[1].rstrip("/"), os.path.abspath(sys.argv[2]), sys.argv[3]
prof = tempfile.mkdtemp()
c = Page(prof)
try:
    c.cmd("Emulation.setDeviceMetricsOverride", width=1280, height=800, deviceScaleFactor=2, mobile=False)
    c.cmd("Page.navigate", url=site + "/webapp/sequencer/")
    time.sleep(2.5)
    root = c.cmd("DOM.getDocument")["root"]["nodeId"]
    c.cmd("DOM.setFileInputFiles", nodeId=c.cmd("DOM.querySelector", nodeId=root, selector="#file")["nodeId"], files=[song])
    time.sleep(1.2)
    c.js("[...document.querySelectorAll('button')].find(b=>b.textContent.includes('CHORUS')).click()")
    c.js("document.getElementById('loopb').click(); window.scrollTo(0,0); document.getElementById('play').click()")
    for _ in range(100):
        if c.js("document.getElementById('play').classList.contains('on')"):
            break
        time.sleep(.03)
    else:
        sys.exit("the sequencer did not start playing")
    t0, at = time.time(), []
    while (a := time.time() - t0) < 5:
        r = c.cmd("Page.captureScreenshot", format="jpeg", quality=95, clip=dict(x=8, y=66, width=1264, height=530, scale=1))
        open(f"{out}/{len(at):03d}.jpg", "wb").write(base64.b64decode(r["data"]))
        at.append((a + time.time() - t0) / 2)
    json.dump(at, open(f"{out}/t.json", "w"))
    print(len(at), "pictures of the sequencer")
finally:
    c.p.terminate()
    c.p.wait()
    shutil.rmtree(prof, ignore_errors=True)
