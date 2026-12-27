#include <Servo.h>

// Pin definitions
const int TRIG_PIN = 9;
const int ECHO_PIN = 10;
const int MOISTURE_PIN = A0;
const int SERVO_PIN = 6;

// Detection & moisture tuning (adjust to your setup)
const int TRIGGER_DISTANCE_CM = 12; // Object detected within 12 cm
const int WET_THRESHOLD = 650;      // Below = wet (~300-400), above = dry (higher)

// Servo angles (adjust to match your flap and dry/wet bins)
const int DRY_ANGLE = 45;
const int CENTER_ANGLE = 90;
const int WET_ANGLE = 135;

Servo flapServo;

long readDistanceCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000); // 30 ms timeout
  if (duration == 0) {
    return 999; // Out of range / no echo
  }
  return (duration * 0.0343) / 2;
}

int readAveragedMoisture() {
  long sum = 0;
  const int samples = 12;
  for (int i = 0; i < samples; i++) {
    sum += analogRead(MOISTURE_PIN);
    delay(15);
  }
  return sum / samples;
}

void moveFlapSmoothly(int targetAngle) {
  int currentAngle = flapServo.read();
  if (currentAngle < targetAngle) {
    for (int pos = currentAngle; pos <= targetAngle; pos += 2) {
      flapServo.write(pos);
      delay(12);
    }
  } else {
    for (int pos = currentAngle; pos >= targetAngle; pos -= 2) {
      flapServo.write(pos);
      delay(12);
    }
  }
  flapServo.write(targetAngle);
}

void setup() {
  Serial.begin(9600);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  flapServo.attach(SERVO_PIN);
  flapServo.write(CENTER_ANGLE);
  delay(500);

  Serial.println("Dry & Wet Waste Separator (Ultrasonic + Moisture) Ready");
}

void loop() {
  long distance = readDistanceCm();

  if (distance > 1 && distance <= TRIGGER_DISTANCE_CM) {
    delay(250); // Allow waste to settle onto the flap and probes
    long confirmDistance = readDistanceCm();

    if (confirmDistance > 1 && confirmDistance <= TRIGGER_DISTANCE_CM + 3) {
      int moistureValue = readAveragedMoisture();

      Serial.print("Distance: ");
      Serial.print(confirmDistance);
      Serial.print(" cm | Moisture: ");
      Serial.print(moistureValue);
      Serial.print(" -> ");

      if (moistureValue < WET_THRESHOLD) {
        Serial.println("WET WASTE");
        moveFlapSmoothly(WET_ANGLE);
      } else {
        Serial.println("DRY WASTE");
        moveFlapSmoothly(DRY_ANGLE);
      }

      delay(3000); // Hold tilt while waste slides into the bin
      moveFlapSmoothly(CENTER_ANGLE);
      delay(500);

      // Wait up to 4 seconds for waste to clear the detection zone
      unsigned long waitStart = millis();
      while (readDistanceCm() <= TRIGGER_DISTANCE_CM && (millis() - waitStart < 4000)) {
        delay(100);
      }
      Serial.println("Ready for next item.");
    }
  }

  delay(100);
}
