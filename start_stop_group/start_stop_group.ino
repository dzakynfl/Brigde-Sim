// SS1–SS5: menggunakan 2 pin (NO dan NC)
const char *buttonNames[5] = {"SS1", "SS2", "SS3", "SS4", "SS5"};
const int buttonOnPins[5] = {2, 3, 4, 5, 6};       // NO (ON)
const int buttonOffPins[5] = {22, 23, 24, 27, 28}; // NC (OFF)
int prevButtonState[5] = {-1, -1, -1, -1, -1};     // 1 (ON), 0 (OFF)

// CVS = NO, ES1–ES3 = NC
const char *singleButtonNames[4] = {"CVS", "ES1", "ES2", "ES3"};
const int singleButtonPins[4] = {7, 8, 9, 10};
int prevSingleButtonState[4];

// Switch toggle: ABDN, ALRM, MNL
const char *switchNames[3] = {"ABDN", "ALRM", "MNL"};
const int switchPins[3] = {11, 12, 13};
const int relayPins[3] = {29, 30, 31}; // Output relay aktif LOW
int prevSwitchState[3];
bool relayState[3] = {false, false, false};

// Serial LED control (relay aktif LOW)
const int led1RelayPin = 25;
const int led2RelayPin = 26;
bool led1State = false;
bool led2State = false;

// Dimmer
const int dimmerPin = A0;
int prevDimmerValue = -1;

// Tambahan 4 switch window
const char *windowSwitchNames[4] = {"WP1", "WP2", "WS1", "WS2"};
const int windowSwitchPins[4] = {32, 33, 34, 35}; // Ganti sesuai pin yang Anda pakai
int prevWindowSwitchState[4] = {HIGH, HIGH, HIGH, HIGH};

void setup()
{
    Serial.begin(115200);
    Serial.println("Controller 4");

    // SS1–SS5 setup (NO dan NC)
    for (int i = 0; i < 5; i++)
    {
        pinMode(buttonOnPins[i], INPUT_PULLUP);
        pinMode(buttonOffPins[i], INPUT_PULLUP);
    }

    // CVS & Emergency Stop buttons
    for (int i = 0; i < 4; i++)
    {
        pinMode(singleButtonPins[i], INPUT_PULLUP);
        prevSingleButtonState[i] = digitalRead(singleButtonPins[i]);
    }

    // Switch toggle + relay (aktif LOW)
    for (int i = 0; i < 3; i++)
    {
        pinMode(switchPins[i], INPUT_PULLUP);
        pinMode(relayPins[i], OUTPUT);
        digitalWrite(relayPins[i], HIGH); // default OFF (HIGH = tidak aktif)
        prevSwitchState[i] = digitalRead(switchPins[i]);
        relayState[i] = false;
    }

    // Serial LED relays (aktif LOW)
    pinMode(led1RelayPin, OUTPUT);
    pinMode(led2RelayPin, OUTPUT);
    digitalWrite(led1RelayPin, HIGH); // default mati
    digitalWrite(led2RelayPin, HIGH); // default mati

    // Setup untuk window switch
    for (int i = 0; i < 4; i++)
    {
        pinMode(windowSwitchPins[i], INPUT_PULLUP);
        prevWindowSwitchState[i] = digitalRead(windowSwitchPins[i]);
    }
}

void loop()
{
    // SS1–SS5 logic (2 pin: NO dan NC)
    for (int i = 0; i < 5; i++)
    {
        bool startPressed = digitalRead(buttonOnPins[i]) == LOW;   // NO aktif saat ditekan
        bool stopReleased = digitalRead(buttonOffPins[i]) == HIGH; // NC = HIGH saat ditekan (karena normally closed terbuka)

        static bool wasStartPressed[5] = {false};
        static bool wasStopReleased[5] = {false};

        // Tombol START ditekan
        if (startPressed && !wasStartPressed[i])
        {
            wasStartPressed[i] = true;
            prevButtonState[i] = 1;
            Serial.print(buttonNames[i]);
            Serial.print(":");
            Serial.println("1");
        }
        else if (!startPressed)
        {
            wasStartPressed[i] = false;
        }

        // Tombol STOP ditekan (NC jadi HIGH)
        if (stopReleased && !wasStopReleased[i])
        {
            wasStopReleased[i] = true;
            prevButtonState[i] = 0;
            Serial.print(buttonNames[i]);
            Serial.print(":");
            Serial.println("0");
        }
        else if (!stopReleased)
        {
            wasStopReleased[i] = false;
        }
    }

    // CVS = NO
    int cvsState = digitalRead(singleButtonPins[0]);
    static int prevCvsState = cvsState;
    if (cvsState != prevCvsState)
    {
        prevCvsState = cvsState;
        Serial.print("CVS:");
        Serial.println(cvsState == LOW ? "1" : "0");
    }

    // ES1–ES3 = NC
    for (int i = 1; i < 4; i++)
    {
        int currentState = digitalRead(singleButtonPins[i]);
        if (currentState != prevSingleButtonState[i])
        {
            prevSingleButtonState[i] = currentState;
            Serial.print(singleButtonNames[i]);
            Serial.print(":");
            Serial.println(currentState == HIGH ? "1" : "0"); // karena NC
        }
    }

    // Switch toggle: ABDN, ALRM, MNL (relay aktif LOW)
    for (int i = 0; i < 3; i++)
    {
        int currentState = digitalRead(switchPins[i]);
        if (prevSwitchState[i] == HIGH && currentState == LOW)
        {
            relayState[i] = !relayState[i];
            digitalWrite(relayPins[i], relayState[i] ? LOW : HIGH); // aktif LOW
            Serial.print(switchNames[i]);
            Serial.print(":");
            Serial.println(relayState[i] ? "1" : "0");
        }
        prevSwitchState[i] = currentState;
    }

    // Serial command control for LED1 and LED2 (aktif LOW)
    if (Serial.available() > 0)
    {
        String input = Serial.readStringUntil('\n');
        input.trim();
        if (input.equalsIgnoreCase("LED1:1"))
        {
            digitalWrite(led1RelayPin, LOW); // aktif
            led1State = true;
        }
        else if (input.equalsIgnoreCase("LED1:0"))
        {
            digitalWrite(led1RelayPin, HIGH); // mati
            led1State = false;
        }
        else if (input.equalsIgnoreCase("LED2:1"))
        {
            digitalWrite(led2RelayPin, LOW);
            led2State = true;
        }
        else if (input.equalsIgnoreCase("LED2:0"))
        {
            digitalWrite(led2RelayPin, HIGH);
            led2State = false;
        }
        else if (input.startsWith("GA"))
        {
            int idxSeparator = input.indexOf(':');
            if (idxSeparator > 2)
            {
                String numStr = input.substring(2, idxSeparator);
                int relayNum = numStr.toInt(); // nomor relay (1-3)
                String stateStr = input.substring(idxSeparator + 1);

                if (relayNum >= 1 && relayNum <= 3)
                {
                    bool newState = (stateStr == "1");
                    relayState[relayNum - 1] = newState;
                    digitalWrite(relayPins[relayNum - 1], newState ? LOW : HIGH);

                    // Kirim status balik ke Serial
                    Serial.print("GA");
                    Serial.print(relayNum);
                    Serial.print(":");
                    Serial.println(newState ? "1" : "0");
                }
            }
        }
    }

    // Dimmer analog read
    int dimmerRaw = analogRead(dimmerPin);
    int dimmerValue = map(dimmerRaw, 0, 1023, 0, 255);
    if (dimmerValue != prevDimmerValue)
    {
        prevDimmerValue = dimmerValue;
        Serial.print("DMR:");
        Serial.println(dimmerValue);
    }

    // Window switch ON/OFF (print serial saja)
    for (int i = 0; i < 4; i++)
    {
        int currentState = digitalRead(windowSwitchPins[i]);
        if (currentState != prevWindowSwitchState[i])
        {
            prevWindowSwitchState[i] = currentState;
            Serial.print(windowSwitchNames[i]);
            Serial.print(":");
            Serial.println(currentState == LOW ? "1" : "0");
        }
    }

    delay(50); // debounce
}
