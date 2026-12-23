# Wiring — Arduino UNO + LED + buzzer

```
                 ┌─────────────────────┐
   USB cable ───►│ Arduino UNO         │
   (serial 9600) │                     │
                 │  D8 ──[220Ω]──►|──┐ │   RED LED = door OPEN
                 │                   GND│
                 │  D10 ──(+)BUZZER(−)─ GND
                 └─────────────────────┘
```

| UNO pin | Component | Notes |
|---|---|---|
| D8 | red LED | anode (long leg) → 220 Ω → D8; cathode (short leg) → GND |
| D10 | buzzer + | buzzer − goes to GND |
| GND | LED cathode + buzzer − | common ground |
| USB | Mac or NAS | carries 5 V power AND the serial data |

## Breadboard layout

Numbered rows connect 5 holes horizontally (a–e and f–j are two separate
strips; the center gap splits them). The `+`/`-` rails run along the edges.

```
UNO GND ── jumper ── blue "−" rail

UNO D8 ── jumper ── row 10 (e.g. a10)
                    row 10 ── 220 Ω ── row 12
                    row 12 ── LED anode (long leg)
                    LED cathode (short leg) ── "−" rail

UNO D10 ── jumper ── buzzer "+"  ;  buzzer "−" ── "−" rail
```

Example placement: LED straddles the center gap — anode `e15`, cathode
`f15` (standard LED lead spacing fits one gap exactly). Resistor from the
anode's row strip (`c15`) to a free row (`a20`), jumper from row 20 to D8,
jumper from `g15`/`h15` (cathode side) to the `−` rail.

## LED orientation

The **long leg (anode)** goes to the resistor → pin. The **short leg
(cathode, flat side of the case)** goes to GND. If the LED does not light
after upload, flip it — nothing burns.

## Buzzer

- **Passive piezo** (most kits): plays the E5-G5-C6 jingle via `tone()`.
- **Active buzzer**: same wiring — it will just sound continuously while
  the pin is high; the "jingle" becomes a beep.
- Current draw is ~30 mA, fine directly on a pin. If you ever drive a
  bigger buzzer, use an NPN transistor (2N2222) instead.

## Do NOT use

- **D0/D1** — they are the USB-serial lines; connecting anything there
  breaks uploads and state messages.

## Behaviour

| State from API | LED | Buzzer |
|---|---|---|
| `open` | on | jingle once + beep every 10 s while open |
| `closed` | off | silent |
| `error` (API down) | blinking | silent |
| boot | flashes twice | silent |
