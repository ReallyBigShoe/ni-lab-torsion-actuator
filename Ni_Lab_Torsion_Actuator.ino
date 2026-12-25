#include <ESP32Servo.h>
#include <LiquidCrystal.h>
#include <math.h>

// ---------------- Pin assignments ----------------
constexpr int SERVO_PIN        = 25;
constexpr int ANGLE_SENSOR_PIN = 26;
constexpr int AMPLITUDE_POT_PIN = 35;
constexpr int FREQUENCY_POT_PIN = 34;

// Existing parallel LCD wiring: RS, E, D4, D5, D6, D7
LiquidCrystal lcd(15, 13, 23, 16, 17, 4);

Servo twistServo;

// ---------------- Motion limits ----------------
constexpr float SERVO_CENTER_DEG = 65.0f;
constexpr float MAX_SERVO_AMPLITUDE_DEG = 60.0f;
constexpr float GEAR_REDUCTION = 4.0f;

// Frequency range controlled by the frequency potentiometer.
constexpr float MIN_FREQUENCY_HZ = 0.05f;
constexpr float MAX_FREQUENCY_HZ = 10.00f;

// Angle sensor values (potentiometer)
constexpr float POT_TRAVEL_DEG = 270.0f;
constexpr float ADC_FULL_SCALE = 4095.0f;

constexpr unsigned long SERVO_UPDATE_MS = 10;
constexpr unsigned long LCD_UPDATE_MS   = 150;
constexpr unsigned long SERIAL_UPDATE_MS = 100;

// Smaller values make knob changes and angle readings steadier but slower.
constexpr float CONTROL_FILTER_ALPHA = 0.08f;
constexpr float ANGLE_FILTER_ALPHA   = 0.08f;

float filteredAmplitudeADC = 0.0f;
float filteredFrequencyADC = 0.0f;
float filteredAngleADC = 0.0f;
float angleZeroADC = 0.0f;

float phaseRadians = 0.0f;
float commandedServoAngle = SERVO_CENTER_DEG;
float servoAmplitudeDeg = 0.0f;
float frequencyHz = MIN_FREQUENCY_HZ;
float measuredOutputAngleDeg = 0.0f;

unsigned long previousMotionMs = 0;
unsigned long previousLcdMs = 0;
unsigned long previousSerialMs = 0;

float readAveragedADC(int pin, int samples = 32) {
  uint32_t total = 0;

  for (int i = 0; i < samples; ++i) {
    total += analogRead(pin);
  }

  return (float)total / samples;
}

float mapFloat(float value,
               float inputMin,
               float inputMax,
               float outputMin,
               float outputMax) {
  return outputMin +
         (value - inputMin) * (outputMax - outputMin) /
         (inputMax - inputMin);
}

void commandServo(float angleDeg) {
  angleDeg = constrain(angleDeg, 0.0f, 180.0f);

  // Matching the 1000-2000 us range used when the servo is attached.
  int pulseWidthUs = 1000 + (int)(angleDeg * 1000.0f / 180.0f);
  twistServo.writeMicroseconds(pulseWidthUs);
}

void printPaddedLine(uint8_t row, const char *text) {
  char line[17];
  snprintf(line, sizeof(line), "%-16.16s", text);
  lcd.setCursor(0, row);
  lcd.print(line);
}

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);

  pinMode(ANGLE_SENSOR_PIN, INPUT);
  pinMode(AMPLITUDE_POT_PIN, INPUT);
  pinMode(FREQUENCY_POT_PIN, INPUT);

  lcd.begin(16, 2);
  printPaddedLine(0, "Torsion control");
  printPaddedLine(1, "Centering...");

  twistServo.setPeriodHertz(50);
  twistServo.attach(SERVO_PIN, 1000, 2000);

  // Zero the angle sensor at the center of the oscillation.
  commandServo(SERVO_CENTER_DEG);
  delay(1500);

  angleZeroADC = readAveragedADC(ANGLE_SENSOR_PIN, 200);
  filteredAngleADC = angleZeroADC;
  filteredAmplitudeADC = readAveragedADC(AMPLITUDE_POT_PIN, 100);
  filteredFrequencyADC = readAveragedADC(FREQUENCY_POT_PIN, 100);

  previousMotionMs = millis();

  Serial.println("Torsion controller started.");
  Serial.print("Center-position angle ADC: ");
  Serial.println(angleZeroADC, 2);
}

void loop() {
  unsigned long now = millis();

  // Read and smooth both control potentiometers.
  float newAmplitudeADC = readAveragedADC(AMPLITUDE_POT_PIN, 16);
  float newFrequencyADC = readAveragedADC(FREQUENCY_POT_PIN, 16);

  filteredAmplitudeADC +=
      CONTROL_FILTER_ALPHA * (newAmplitudeADC - filteredAmplitudeADC);
  filteredFrequencyADC +=
      CONTROL_FILTER_ALPHA * (newFrequencyADC - filteredFrequencyADC);

  servoAmplitudeDeg = mapFloat(filteredAmplitudeADC,
                               0.0f,
                               ADC_FULL_SCALE,
                               0.0f,
                               MAX_SERVO_AMPLITUDE_DEG);

  frequencyHz = mapFloat(filteredFrequencyADC,
                         0.0f,
                         ADC_FULL_SCALE,
                         MIN_FREQUENCY_HZ,
                         MAX_FREQUENCY_HZ);

  // Advance phase continuously so changing frequency does not cause a jump.
  if (now - previousMotionMs >= SERVO_UPDATE_MS) {
    float deltaTimeSeconds = (now - previousMotionMs) / 1000.0f;
    previousMotionMs = now;

    phaseRadians += 2.0f * PI * frequencyHz * deltaTimeSeconds;

    if (phaseRadians >= 2.0f * PI) {
      phaseRadians = fmod(phaseRadians, 2.0f * PI);
    }

    commandedServoAngle =
        SERVO_CENTER_DEG + servoAmplitudeDeg * sin(phaseRadians);

    commandServo(commandedServoAngle);
  }

  // Continuously smooth the output-shaft angle measurement.
  float newAngleADC = readAveragedADC(ANGLE_SENSOR_PIN, 32);
  filteredAngleADC +=
      ANGLE_FILTER_ALPHA * (newAngleADC - filteredAngleADC);

  measuredOutputAngleDeg =
      (filteredAngleADC - angleZeroADC) * POT_TRAVEL_DEG / ADC_FULL_SCALE;

  if (now - previousLcdMs >= LCD_UPDATE_MS) {
    previousLcdMs = now;

    // Display theoretical sample-side amplitude after the 4:1 reduction.
    float outputAmplitudeDeg = servoAmplitudeDeg / GEAR_REDUCTION;

    char firstLine[17];
    char secondLine[17];

    snprintf(firstLine,
             sizeof(firstLine),
             "A:%4.1f F:%4.2f",
             outputAmplitudeDeg,
             frequencyHz);

    snprintf(secondLine,
             sizeof(secondLine),
             "Angle:%+6.2fdeg",
             measuredOutputAngleDeg);

    printPaddedLine(0, firstLine);
    printPaddedLine(1, secondLine);
  }

  if (now - previousSerialMs >= SERIAL_UPDATE_MS) {
    previousSerialMs = now;

    Serial.print("Output amplitude command: ");
    Serial.print(servoAmplitudeDeg / GEAR_REDUCTION, 2);
    Serial.print(" deg | Frequency: ");
    Serial.print(frequencyHz, 3);
    Serial.print(" Hz | Measured angle: ");
    Serial.print(measuredOutputAngleDeg, 2);
    Serial.print(" deg | Servo command: ");
    Serial.println(commandedServoAngle, 2);
  }
}
