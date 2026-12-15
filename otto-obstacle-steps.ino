#include <Otto.h>
#include <EEPROM.h>

Otto Otto;

// Otto DIY ATmega328P IO Shield pin assignments
#define LeftLeg   2
#define RightLeg  3
#define LeftFoot  4
#define RightFoot 5
#define Buzzer    13

// HC-SR04 Ultrasonic pins
#define TRIG_PIN  8
#define ECHO_PIN  9

const int MIN_SAFE_CM = 10;
const int MAX_SAFE_CM = 15;
const int STEP_PERIOD_MS = 1000;
const unsigned long CLEAR_WAIT_MS = 3000;     // Must stay clear for 3s before stepping forward
const unsigned long DEBUG_WINDOW_MS = 2000;   // 2s boot window to send 'd'

int8_t trimYL = 0;
int8_t trimYR = 0;
int8_t trimRL = 0;
int8_t trimRR = 0;

long backwardStepsTaken = 0;
unsigned long clearSinceMs = 0;
bool trackingClearTime = false;

long readDistanceCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000);
  if (duration == 0) {
    return -1;
  }
  return duration * 0.034 / 2;
}

int8_t readTrimByte(int addr) {
  int val = EEPROM.read(addr);
  if (val > 128) val -= 256;
  return (int8_t)val;
}

void writeTrimByte(int addr, int8_t val) {
  EEPROM.write(addr, (uint8_t)val);
}

void printTrims() {
  Serial.print("Trims -> YL (LeftLeg): ");
  Serial.print(trimYL);
  Serial.print(" | YR (RightLeg): ");
  Serial.print(trimYR);
  Serial.print(" | RL (LeftFoot): ");
  Serial.print(trimRL);
  Serial.print(" | RR (RightFoot): ");
  Serial.println(trimRR);
}

void calib_homePos() {
  int servoPos[4];
  servoPos[0] = 90;
  servoPos[1] = 90;
  servoPos[2] = 90;
  servoPos[3] = 90;
  Otto._moveServos(500, servoPos);
  Otto.detachServos();
}

void applyAndHome() {
  Otto.setTrims(trimYL, trimYR, trimRL, trimRR);
  calib_homePos();
  Otto.saveTrimsOnEEPROM();
}

void applyAndHome1() {
  Otto.setTrims(trimYL, trimYR, trimRL, trimRR);
  Otto.home();
}

void printCalibrationHelp() {
  Serial.println("=== DEBUG / CALIBRATION MODE ===");
  printTrims();
  Serial.println("Commands:");
  Serial.println("  h : Home stance");
  Serial.println("  w : Test walk forward 2 steps");
  Serial.println("  b : Test walk backward 2 steps");
  Serial.println("  q / a : YL (LeftLeg)  +1 / -1");
  Serial.println("  z / c : YR (RightLeg) +1 / -1");
  Serial.println("  t / g : RL (LeftFoot) +1 / -1");
  Serial.println("  u / j : RR (RightFoot) +1 / -1");
  Serial.println("  p : Print trims");
  Serial.println("  s : Save trims to EEPROM (addresses 0..3)");
  Serial.println("  0 : Reset trims in memory to 0 (then 's' to save)");
  Serial.println("  x : Exit debug mode and return to normal operation");
  Serial.println("================================");
}

bool consumeDebugCommandIfPressed() {
  while (Serial.available() > 0) {
    char incoming = (char)Serial.read();
    if (incoming == 'd' || incoming == 'D') {
      // Flush any trailing newline/carriage return after 'd'
      while (Serial.available() > 0) {
        char peekNext = (char)Serial.peek();
        if (peekNext == '\r' || peekNext == '\n') {
          Serial.read();
        } else {
          break;
        }
      }
      return true;
    }
  }
  return false;
}

bool waitForBootDebugCommand() {
  Serial.println("Boot window: send 'd' within 2 seconds to enter debug mode...");
  unsigned long startMs = millis();

  while (millis() - startMs < DEBUG_WINDOW_MS) {
    if (consumeDebugCommandIfPressed()) {
      return true;
    }
  }
  return false;
}

void runCalibrationMode() {
  printCalibrationHelp();
  applyAndHome();

  // Reset normal-loop clear timer state when entering debug mode
  trackingClearTime = false;
  clearSinceMs = 0;

  bool exitDebug = false;
  while (!exitDebug) {
    if (Serial.available() > 0) {
      char cmd = (char)Serial.read();
      if (cmd == '\r' || cmd == '\n') continue;

      switch (cmd) {
        case 'h':
          applyAndHome();
          Serial.println("Homed.");
          break;
        case 'w':
          Otto.setTrims(trimYL, trimYR, trimRL, trimRR);
          Otto.walk(2, STEP_PERIOD_MS, 1);
          Otto.home();
          Serial.println("Walked forward 2 steps.");
          break;
        case 'b':
          Otto.setTrims(trimYL, trimYR, trimRL, trimRR);
          Otto.walk(2, STEP_PERIOD_MS, -1);
          Otto.home();
          Serial.println("Walked backward 2 steps.");
          break;
        case 'q': trimYL++; applyAndHome(); break;
        case 'a': trimYL--; applyAndHome(); break;
        case 'z': trimYR++; applyAndHome(); break;
        case 'c': trimYR--; applyAndHome(); break;
        case 't': trimRL++; applyAndHome(); break;
        case 'g': trimRL--; applyAndHome(); break;
        case 'u': trimRR++; applyAndHome(); break;
        case 'j': trimRR--; applyAndHome(); break;
        case 'p': printTrims(); break;
        case '0':
          trimYL = trimYR = trimRL = trimRR = 0;
          applyAndHome();
          Serial.println("Trims zeroed in RAM (press 's' to save to EEPROM).");
          printTrims();
          break;
        case 's':
          writeTrimByte(0, trimYL);
          writeTrimByte(1, trimYR);
          writeTrimByte(2, trimRL);
          writeTrimByte(3, trimRR);
          Serial.println("Saved trims to EEPROM (0..3).");
          printTrims();
          break;
        case 'x':
        case 'X':
          Otto.setTrims(trimYL, trimYR, trimRL, trimRR);
          Otto.home();
          Serial.println("Exiting debug mode -> returning to normal operation.");
          exitDebug = true;
          break;
        default:
          break;
      }
    }
  }
}

bool hasObstacle(long dist) {
  return (dist > 0 && dist < MAX_SAFE_CM);
}

void setup() {
  Serial.begin(9600);
  delay(300);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  Otto.init(LeftLeg, RightLeg, LeftFoot, RightFoot, true, Buzzer);

  trimYL = readTrimByte(0);
  trimYR = readTrimByte(1);
  trimRL = readTrimByte(2);
  trimRR = readTrimByte(3);
  Otto.setTrims(trimYL, trimYR, trimRL, trimRR);

  Otto.home();

  if (waitForBootDebugCommand()) {
    runCalibrationMode();
  }

  Otto.home();
  delay(1000);
  Serial.println("Normal operation started. Send 'd' anytime to enter debug mode.");
}

void loop() {
  // Allow entering debug mode anytime during normal operation
  if (consumeDebugCommandIfPressed()) {
    runCalibrationMode();
    return;
  }

  long dist = readDistanceCm();
  unsigned long now = millis();

  if (hasObstacle(dist)) {
    trackingClearTime = false;
    clearSinceMs = 0;

    int stepsToBack = (dist < MIN_SAFE_CM) ? 2 : 1;
    Serial.print("Obstacle at ");
    Serial.print(dist);
    Serial.print(" cm -> walking backward ");
    Serial.print(stepsToBack);
    Serial.println(" step(s)");

    Otto.walk(stepsToBack, STEP_PERIOD_MS, -1);
    backwardStepsTaken += stepsToBack;

    Serial.print("Total backward steps taken: ");
    Serial.println(backwardStepsTaken);
    delay(150);
    return;
  }

  if (consumeDebugCommandIfPressed()) {
    runCalibrationMode();
    return;
  }

  if (backwardStepsTaken > 0) {
    if (!trackingClearTime) {
      trackingClearTime = true;
      clearSinceMs = now;
      Serial.println("Path clear -> waiting 3 seconds before moving forward...");
    }

    if (now - clearSinceMs >= CLEAR_WAIT_MS) {
      Serial.print("Clear for 3s -> walking forward 1 step (remaining backward steps: ");
      Serial.print(backwardStepsTaken);
      Serial.println(")");

      Otto.walk(1, STEP_PERIOD_MS, 1);
      backwardStepsTaken--;
      Serial.print("Backward steps remaining: ");
      Serial.println(backwardStepsTaken);
    }

    delay(150);
  } else {
    trackingClearTime = false;
    clearSinceMs = 0;
    Otto.home();
    delay(200);
  }
}