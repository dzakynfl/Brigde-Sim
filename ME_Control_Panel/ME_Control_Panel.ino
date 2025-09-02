// M/E Control Panel (P) dengan relay toggle & 2 dimmer potensiometer

// Panel P
const char *switchNamesP[9] = {
    "CTP",  // M/E Common Trip
    "CFP",  // M/E Common Fault
    "SFP",  // M/E Safety System Failure
    "POSP", // Control Position Confirm
    "LOCP", // Local Control
    "REMP", // Remote Control
    "ACKP", // Buzzer Acknowledge
    "LBP",  // Lamp/Buzzer Test
    "ESP"   // Emergency Stop
};
const int switchPinsP[9] = {2, 3, 4, 5, 6, 7, 8, 9, 10};
const int relayPinsP[9] = {22, 23, 24, 25, 26, 27, 28, 29, 30};
int prevSwitchStateP[9];
bool relayStateP[9] = {0};

// Panel S
const char *switchNamesS[9] = {
    "CTS",  // M/E Common Trip
    "CFS",  // M/E Common Fault
    "SFS",  // M/E Safety System Failure
    "POSS", // Control Position Confirm
    "LOCS", // Local Control
    "REMS", // Remote Control
    "ACKS", // Buzzer Acknowledge
    "LBS",  // Lamp/Buzzer Test
    "ESS"   // Emergency Stop
};
const int switchPinsS[9] = {11, 12, 13, 14, 15, 16, 17, 18, 19};
const int relayPinsS[9] = {31, 32, 33, 34, 35, 36, 37, 38, 39};
int prevSwitchStateS[9];
bool relayStateS[9] = {0};

// Dimmer Panel P & S
const int dimmer1PinP = A0;
const int dimmer2PinP = A1;
const int dimmer1PinS = A2;
const int dimmer2PinS = A3;
int prevDimmer1ValueP = -1;
int prevDimmer2ValueP = -1;
int prevDimmer1ValueS = -1;
int prevDimmer2ValueS = -1;

void setup()
{
    Serial.begin(115200);
    // Panel P
    for (int i = 0; i < 9; i++)
    {
        pinMode(switchPinsP[i], INPUT_PULLUP);
        pinMode(relayPinsP[i], OUTPUT);
        digitalWrite(relayPinsP[i], HIGH);
        prevSwitchStateP[i] = digitalRead(switchPinsP[i]);
        relayStateP[i] = false;
    }
    // Panel S
    for (int i = 0; i < 9; i++)
    {
        pinMode(switchPinsS[i], INPUT_PULLUP);
        pinMode(relayPinsS[i], OUTPUT);
        digitalWrite(relayPinsS[i], HIGH);
        prevSwitchStateS[i] = digitalRead(switchPinsS[i]);
        relayStateS[i] = false;
    }
    Serial.println("Controller 6");
}

void loop()
{
    // Panel P tombol toggle
    for (int i = 0; i < 9; i++)
    {
        int currentState = digitalRead(switchPinsP[i]);
        // Toggle relay saat tombol ditekan (rising edge)
        if (prevSwitchStateP[i] == LOW && currentState == HIGH)
        {
            relayStateP[i] = !relayStateP[i];
            digitalWrite(relayPinsP[i], relayStateP[i] ? LOW : HIGH);
            Serial.print(switchNamesP[i]);
            Serial.print(":");
            Serial.println(relayStateP[i] ? "1" : "0");
        }
        prevSwitchStateP[i] = currentState;
    }
    // Panel S tombol toggle
    for (int i = 0; i < 9; i++)
    {
        int currentState = digitalRead(switchPinsS[i]);
        // Toggle relay saat tombol ditekan (rising edge)
        if (prevSwitchStateS[i] == LOW && currentState == HIGH)
        {
            relayStateS[i] = !relayStateS[i];
            digitalWrite(relayPinsS[i], relayStateS[i] ? LOW : HIGH);
            Serial.print(switchNamesS[i]);
            Serial.print(":");
            Serial.println(relayStateS[i] ? "1" : "0");
        }
        prevSwitchStateS[i] = currentState;
    }

    // Dimmer Panel P
    int dimmer1ValueP = map(analogRead(dimmer1PinP), 0, 1023, 0, 255);
    if (dimmer1ValueP != prevDimmer1ValueP)
    {
        prevDimmer1ValueP = dimmer1ValueP;
        Serial.print("GDP:");
        Serial.println(dimmer1ValueP);
    }
    int dimmer2ValueP = map(analogRead(dimmer2PinP), 0, 1023, 0, 255);
    if (dimmer2ValueP != prevDimmer2ValueP)
    {
        prevDimmer2ValueP = dimmer2ValueP;
        Serial.print("IDP:");
        Serial.println(dimmer2ValueP);
    }
    // // Dimmer Panel S
    int dimmer1ValueS = map(analogRead(dimmer1PinS), 0, 1023, 0, 255);
    if (dimmer1ValueS != prevDimmer1ValueS)
    {
        prevDimmer1ValueS = dimmer1ValueS;
        Serial.print("GDS:");
        Serial.println(dimmer1ValueS);
    }
    int dimmer2ValueS = map(analogRead(dimmer2PinS), 0, 1023, 0, 255);
    if (dimmer2ValueS != prevDimmer2ValueS)
    {
        prevDimmer2ValueS = dimmer2ValueS;
        Serial.print("IDS:");
        Serial.println(dimmer2ValueS);
    }

    // --- Serial command handling ---
    if (Serial.available())
    {
        String cmd = Serial.readStringUntil('\n');
        cmd.trim();

        // Perintah relay WH1 - WH10
        if (cmd.startsWith("MEP"))
        {
            int idxSeparator = cmd.indexOf(':');
            if (idxSeparator > 2)
            {
                String numStr = cmd.substring(3, idxSeparator);
                int relayNum = numStr.toInt(); // nomor relay (1-10)
                String stateStr = cmd.substring(idxSeparator + 1);

                if (relayNum >= 1 && relayNum <= 9)
                {
                    bool newState = (stateStr == "1");
                    relayStateP[relayNum - 1] = newState;
                    digitalWrite(relayPinsP[relayNum - 1], newState ? LOW : HIGH);

                    // Kirim status balik ke Serial
                    Serial.print("MEP");
                    Serial.print(relayNum);
                    Serial.print(":");
                    Serial.println(newState ? "1" : "0");
                }
            }
        }
        // Perintah relay
        else if (cmd.startsWith("MES"))
        {
            int idxSeparator = cmd.indexOf(':');
            if (idxSeparator > 2)
            {
                String numStr = cmd.substring(3, idxSeparator);
                int relayNum = numStr.toInt(); // nomor relay (1-10)
                String stateStr = cmd.substring(idxSeparator + 1);

                if (relayNum >= 1 && relayNum <= 9)
                {
                    bool newState = (stateStr == "1");
                    relayStateS[relayNum - 1] = newState;
                    digitalWrite(relayPinsS[relayNum - 1], newState ? LOW : HIGH);

                    // Kirim status balik ke Serial
                    Serial.print("MES");
                    Serial.print(relayNum);
                    Serial.print(":");
                    Serial.println(newState ? "1" : "0");
                }
            }
        }
    }

    delay(50); // Debouncing
}