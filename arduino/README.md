# arduino

Arduino UNO firmware for the Santa Clause Detector — next step.

Note: a plain UNO has no network interface. Over USB it can only talk
serial, so the plan is either:

- a small serial bridge on the Mac/NAS that polls `/api/santa` and pushes
  the state over `/dev/cu.usbmodem*` to the sketch (LED/LCD/buzzer), or
- a Wi-Fi/Ethernet shield so the sketch can call the API directly.

Sketch will land in `arduino/santa_clause_detector/`.
