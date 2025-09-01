#include <Servo.h>

// === Motor DC (BTS7960) ===
#define R_EN 7
#define L_EN 8
#define R_PWM 5
#define L_PWM 6
int motorPWM = 0;

// === Servo ===
Servo motorServo;
const int servoPin = 9;
const int SERVO_KIRI = 70;
const int SERVO_KANAN = 110;
const int SERVO_STOP = 90;

// === Input Digital ===
const int leverUpPin = 27;
const int leverDownPin = 28;
const int leverLeftPin = 29;
const int leverRightPin = 30;
const int switchOnOffPin = 22;
const int toggle1Pin = 25;
const int toggle2Pin = 23;

// === Relay Output (aktif LOW) ===
const int relay1Pin = 26;
const int relay2Pin = 24;

// === Toggle Status ===
bool toggle1State = false;
bool toggle2State = false;

// === Serial Input ===
String inputString = "";
bool newData = false;

enum LeverState {
  LEVER_NEUTRAL = 0,
  LEVER_UP,
  LEVER_DOWN,
  LEVER_LEFT,
  LEVER_RIGHT
};

LeverState currentLeverState = LEVER_NEUTRAL;
LeverState lastLeverState = LEVER_NEUTRAL;


void setup() {
  Serial.begin(115200);

  // Motor DC
  pinMode(R_EN, OUTPUT);
  pinMode(L_EN, OUTPUT);
  pinMode(R_PWM, OUTPUT);
  pinMode(L_PWM, OUTPUT);
  digitalWrite(R_EN, HIGH);
  digitalWrite(L_EN, HIGH);
  analogWrite(R_PWM, 0);
  analogWrite(L_PWM, 0);

  // Servo
  motorServo.attach(servoPin);
  motorServo.write(SERVO_STOP);

  // Input digital
  pinMode(leverUpPin, INPUT_PULLUP);
  pinMode(leverDownPin, INPUT_PULLUP);
  pinMode(leverLeftPin, INPUT_PULLUP);
  pinMode(leverRightPin, INPUT_PULLUP);
  pinMode(switchOnOffPin, INPUT_PULLUP);
  pinMode(toggle1Pin, INPUT_PULLUP);
  pinMode(toggle2Pin, INPUT_PULLUP);

  // Relay
  pinMode(relay1Pin, OUTPUT);
  pinMode(relay2Pin, OUTPUT);
  digitalWrite(relay1Pin, LOW);  // off (karena aktif LOW)
  digitalWrite(relay2Pin, LOW);

  Serial.println("Controller 8");
}

void loop() {
  // === Baca Serial ===
  while (Serial.available() > 0) {
    char inChar = Serial.read();
    if (inChar == '\r' || inChar == '\n') {
      if (inputString.length() > 0) {
        newData = true;
      }
    } else {
      inputString += inChar;
    }
  }

  if (newData) {
    if (inputString.charAt(0) == 'R' || inputString.charAt(0) == 'L') {
      char arah = inputString.charAt(0);
      int durasi = inputString.substring(1).toInt();
      durasi = constrain(durasi, 0, 5000);

      if (arah == 'R') {
        Serial.print("RAIS ");
        Serial.print(durasi);
        Serial.println(" ms");
        motorServo.write(SERVO_KIRI);
        delay(durasi);
        motorServo.write(SERVO_STOP);
      } else if (arah == 'L'){
        Serial.print("RAIP ");
        Serial.print(durasi);
        Serial.println(" ms");
        motorServo.write(SERVO_KANAN);
        delay(durasi);
        motorServo.write(SERVO_STOP);
      }

    } else {
      int pwmValue = inputString.toInt();
      pwmValue = constrain(pwmValue, 0, 255);
      motorPWM = pwmValue;

      analogWrite(R_PWM, 0);
      analogWrite(L_PWM, motorPWM);

      Serial.print("PWM motor DC diset ke: ");
      Serial.println(motorPWM);
    }

    inputString = "";
    newData = false;
  }

  // === Deteksi perubahan ===

  // --- Monolever Detection with State Change Only ---
if (digitalRead(leverUpPin) == LOW) {
  currentLeverState = LEVER_UP;
} else if (digitalRead(leverDownPin) == LOW) {
  currentLeverState = LEVER_DOWN;
} else if (digitalRead(leverLeftPin) == LOW) {
  currentLeverState = LEVER_LEFT;
} else if (digitalRead(leverRightPin) == LOW) {
  currentLeverState = LEVER_RIGHT;
} else {
  currentLeverState = LEVER_NEUTRAL;
}

// Print only if state changed
if (currentLeverState != lastLeverState) {
  switch (currentLeverState) {
    case LEVER_NEUTRAL:
      Serial.println("LV: 0");
      break;
    case LEVER_UP:
      Serial.println("LV: U");
      break;
    case LEVER_DOWN:
      Serial.println("LV: D");
      break;
    case LEVER_LEFT:
      Serial.println("LV: L");
      break;
    case LEVER_RIGHT:
      Serial.println("LV: R");
      break;
  }

  lastLeverState = currentLeverState;
}

  // --- Switch ON/OFF ---
  static bool lastSwitch = HIGH;
  bool nowSwitch = digitalRead(switchOnOffPin);
  if (nowSwitch != lastSwitch) {
    Serial.print("MNS: ");
    Serial.println(nowSwitch == LOW ? "1" : "0");
    lastSwitch = nowSwitch;
  }

  // --- Toggle 1 ---
  static bool lastToggle1 = HIGH;
  bool nowT1 = digitalRead(toggle1Pin);
  if (nowT1 == LOW && lastToggle1 == HIGH) {
    toggle1State = !toggle1State;
    digitalWrite(relay1Pin, toggle1State ? HIGH : LOW);
    Serial.print("BRUR: ");
    Serial.println(toggle1State ? "1" : "0");
    delay(50);
  }
  lastToggle1 = nowT1;

  // --- Toggle 2 ---
  static bool lastToggle2 = HIGH;
  bool nowT2 = digitalRead(toggle2Pin);
  if (nowT2 == LOW && lastToggle2 == HIGH) {
    toggle2State = !toggle2State;
    digitalWrite(relay2Pin, toggle2State ? HIGH : LOW);
    Serial.print("BRUL: ");
    Serial.println(toggle2State ? "1" : "0");
    delay(50);
  }
  lastToggle2 = nowT2;
}
