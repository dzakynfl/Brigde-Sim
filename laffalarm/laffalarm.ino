const char *buttonNames[10] = {
    "ME1",  // No.1 Main Engine
    "ME2",  // No.2 Main Engine
    "GE1",  // No.1 Gen Engine
    "GE2",  // No.2 Gen Engine
    "GE3",  // No.3 Gen Engine
    "PUR",  // Purifiers
    "LOW",  // Low Level
    "PWR",  // Power
    "LAMP", // Lamp Test
    "BUZZ"  // Buzzer Stop
};

// Index relay yang bisa dikontrol via serial (ME1..PWR)
const int allowedSerialRelays[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
const int numAllowed = sizeof(allowedSerialRelays) / sizeof(allowedSerialRelays[0]);

const int buttonPins[10] = {2, 3, 4, 5, 6, 7, 8, 9, 10, 11};
const int relayPins[10] = {22, 23, 24, 25, 26, 27, 28, 29, 30, 31};
int prevButtonState[10];
bool ledState[10] = {0}; // Status LED/relay untuk toggle

const int dimmerPin = A0; // Pin analog untuk potensiometer
int prevDimmerValue = -1;

const int buzzerRelayPin = 12; // Output relay buzzer (ubah sesuai wiring)
bool buzzerState = false;

void setup()
{
    Serial.begin(115200);
    for (int i = 0; i < 10; i++)
    {
        pinMode(buttonPins[i], INPUT_PULLUP);
        pinMode(relayPins[i], OUTPUT);
        digitalWrite(relayPins[i], HIGH); // LED mati awal
        prevButtonState[i] = digitalRead(buttonPins[i]);
        ledState[i] = false;
    }
    pinMode(buzzerRelayPin, OUTPUT);
    digitalWrite(buzzerRelayPin, HIGH); // Buzzer mati awal
    Serial.println("Controller 5");
}

void loop()
{
    // Tombol toggle LED
    for (int i = 0; i < 10; i++)
    {
        int currentState = digitalRead(buttonPins[i]);
        // Deteksi rising edge (tombol ditekan)
        if (prevButtonState[i] == HIGH && currentState == LOW)
        {
            ledState[i] = !ledState[i]; // Toggle status LED
            digitalWrite(relayPins[i], ledState[i] ? LOW : HIGH);
            Serial.print(buttonNames[i]);
            Serial.print(":");
            Serial.println(ledState[i] ? "1" : "0");
        }
        prevButtonState[i] = currentState;
    }

    // Cek dimmer (potensiometer)
    int dimmerRaw = analogRead(dimmerPin);
    int dimmerValue = map(dimmerRaw, 0, 1023, 0, 255);
    if (dimmerValue != prevDimmerValue)
    {
        prevDimmerValue = dimmerValue;
        Serial.print("LD:");
        Serial.println(dimmerValue);
    }

    // Cek perintah serial untuk buzzer
    if (Serial.available() > 0)
    {
        String input = Serial.readStringUntil('\n');
        input.trim();
        if (input.equalsIgnoreCase("LB:1"))
        {
            digitalWrite(buzzerRelayPin, LOW); // Nyalakan relay buzzer
            buzzerState = true;
        }
        else if (input.equalsIgnoreCase("LB:0"))
        {
            digitalWrite(buzzerRelayPin, HIGH); // Matikan relay buzzer
            buzzerState = false;
        }

        if (input.startsWith("RA"))
        { // Command format: RLx:y
            int idxSeparator = input.indexOf(':');
            if (idxSeparator > 2)
            {
                int relayNum = input.substring(2, idxSeparator).toInt(); // ambil nomor relay (1-10)
                String stateStr = input.substring(idxSeparator + 1);

                // cek apakah relayNum masuk daftar allowed
                for (int i = 0; i < numAllowed; i++)
                {
                    if (relayNum == (allowedSerialRelays[i] + 1))
                    {
                        bool newState = (stateStr == "1");
                        ledState[relayNum - 1] = newState;
                        digitalWrite(relayPins[relayNum - 1], newState ? LOW : HIGH);

                        // Feedback serial
                        Serial.print(buttonNames[relayNum - 1]);
                        Serial.print(":");
                        Serial.println(newState ? "1" : "0");
                    }
                }
            }
        }
    }

    delay(50); // Debouncing
}