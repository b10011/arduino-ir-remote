#include <Arduino.h>
#include <LowPower.h>

// Ensure the sketch and all libraries are compiled for 1 MHz
#if F_CPU != 1000000UL
#error "F_CPU must be 1000000UL. Select the 1 MHz MicroCore board/clock and rebuild so IRremote timing is correct."
#endif

// --- Config ---
constexpr uint8_t IR_SEND_PIN = 3;
constexpr uint8_t BTN_POWER_PIN = 2;
constexpr uint8_t BTN_VOL_UP_PIN = 4;
constexpr uint8_t BTN_VOL_DN_PIN = 5;

constexpr unsigned long DEBOUNCE_MS = 30;
constexpr unsigned long HOLD_START_MS = 300;
constexpr unsigned long HOLD_REPEAT_MS = 200;
constexpr unsigned long IDLE_SLEEP_MS = 5000;

// NEC protocol constants
constexpr uint8_t NEC_ADDR   = 0x20;
constexpr uint8_t CMD_POWER  = 0x18;
constexpr uint8_t CMD_VOL_UP = 0x11;
constexpr uint8_t CMD_VOL_DN = 0x15;

// --- Button state ---
struct ButtonState {
  const uint8_t pin;
  bool rawReading;
  bool stableState;
  unsigned long lastChangeMs;
  unsigned long pressedAtMs;
  unsigned long lastRepeatMs;
};

ButtonState buttons[] = {
  {BTN_POWER_PIN, HIGH, HIGH, 0, 0, 0},
  {BTN_VOL_UP_PIN, HIGH, HIGH, 0, 0, 0},
  {BTN_VOL_DN_PIN, HIGH, HIGH, 0, 0, 0}
};

volatile bool wakeFlag = false;
unsigned long lastActivityMs = 0;

// Hardware 38 kHz carrier on OC2B (pin 3)
constexpr uint8_t OCR2A_38K_AT_1MHZ = 12; // 1 MHz / (2*(12+1)) ≈ 38.46 kHz

void enableCarrier()  { TCCR2A |=  (1 << COM2B0); }
void disableCarrier() { TCCR2A &= ~(1 << COM2B0); digitalWrite(IR_SEND_PIN, LOW); }

void setupCarrier38kHz() {
  pinMode(IR_SEND_PIN, OUTPUT);
  digitalWrite(IR_SEND_PIN, LOW);
  TCCR2A = 0;
  TCCR2B = 0;
  TCNT2  = 0;
  OCR2A  = OCR2A_38K_AT_1MHZ;
  // CTC mode, prescaler = 1 (do NOT enable toggle yet)
  TCCR2A |= (1 << WGM21);
  TCCR2B |= (1 << CS20);
}

// 38 kHz mark/space using hardware carrier
void irMark(unsigned long usec) {
  enableCarrier();
  delayMicroseconds(usec);
  disableCarrier();
}
void irSpace(unsigned long usec) {
  disableCarrier();
  delayMicroseconds(usec);
}

// NEC bit/byte send (LSB first)
void irSendBit(bool bit) {
  irMark(560);
  irSpace(bit ? 1690 : 560);
}
void irSendByte(uint8_t b) {
  for (uint8_t i = 0; i < 8; i++) {
    irSendBit(b & 0x01);
    b >>= 1;
  }
}

// Manual NEC frame: addr, ~addr, cmd, ~cmd
void irSendNEC(uint8_t addr, uint8_t cmd) {
  // Disable pin change interrupts during IR transmission
  PCICR &= ~(1 << PCIE2);

  Serial.print("Sending command ");
  Serial.print(addr, HEX);
  Serial.print(" ");
  Serial.println(cmd, HEX);

  const unsigned long start = millis();

  irMark(9000);
  irSpace(4500);
  irSendByte(addr);
  irSendByte(~addr);
  irSendByte(cmd);
  irSendByte(~cmd);
  irMark(560);
  irSpace(0);

  // Re-enable pin change interrupts
  PCICR |= (1 << PCIE2);

  Serial.print("sendNEC took ");
  Serial.print(millis() - start);
  Serial.println(" ms");
}

// Use the manual sender instead of IrSender
void sendCommand(uint8_t addr, uint8_t cmd) {
  irSendNEC(addr, cmd);
}

uint8_t commandForPin(uint8_t pin) {
  if (pin == BTN_POWER_PIN)   return CMD_POWER;
  if (pin == BTN_VOL_UP_PIN)  return CMD_VOL_UP;
  if (pin == BTN_VOL_DN_PIN)  return CMD_VOL_DN;
  return 0xFF; // invalid
}

void handleButtonPress(ButtonState &btn) {
  btn.pressedAtMs = millis();
  lastActivityMs = btn.pressedAtMs;

  uint8_t cmd = commandForPin(btn.pin);
  if (cmd != 0xFF) {
    sendCommand(NEC_ADDR, cmd);
  }
}

void handleButtonHold(ButtonState &btn) {
  if (btn.pin == BTN_POWER_PIN) return;
  const unsigned long now = millis();
  const unsigned long heldDuration = now - btn.pressedAtMs;
  if (heldDuration < HOLD_START_MS) return;

  if (btn.lastRepeatMs == 0 || btn.lastRepeatMs < btn.pressedAtMs) {
    btn.lastRepeatMs = now;
    return;
  }

  if (now - btn.lastRepeatMs >= HOLD_REPEAT_MS) {
    btn.lastRepeatMs = now;
    lastActivityMs = now;
    uint8_t cmd = commandForPin(btn.pin);
    if (cmd != 0xFF) {
      sendCommand(NEC_ADDR, cmd);
    }
  }
}

void resetButtonsAfterWake() {
  const unsigned long now = millis();
  for (auto &btn : buttons) {
    btn.rawReading  = digitalRead(btn.pin);  // current level
    btn.stableState = HIGH;                  // force a fresh transition
    btn.lastChangeMs = now;
    btn.pressedAtMs = 0;
    btn.lastRepeatMs = 0;
  }
}

void checkSleep() {
  if (millis() - lastActivityMs < IDLE_SLEEP_MS) return;

  Serial.println("Entering sleep");
  wakeFlag = false;
  LowPower.powerDown(SLEEP_FOREVER, ADC_OFF, BOD_OFF);

  // Woke up
  Serial.println("Woke from sleep");
  lastActivityMs = millis();
  resetButtonsAfterWake();
}

void setupPinChangeInterrupts() {
  PCICR |= (1 << PCIE2);
  PCMSK2 |= (1 << PCINT18) | (1 << PCINT20) | (1 << PCINT21);
}

ISR(PCINT2_vect) {
  wakeFlag = true;
}

void setup() {
  Serial.begin(9600);
  Serial.print("F_CPU = ");
  Serial.println(F_CPU);

  setupCarrier38kHz();
  disableCarrier();  // ensure carrier is off until irMark() enables it

  pinMode(BTN_POWER_PIN, INPUT_PULLUP);
  pinMode(BTN_VOL_UP_PIN, INPUT_PULLUP);
  pinMode(BTN_VOL_DN_PIN, INPUT_PULLUP);

  setupPinChangeInterrupts();
  lastActivityMs = millis();
  
  Serial.println("Ready");
}

void loop() {
  for (auto &btn : buttons) {
    bool reading = digitalRead(btn.pin);
    if (reading != btn.rawReading) {
      btn.rawReading = reading;
      btn.lastChangeMs = millis();
    }

    if (millis() - btn.lastChangeMs > DEBOUNCE_MS && btn.stableState != btn.rawReading) {
      btn.stableState = btn.rawReading;
      if (btn.stableState == LOW) {
        handleButtonPress(btn);
      } else {
        btn.lastRepeatMs = 0;
      }
    }

    if (btn.stableState == LOW) {
      handleButtonHold(btn);
    }
  }

  checkSleep();
}