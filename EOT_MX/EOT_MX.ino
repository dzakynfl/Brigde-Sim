// ================== PIN DEFINISI ==================
#define DATA_PIN   51
#define CLOCK_PIN  52
#define LATCH_PIN  53
#define CLR_PIN    48   // aktif LOW
#define OE_PIN     49   // aktif LOW
#define BUZZER_PIN 22   // buzzer lewat serial

// ================== KONFIGURASI TOMBOL ==================
const int buttonPins[16] = {
  23, 24, 25, 26, 27, 28, 29, 30,
  31, 32, 33, 34, 35, 36, 37, 38
};

// ================== VARIABEL ==================
bool ledStates[16] = {0};
bool lastButtonReading[16] = {0};
bool buttonState[16] = {0};
unsigned long lastDebounceTime[16] = {0};
const unsigned long debounceDelay = 50;

// ===== BUZZER VARIABLES =====
bool buzzerActive = false;   // dikontrol lewat serial
bool buzzerMuted = false;    // dikontrol lewat tombol 13
unsigned long buzzerTimer = 0;
bool buzzerOn = false;

// ===== SYSTEM POWER VARIABLES =====
bool systemOn = false;  // dikontrol oleh tombol 15 (index 14)

// ================== SETUP ==================
void setup() {
  Serial.begin(115200);

  pinMode(DATA_PIN, OUTPUT);
  pinMode(CLOCK_PIN, OUTPUT);
  pinMode(LATCH_PIN, OUTPUT);
  pinMode(CLR_PIN, OUTPUT);
  pinMode(OE_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  for (int i = 0; i < 16; i++) {
    pinMode(buttonPins[i], INPUT_PULLUP);
  }

  digitalWrite(CLR_PIN, HIGH);
  digitalWrite(OE_PIN, LOW);

  updateShiftRegisters(ledStates);
}

// ================== LOOP ==================
void loop() {
  handleButtons();
  handleSerial();
  handleBuzzer();
}

// ================== PEMBACAAN TOMBOL ==================
void handleButtons() {
  for (int i = 0; i < 16; i++) {
    bool reading = !digitalRead(buttonPins[i]); // aktif LOW

    if (reading != lastButtonReading[i]) {
      lastDebounceTime[i] = millis();
    }

    if ((millis() - lastDebounceTime[i]) > debounceDelay) {
      if (reading && !buttonState[i]) {

        // tombol 15 = ON/OFF sistem
        if (i == 14) {
          systemOn = !systemOn;
          ledStates[15] = systemOn;
          if (!systemOn) {
            for (int j = 0; j < 15; j++) ledStates[j] = false;
            noTone(BUZZER_PIN);
            buzzerActive = false;
            buzzerOn = false;
          }
          updateShiftRegisters(ledStates);
          Serial.print("SYSTEM:");
          Serial.println(systemOn ? "ON" : "OFF");
        }

        // hanya boleh input kalau sistem ON
        else if (systemOn) {
          // ====== GRUP EOT: LED1–LED11 (index 0–10) ======
          if (i < 11) {
            for (int j = 0; j < 11; j++) ledStates[j] = false;
            ledStates[i] = true;
            Serial.print("EOT Position: ");
            Serial.println(i + 1);
          } 
          // ====== Tombol 12 = Dimmer Dummy ======
          else if (i == 11) {
            Serial.println("DIMMER button pressed (dummy)");
          } 
          // ====== Tombol 13 = BUZZER MUTE ======
          else if (i == 12) {
            buzzerMuted = !buzzerMuted;
            ledStates[13] = buzzerMuted;  // LED14 sebagai indikator mute aktif
            Serial.print("BUZZER MUTE:");
            Serial.println(buzzerMuted ? "ON" : "OFF");
          } 
          // ====== Tombol 14 = LED15 ======
          else if (i == 13) {
            ledStates[14] = !ledStates[14];
          }
          updateShiftRegisters(ledStates);
        }
      }
      buttonState[i] = reading;
    }
    lastButtonReading[i] = reading;
  }
}

// ================== PEMBACAAN SERIAL ==================
void handleSerial() {
  if (!Serial.available()) return;
  
  String cmd = Serial.readStringUntil('\n');
  cmd.trim();

  if (cmd.startsWith("LED")) {
    int index = cmd.substring(3, cmd.indexOf(':')).toInt() - 1;
    int val = cmd.substring(cmd.indexOf(':') + 1).toInt();

    if (index >= 0 && index < 16) {
      if (index < 11 && val == 1) {
        for (int j = 0; j < 11; j++) ledStates[j] = false;
      }
      ledStates[index] = (val == 1);
      updateShiftRegisters(ledStates);
    }
  } 
  else if (cmd.startsWith("BUZZER")) {
    int val = cmd.substring(cmd.indexOf(':') + 1).toInt();
    buzzerActive = (val == 1);

    if (!buzzerActive) {
      noTone(BUZZER_PIN);
      buzzerOn = false;
    } else {
      buzzerTimer = millis();
      buzzerOn = true;
      tone(BUZZER_PIN, 1200);
    }
    Serial.print("BUZZER:");
    Serial.println(buzzerActive ? "ON" : "OFF");
  }
  else if (cmd.startsWith("SYSTEM")) {
    int val = cmd.substring(cmd.indexOf(':') + 1).toInt();
    systemOn = (val == 1);
    ledStates[15] = systemOn;
    if (!systemOn) {
      for (int j = 0; j < 15; j++) ledStates[j] = false;
      noTone(BUZZER_PIN);
      buzzerActive = false;
      buzzerOn = false;
    }
    updateShiftRegisters(ledStates);
  }
}

// ================== HANDLER BUZZER ==================
void handleBuzzer() {
  // buzzer hanya berbunyi jika aktif DAN tidak di-mute
  if (!buzzerActive || buzzerMuted) {
    noTone(BUZZER_PIN);
    return;
  }

  unsigned long currentMillis = millis();

  if (buzzerOn && currentMillis - buzzerTimer >= 300) {
    noTone(BUZZER_PIN);
    buzzerOn = false;
    buzzerTimer = currentMillis;
  } 
  else if (!buzzerOn && currentMillis - buzzerTimer >= 200) {
    tone(BUZZER_PIN, 1200);
    buzzerOn = true;
    buzzerTimer = currentMillis;
  }
}

// ================== SHIFT REGISTER UPDATE ==================
void updateShiftRegisters(bool ledArray[16]) {
  digitalWrite(LATCH_PIN, LOW);
  for (int i = 15; i >= 0; i--) {
    digitalWrite(CLOCK_PIN, LOW);
    digitalWrite(DATA_PIN, ledArray[i] ? HIGH : LOW);
    digitalWrite(CLOCK_PIN, HIGH);
  }
  digitalWrite(LATCH_PIN, HIGH);
}
