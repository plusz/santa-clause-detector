#!/usr/bin/env python3
"""USB-serial bridge: pushes door state from home-event-sensor-api to the UNO.

Subscribes to the SSE endpoint /api/santa/stream and writes the state word
("open" / "closed" / "error") to the serial port on every change. Falls back
to polling /api/santa every POLL_SECONDS when the stream is unavailable.

Stdlib only — no pyserial needed; the port is configured with stty.

Env:
  API_URL      base URL of the API            (default http://127.0.0.1:8090)
  SERIAL_PORT  serial device                  (default /dev/cu.usbmodem1201)
  BAUD         baud rate                      (default 9600)
  POLL_SECONDS fallback poll interval         (default 5)
"""

import json
import os
import subprocess
import sys
import threading
import time
import urllib.request

API_URL = os.environ.get("API_URL", "http://127.0.0.1:8090").rstrip("/")
SERIAL_PORT = os.environ.get("SERIAL_PORT", "/dev/cu.usbmodem1201")
BAUD = os.environ.get("BAUD", "9600")
POLL_SECONDS = float(os.environ.get("POLL_SECONDS", "5"))

last_sent = None


def serial_open(path):
    # stty configures baud/echo; opening the port resets the UNO (DTR),
    # so callers must wait ~2 s for the bootloader before writing.
    subprocess.run(["stty", "-f", path, BAUD, "-echo", "hupcl"], check=True)
    return os.open(path, os.O_WRONLY | os.O_NOCTTY)


def send(fd, state):
    global last_sent
    if state == last_sent:
        return
    os.write(fd, (state + "\n").encode())
    last_sent = state
    print(f"{time.strftime('%H:%M:%S')} -> serial: {state}", flush=True)


def get_json(url, timeout=10):
    with urllib.request.urlopen(url, timeout=timeout) as r:
        return json.load(r)


def sse_lines(url):
    """Yield 'data: ...' payloads from an SSE stream forever."""
    req = urllib.request.Request(url, headers={"Accept": "text/event-stream"})
    with urllib.request.urlopen(req, timeout=30) as r:
        for raw in r:
            line = raw.decode("utf-8", "replace").rstrip("\r\n")
            if line.startswith("data:"):
                yield line[5:].strip()


def run():
    fd = serial_open(SERIAL_PORT)
    print(f"serial open: {SERIAL_PORT} @ {BAUD} — waiting for UNO reset", flush=True)
    time.sleep(2)  # bootloader

    while True:
        try:
            for payload in sse_lines(f"{API_URL}/api/santa/stream"):
                send(fd, json.loads(payload).get("state", "error"))
        except Exception as exc:
            print(f"stream error: {exc} — polling", flush=True)
            # fallback polling until the stream comes back
            try:
                while True:
                    send(fd, get_json(f"{API_URL}/api/santa").get("state", "error"))
                    time.sleep(POLL_SECONDS)
            except Exception as exc2:
                print(f"poll error: {exc2}", flush=True)
                try:
                    send(fd, "error")
                except OSError:
                    pass
                time.sleep(POLL_SECONDS)


def main():
    while True:
        try:
            run()
        except FileNotFoundError:
            print(f"no such port: {SERIAL_PORT} — retry in 5 s", flush=True)
        except subprocess.CalledProcessError as exc:
            print(f"stty failed: {exc}", flush=True)
        except OSError as exc:
            print(f"serial error: {exc} — retry in 5 s", flush=True)
            global last_sent
            last_sent = None
        time.sleep(5)


if __name__ == "__main__":
    main()
