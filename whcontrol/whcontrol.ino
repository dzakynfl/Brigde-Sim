// =============================
// WH Control Panel + Serial Control
// =============================

// WH Control Panel: DI1 - DI18 (pin 1 - 18)
const int whSwitchPins[18] = {
    18, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 42};

// Relay lampu tombol: DO1 - DO18 (pin 21 - 38)
const int whRelayPins[18] = {
    21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38};

int prevWhSwitchState[18];
bool relayState[18] = {0}; // Status relay toggle

// Mono lever steering
const int monoLeverLeftPin = 19;  // Pin Steering selector kiri
const int monoLeverRightPin = 20; // Pin Steering selector kanan
int prevMonoLeverStatus = -1;     // -1: awal, 0: netral, 1: kiri, 2: kanan

// Switch khusus (WH18 dan Emergency Stop)
const char *windowSwitchNames[2] = {"WH18", "WHS"};
const int windowSwitchPins[2] = {40, 41};
int prevWindowSwitchState[2];

// Buzzer config
const int buzzerPin = 43;
bool buzzerState = false;

void setup()
{
    Serial.begin(115200);

    // Setup WH switches & relays
    for (int i = 0; i < 18; i++)
    {
        pinMode(whSwitchPins[i], INPUT_PULLUP);
        pinMode(whRelayPins[i], OUTPUT);
        digitalWrite(whRelayPins[i], HIGH); // Relay mati awal (aktif LOW)
        prevWhSwitchState[i] = digitalRead(whSwitchPins[i]);
        relayState[i] = false;
    }

    // Mono lever
    pinMode(monoLeverLeftPin, INPUT_PULLUP);
    pinMode(monoLeverRightPin, INPUT_PULLUP);

    // Window switches
    for (int i = 0; i < 2; i++)
    {
        pinMode(windowSwitchPins[i], INPUT_PULLUP);
        prevWindowSwitchState[i] = digitalRead(windowSwitchPins[i]);
    }

    // Buzzer
    pinMode(buzzerPin, OUTPUT);
    digitalWrite(buzzerPin, HIGH); // Awal mati (aktif LOW)

    Serial.println("Controller 2");
}

void loop()
{
    // --- Mono lever logic ---
    int leftState = digitalRead(monoLeverLeftPin);
    int rightState = digitalRead(monoLeverRightPin);
    int monoLeverStatus = 0;

    if (leftState == LOW && rightState == HIGH)
        monoLeverStatus = 1;
    else if (leftState == HIGH && rightState == LOW)
        monoLeverStatus = 2;

    if (monoLeverStatus != prevMonoLeverStatus)
    {
        prevMonoLeverStatus = monoLeverStatus;
        if (monoLeverStatus == 1)
            Serial.println("SS:L");
        else if (monoLeverStatus == 2)
            Serial.println("SS:R");
        else
            Serial.println("SS:0");
    }

    // --- WH toggle relay logic ---
    for (int i = 0; i < 18; i++)
    {
        int currentState = digitalRead(whSwitchPins[i]);
        if (prevWhSwitchState[i] == HIGH && currentState == LOW)
        {
            relayState[i] = !relayState[i];
            digitalWrite(whRelayPins[i], relayState[i] ? LOW : HIGH);
            Serial.print("WH");
            Serial.print(i + 1);
            Serial.print(":");
            Serial.println(relayState[i] ? "1" : "0");
        }
        prevWhSwitchState[i] = currentState;
    }

    // --- Window switch monitoring ---
    for (int i = 0; i < 2; i++)
    {
        int currentState = digitalRead(windowSwitchPins[i]);
        if (currentState != prevWindowSwitchState[i])
        {
            prevWindowSwitchState[i] = currentState;
            Serial.print(windowSwitchNames[i]);
            Serial.print(":");
            if (i == 0) // WH18: LOW aktif
                Serial.println(currentState == LOW ? "1" : "0");
            else // E_stop: HIGH aktif
                Serial.println(currentState == HIGH ? "1" : "0");
        }
    }

    // --- Serial command handling ---
    if (Serial.available())
    {
        String cmd = Serial.readStringUntil('\n');
        cmd.trim();

        // Perintah buzzer
        if (cmd == "WHB:1")
        {
            digitalWrite(buzzerPin, LOW);
            buzzerState = true;
        }
        else if (cmd == "WHB:0")
        {
            digitalWrite(buzzerPin, HIGH);
            buzzerState = false;
        }
        // Perintah relay WH1 - WH10
        else if (cmd.startsWith("DO"))
        {
            int idxSeparator = cmd.indexOf(':');
            if (idxSeparator > 2)
            {
                String numStr = cmd.substring(2, idxSeparator);
                int relayNum = numStr.toInt(); // nomor relay (1-10)
                String stateStr = cmd.substring(idxSeparator + 1);

                if (relayNum >= 1 && relayNum <= 17)
                {
                    bool newState = (stateStr == "1");
                    relayState[relayNum - 1] = newState;
                    digitalWrite(whRelayPins[relayNum - 1], newState ? LOW : HIGH);

                    // Kirim status balik ke Serial
                    Serial.print("WH");
                    Serial.print(relayNum);
                    Serial.print(":");
                    Serial.println(newState ? "1" : "0");
                }
            }
        }
    }

    delay(50); // debounce sederhana
}
