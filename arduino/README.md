# arduino

Arduino UNO hardware for the Santa Clause Detector.

A plain UNO has no network interface — it talks serial over USB. So a
small bridge on the computer/NAS subscribes to the API's push stream and
forwards the state to the board:

```
Tuya sensor → Home Assistant → home-event-sensor-api
              → /api/santa/stream (SSE)
              → serial_bridge.py → /dev/cu.usbmodem* → UNO
              → red/green LED + buzzer
```

## Files

- `WIRING.md` — what plugs into which pin (D8 red LED, D10 buzzer)
- `santa_clause_detector/santa_clause_detector.ino` — the sketch
- `bridge/serial_bridge.py` — stdlib Python bridge (no pyserial)

## Upload the sketch

Arduino IDE: open the `.ino`, board "Arduino Uno", port `/dev/cu.usbmodem*`,
Upload. Or with arduino-cli:

```bash
arduino-cli core install arduino:avr
arduino-cli compile -b arduino:avr:uno arduino/santa_clause_detector
arduino-cli upload -b arduino:avr:uno -p /dev/cu.usbmodem1201 arduino/santa_clause_detector
```

## Run the bridge

```bash
cd arduino/bridge
API_URL=http://127.0.0.1:8090 SERIAL_PORT=/dev/cu.usbmodem1201 \
  python3 serial_bridge.py
```

Uses SSE push when available, falls back to polling `GET /api/santa`
every `POLL_SECONDS` (default 5). Sends `open`, `closed` or `error`
lines over serial. On the NAS, run it wherever the UNO is plugged in —
or keep the UNO on the Mac and only move the API+web to the NAS.

## Serial protocol

One ASCII line per state change: `open`, `closed`, `error` (9600 baud).
The sketch prints `santa-detector ready` on boot — visible in Serial
Monitor for debugging.
