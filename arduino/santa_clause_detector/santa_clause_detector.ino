/*
 * Santa Clause Detector — Arduino UNO
 *
 * Receives door state over USB serial (9600 baud) from serial_bridge.py:
 *   "open\n"   -> red LED on + jingle + reminder beep every 10 s
 *   "closed\n" -> LED off, buzzer off
 *   "error\n"  -> LED blinks slowly (API unreachable)
 *
 * Wiring:
 *   D8  -> 220 ohm -> red LED anode (+) -> cathode to GND
 *   D10 -> buzzer + ; buzzer - -> GND    (passive piezo; for an active
 *                                        buzzer it will just stay on)
 */

const uint8_t PIN_LED = 8;
const uint8_t PIN_BUZZER = 10;
const uint8_t PIN_ONBOARD = LED_BUILTIN;  // D13: mirrors state, no wiring needed

const unsigned long REMIND_MS = 10000;  // beep again while door stays open
const unsigned long BLINK_MS = 500;     // error blink period

enum State { ST_UNKNOWN, ST_OPEN, ST_CLOSED, ST_ERROR };
State state = ST_UNKNOWN;

String line;
unsigned long lastBeep = 0;
unsigned long lastBlink = 0;
bool blinkOn = false;

void jingle() {
  // Short "ding-dong-ding": E5 - G5 - C6
  tone(PIN_BUZZER, 659, 150);
  delay(200);
  tone(PIN_BUZZER, 784, 150);
  delay(200);
  tone(PIN_BUZZER, 1047, 300);
  delay(350);
  noTone(PIN_BUZZER);
}

void applyState(State s) {
  state = s;
  lastBeep = 0;
  switch (s) {
    case ST_OPEN:
      digitalWrite(PIN_LED, HIGH);
      digitalWrite(PIN_ONBOARD, HIGH);
      jingle();
      lastBeep = millis();
      break;
    case ST_CLOSED:
      digitalWrite(PIN_LED, LOW);
      digitalWrite(PIN_ONBOARD, LOW);
      noTone(PIN_BUZZER);
      break;
    case ST_ERROR:
      digitalWrite(PIN_LED, LOW);
      noTone(PIN_BUZZER);
      break;
    case ST_UNKNOWN:
      digitalWrite(PIN_LED, LOW);
      digitalWrite(PIN_ONBOARD, LOW);
      noTone(PIN_BUZZER);
      break;
  }
  Serial.print(F("state="));
  Serial.println(s == ST_OPEN ? F("open") : s == ST_CLOSED ? F("closed") :
                 s == ST_ERROR ? F("error") : F("unknown"));
}

void setup() {
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_ONBOARD, OUTPUT);
  Serial.begin(9600);

  // boot signal: LED flashes twice so you know the board is alive
  for (int i = 0; i < 2; i++) {
    digitalWrite(PIN_LED, HIGH);
    digitalWrite(PIN_ONBOARD, HIGH);
    delay(120);
    digitalWrite(PIN_LED, LOW);
    digitalWrite(PIN_ONBOARD, LOW);
    delay(120);
  }
  Serial.println(F("santa-detector ready"));
}

void loop() {
  while (Serial.available() > 0) {
    char c = (char)Serial.read();
    if (c == '\n') {
      line.trim();
      if (line.equalsIgnoreCase(F("open"))) applyState(ST_OPEN);
      else if (line.equalsIgnoreCase(F("closed"))) applyState(ST_CLOSED);
      else if (line.equalsIgnoreCase(F("error"))) applyState(ST_ERROR);
      line = "";
    } else if (c != '\r') {
      line += c;
      if (line.length() > 16) line = "";  // garbage protection
    }
  }

  const unsigned long now = millis();

  if (state == ST_OPEN && now - lastBeep >= REMIND_MS) {
    tone(PIN_BUZZER, 1047, 120);  // short reminder beep
    lastBeep = now;
  }

  if (state == ST_ERROR && now - lastBlink >= BLINK_MS) {
    blinkOn = !blinkOn;
    digitalWrite(PIN_LED, blinkOn);
    digitalWrite(PIN_ONBOARD, blinkOn);
    lastBlink = now;
  }
}
