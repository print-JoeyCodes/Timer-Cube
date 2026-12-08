#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_LEDBackpack.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

Adafruit_8x8matrix matrix = Adafruit_8x8matrix();
Adafruit_MPU6050 mpu;

const uint8_t digits3x5[10][5] = {
  {0b111, 0b101, 0b101, 0b101, 0b111},
  {0b010, 0b110, 0b010, 0b010, 0b111},
  {0b111, 0b001, 0b111, 0b100, 0b111},
  {0b111, 0b001, 0b111, 0b001, 0b111},
  {0b101, 0b101, 0b111, 0b001, 0b001},
  {0b111, 0b100, 0b111, 0b001, 0b111},
  {0b111, 0b100, 0b111, 0b101, 0b111},
  {0b111, 0b001, 0b001, 0b010, 0b010},
  {0b111, 0b101, 0b111, 0b101, 0b111},
  {0b111, 0b101, 0b111, 0b001, 0b111}
};

const int faceDurations[5] = {0, 5, 10, 15, 25};

int currentFace = 0;
int lastDetectedFace = 0;
unsigned long faceStableTime = 0;
unsigned long timerStartMillis = 0;
unsigned long timerDurationMillis = 0;
unsigned long lastDisplayUpdate = 0;
bool timerRunning = false;

void drawTwoDigits(int number, bool showIndicatorDot) {
  int tens = (number / 10) % 10;
  int ones = number % 10;

  matrix.clear();

  for (int row = 0; row < 5; row++) {
    for (int col = 0; col < 3; col++) {
      if (digits3x5[tens][row] & (1 << (2 - col))) {
        matrix.drawPixel(col, row + 1, LED_ON);
      }
    }
  }

  for (int row = 0; row < 5; row++) {
    for (int col = 0; col < 3; col++) {
      if (digits3x5[ones][row] & (1 << (2 - col))) {
        matrix.drawPixel(col + 4, row + 1, LED_ON);
      }
    }
  }

  if (showIndicatorDot) {
    matrix.drawPixel(7, 7, LED_ON);
  }

  matrix.writeDisplay();
}

void drawDoneSymbol() {
  matrix.clear();
  matrix.drawLine(1, 4, 3, 6, LED_ON);
  matrix.drawLine(3, 6, 6, 2, LED_ON);
  matrix.writeDisplay();
}

int detectFace(float ax, float ay, float az) {
  const float threshold = 7.0;
  if (ax > threshold) return 1;
  if (ax < -threshold) return 2;
  if (ay > threshold) return 3;
  if (ay < -threshold) return 4;
  return 0;
}

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);

  matrix.begin(0x70);
  matrix.setBrightness(4);
  matrix.setRotation(0);

  if (!mpu.begin(0x68)) {
    Serial.println("MPU6050 not found");
    while (1) {
      delay(10);
    }
  }

  mpu.setAccelerometerRange(MPU6050_RANGE_2_G);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);

  Serial.println("Timer Cube Initialized");
  drawTwoDigits(0, false);
}

void loop() {
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  int detected = detectFace(a.acceleration.x, a.acceleration.y, a.acceleration.z);

  if (detected != lastDetectedFace) {
    lastDetectedFace = detected;
    faceStableTime = millis();
  }

  if ((millis() - faceStableTime > 500) && (detected != currentFace)) {
    currentFace = detected;

    if (currentFace >= 1 && currentFace <= 4) {
      int mins = faceDurations[currentFace];
      timerDurationMillis = (unsigned long)mins * 60000UL;
      timerStartMillis = millis();
      timerRunning = true;
      lastDisplayUpdate = 0;
      Serial.printf("Face %d UP -> Started %d min timer\n", currentFace, mins);
    } else {
      timerRunning = false;
      drawTwoDigits(0, false);
      Serial.println("Cube resting flat -> Timer stopped");
    }
  }

  if (timerRunning && (millis() - lastDisplayUpdate >= 1000)) {
    lastDisplayUpdate = millis();
    unsigned long elapsed = millis() - timerStartMillis;

    if (elapsed >= timerDurationMillis) {
      timerRunning = false;
      drawDoneSymbol();
      Serial.println("Timer Finished!");
    } else {
      unsigned long remainingSec = (timerDurationMillis - elapsed) / 1000;
      int remMins = remainingSec / 60;
      int remSecs = remainingSec % 60;

      if (remMins > 0) {
        drawTwoDigits(remMins, false);
      } else {
        drawTwoDigits(remSecs, true);
      }

      Serial.printf("Face %d | Remaining: %02d:%02d\n", currentFace, remMins, remSecs);
    }
  }

  delay(50);
}
