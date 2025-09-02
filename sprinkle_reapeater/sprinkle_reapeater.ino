const int NUM_OUTPUTS = 17; // Total relay/LED aktif LOW

const char *labelNames[NUM_OUTPUTS] = {
    "FASC", "FAAD", "FABD", "FACD", "FADD", "FAS",
    "OSLP", "OSAD", "OSBD", "OSCD", "OSDD", "OSS",
    "F1", "F2", "LMPT", "BM"};

// Pin input tombol
const int buttonPins[NUM_OUTPUTS] = {
    2, 3, 4, 5, 6, 7,     // Fire Alarm
    8, 9, 10, 11, 12, 13, // Out of Service
    14, 15, 16, 17        // Control (Fire1–BuzzerMute)
};

// Pin output relay/LED (aktif LOW)
const int relayPins[NUM_OUTPUTS] = {
    22, 23, 24, 25, 26, 27,
    28, 29, 30, 31, 32, 33,
    34, 35, 36, 37};

// Power ON switch (tidak ada relay)
const int powerSwitchPin = 19;

// Relay khusus buzzer (tidak dari tombol, hanya via serial)
const int buzzerRelayPin = 38;

// Potensiometer
const int dimmerPin = A0;

int prevButtonState[NUM_OUTPUTS];
bool outputState[NUM_OUTPUTS] = {0};

int prevPowerState = HIGH;
bool buzzerState = false;
int prevDimmerValue = -1;

void setup()
{
    Serial.begin(115200);

    for (int i = 0; i < NUM_OUTPUTS; i++)
    {
        pinMode(buttonPins[i], INPUT_PULLUP); // tombol
        pinMode(relayPins[i], OUTPUT);        // relay/LED
        digitalWrite(relayPins[i], HIGH);     // relay OFF (aktif LOW)
        prevButtonState[i] = digitalRead(buttonPins[i]);
    }

    pinMode(powerSwitchPin, INPUT_PULLUP);
    pinMode(buzzerRelayPin, OUTPUT);
    digitalWrite(buzzerRelayPin, HIGH); // buzzer OFF

    Serial.println("Controller 7");
}

void loop()
{
    handleToggleSwitches();
    handlePowerSwitch();
    handleSerialCommands();
    handleDimmer();
    delay(50); // debouncing
}

void handleToggleSwitches()
{
    for (int i = 0; i < NUM_OUTPUTS; i++)
    {
        int currentState = digitalRead(buttonPins[i]);
        if (prevButtonState[i] == HIGH && currentState == LOW)
        {
            outputState[i] = !outputState[i];
            digitalWrite(relayPins[i], outputState[i] ? LOW : HIGH); // aktif LOW
            Serial.print(labelNames[i]);
            Serial.print(":");
            Serial.println(outputState[i] ? "1" : "0");
        }
        prevButtonState[i] = currentState;
    }
}

void handlePowerSwitch()
{
    int currentPowerState = digitalRead(powerSwitchPin);
    if (currentPowerState != prevPowerState)
    {
        prevPowerState = currentPowerState;
        Serial.print("POW:");
        Serial.println(currentPowerState == LOW ? "1" : "0");
    }
}

void handleSerialCommands()
{
    if (Serial.available())
    {
        String cmd = Serial.readStringUntil('\n');
        cmd.trim();

        if (cmd.equalsIgnoreCase("BZ:1"))
        {
            digitalWrite(buzzerRelayPin, LOW); // aktif LOW → buzzer ON
            buzzerState = true;
        }
        else if (cmd.equalsIgnoreCase("BZ:0"))
        {
            digitalWrite(buzzerRelayPin, HIGH); // buzzer OFF
            buzzerState = false;
        }

        if (cmd.startsWith("WS"))
        {
            int idxSeparator = cmd.indexOf(':');
            if (idxSeparator > 2)
            {
                String numStr = cmd.substring(2, idxSeparator);
                int relayNum = numStr.toInt(); // nomor relay (1-10)
                String stateStr = cmd.substring(idxSeparator + 1);

                if (relayNum >= 1 && relayNum <= 16)
                {
                    bool newState = (stateStr == "1");
                    outputState[relayNum - 1] = newState;
                    digitalWrite(relayPins[relayNum - 1], newState ? LOW : HIGH);

                    // Kirim status balik ke Serial
                    Serial.print("WS");
                    Serial.print(relayNum);
                    Serial.print(":");
                    Serial.println(newState ? "1" : "0");
                }
            }
        }
    }
}

void handleDimmer()
{
    int dimRaw = analogRead(dimmerPin);
    int dimVal = map(dimRaw, 0, 1023, 0, 255);
    if (dimVal != prevDimmerValue)
    {
        prevDimmerValue = dimVal;
        Serial.print("DIM:");
        Serial.println(dimVal);
    }
}
