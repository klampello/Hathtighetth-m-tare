#include <LedControl.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// -------------------- MAX7219 Setup --------------------
LedControl lc = LedControl(12, 11, 10, 1); // DIN, CLK, CS, devices

// -------------------- OLED Setup --------------------
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// -------------------- Sensor Pins --------------------
const int sensor1 = 2;
const int sensor2 = 4;
const float distance = 0.1;        // meters
const int piezoPin = A2;           // Piezo connected to A2
const float thresholdSpeed = 20;   // Speed limit in km/h

unsigned long t1 = 0;
unsigned long t2 = 0;
bool triggered1 = false;
bool triggered2 = false;

// -------------------- Setup --------------------
void setup() {
  Serial.begin(9600);

  // MAX7219 setup
  lc.shutdown(0, false);
  lc.setIntensity(0, 8);
  lc.clearDisplay(0);

  // OLED setup
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("OLED init failed"));
    for (;;);
  }

  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("Ready");
  display.display();

  // Sensor setup
  pinMode(sensor1, INPUT);
  pinMode(sensor2, INPUT);
  pinMode(piezoPin, OUTPUT);
}

// -------------------- Main Loop --------------------
void loop() {
  int s1 = digitalRead(sensor1);
  int s2 = digitalRead(sensor2);

  // Detect first sensor
  if (s1 == LOW && !triggered1) {
    t1 = micros();
    triggered1 = true;
    triggered2 = false;
  }

  // Detect second sensor
  if (s2 == LOW && triggered1 && !triggered2) {
    t2 = micros();
    triggered2 = true;

    // Calculate speed
    float timeSec = (t2 - t1) / 1000000.0;
    float speed_mps = distance / timeSec;
    float speed = speed_mps * 3.6; // km/h

    Serial.print("Speed: ");
    Serial.print(speed);
    Serial.println(" km/h");

    // -------------------- Display and Piezo --------------------
    if (speed > thresholdSpeed) {
      // Blink displays + piezo 7 times
      blinkNumber((int)speed, 7, true);
    } else {
      // Show once + short beep
      displayNumber((int)speed);
      displayOLED((int)speed);
      tone(piezoPin, 1000, 200);
      delay(250);
    }

    // -------------------- Reset --------------------
    triggered1 = false;
    triggered2 = false;
    t1 = 0;
    t2 = 0;
  }
}

// -------------------- MAX7219 Functions --------------------
void displayNumber(int num) {
  for (int i = 0; i < 8; i++) {
    int digit = num % 10;
    lc.setDigit(0, i, digit, false);
    num /= 10;
  }
}

void blinkNumber(int num, int cycles, bool playPiezo) {
  for (int i = 0; i < cycles; i++) {
    lc.clearDisplay(0);
    display.clearDisplay();
    display.display();

    if (playPiezo) {
      tone(piezoPin, 1000, 100);
    }

    delay(150);

    displayNumber(num);
    displayOLED(num);

    delay(150);
  }
}

// -------------------- OLED Functions --------------------
void displayOLED(int num) {
  display.clearDisplay();
  display.setCursor(0, 20);
  display.print("Speed: ");
  display.print(num);
  display.println(" km/h");
  display.display();
}
