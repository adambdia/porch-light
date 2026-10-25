# PlatformIO extra script: upload firmware over WiFi via ElegantOTA
#
# usage: pio run -e ota -t upload [--upload-port <host or ip>]

import hashlib
import urllib.error
import urllib.request
import uuid

Import("env")  # noqa: F821, provided by PlatformIO

TIMEOUT = 60  # seconds, flashing happens while the upload streams in
CHUNK_SIZE = 4096
BAR_WIDTH = 40

# PlatformIO reads build output in text mode, which turns "\r" into "\n", so
# redraw by moving the cursor up a line and clearing it with ANSI codes instead
REDRAW = "\x1b[1A\x1b[2K"
IS_TTY = bool(int(ARGUMENTS.get("ISATTY", 0)))  # noqa: F821, provided by SCons


class ProgressBody:
    """File-like request body that draws a progress bar as http.client reads it."""

    def __init__(self, data):
        self.data = data
        self.sent = 0
        self.last_percent = -1

    def read(self, size=-1):
        # http.client reads in fixed blocks, cap it so the bar updates smoothly
        size = CHUNK_SIZE if size < 0 else min(size, CHUNK_SIZE)
        chunk = self.data[self.sent:self.sent + size]
        if chunk:  # final empty read signals EOF, don't redraw
            self.sent += len(chunk)
            self.draw()
        return chunk

    def draw(self):
        total = len(self.data)
        percent = 100 * self.sent // total
        if percent == self.last_percent:
            return

        if IS_TTY:
            filled = BAR_WIDTH * self.sent // total
            bar = "#" * filled + "-" * (BAR_WIDTH - filled)
            redraw = REDRAW if self.last_percent >= 0 else ""
            print(f"{redraw}OTA: [{bar}] {percent:3d}%", flush=True)
        elif percent // 10 != self.last_percent // 10:
            # no cursor control when piped (CI, logs), print every 10% instead
            print(f"OTA: {percent:3d}%", flush=True)
        self.last_percent = percent

        if self.sent == total:
            print("OTA: waiting for device to verify", flush=True)


def http_request(req):
    try:
        with urllib.request.urlopen(req, timeout=TIMEOUT) as resp:
            return resp.status, resp.read().decode(errors="replace").strip()
    except urllib.error.HTTPError as e:
        return e.code, e.read().decode(errors="replace").strip()


def on_upload(source, target, env):
    firmware_path = str(source[0])
    host = env.subst("$UPLOAD_PORT")
    base_url = f"http://{host}"

    with open(firmware_path, "rb") as f:
        firmware = f.read()
    md5 = hashlib.md5(firmware).hexdigest()

    print(f"OTA: starting update on {host} ({len(firmware)} bytes, md5 {md5})")
    try:
        status, body = http_request(
            urllib.request.Request(f"{base_url}/ota/start?mode=fr&hash={md5}")
        )
        if status != 200:
            print(f"OTA: start failed ({status}): {body}")
            return 1

        # multipart/form-data body, ElegantOTA ignores the field name
        boundary = uuid.uuid4().hex
        body_bytes = (
            f"--{boundary}\r\n"
            'Content-Disposition: form-data; name="file"; filename="firmware.bin"\r\n'
            "Content-Type: application/octet-stream\r\n\r\n"
        ).encode() + firmware + f"\r\n--{boundary}--\r\n".encode()

        print("OTA: uploading firmware")
        status, body = http_request(
            urllib.request.Request(
                f"{base_url}/ota/upload",
                data=ProgressBody(body_bytes),
                method="POST",
                headers={
                    "Content-Type": f"multipart/form-data; boundary={boundary}",
                    # required for a file-like body, otherwise urllib uses chunked encoding
                    "Content-Length": str(len(body_bytes)),
                },
            )
        )
    except (urllib.error.URLError, OSError) as e:
        print(f"OTA: could not reach {host}: {e}")
        return 1

    if status != 200:
        print(f"OTA: upload failed ({status}): {body}")
        return 1

    print("OTA: update successful, device is rebooting")
    return 0


env.Replace(UPLOADCMD=on_upload)
