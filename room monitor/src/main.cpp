#include <Arduino.h>
#include <DHT.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define DHTPIN 4
#define LED_GREEN 25
#define LED_YELLOW 26
#define LED_RED 27
#define BUZZER 23

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

// 1 = cycle through fake values to test every state
// 0 = use the real DHT11 readings
#define TEST_MODE 1

DHT dht(DHTPIN, DHT11);
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

#if TEST_MODE
// Test values: COLD, COOL, NORMAL, WARM, HOT
const float testTemps[] = {15.0, 20.0, 25.0, 29.0, 33.0};
// Test values: DRY, NORMAL, HUMID, VERY HIGH, NORMAL
const float testHums[]  = {20.0, 45.0, 65.0, 85.0, 50.0};
const int   testCount   = 5;
int testIndex = 0;
#endif

// THERMOMETER ICON
void drawThermometer(int x, int y) {
  display.drawRoundRect(x + 3, y, 7, 19, 3, SSD1306_WHITE);
  display.drawCircle(x + 6, y + 20, 5, SSD1306_WHITE);
  display.fillCircle(x + 6, y + 20, 2, SSD1306_WHITE);
  display.drawLine(x + 6, y + 5, x + 6, y + 18, SSD1306_WHITE);
}

// WATER DROP ICON
void drawDrop(int x, int y) {
  display.drawTriangle(x + 7, y, x, y + 13, x + 14, y + 13, SSD1306_WHITE);
  display.drawCircle(x + 7, y + 13, 7, SSD1306_WHITE);
  display.fillCircle(x + 7, y + 13, 3, SSD1306_WHITE);
}

// TEMPERATURE STATUS
const char* getTempStatus(float t) {
  if (t < 18) return "COLD";
  if (t < 22) return "COOL";
  if (t <= 28) return "NORMAL";
  if (t <= 30) return "WARM";
  return "HOT";
}

// HUMIDITY STATUS
const char* getHumidityStatus(float h) {
  if (h < 30) return "DRY";
  if (h <= 60) return "NORMAL";
  if (h <= 70) return "HUMID";
  return "VERY HIGH";
}

// BUZZER: one short beep
void beep(int ms) {
  digitalWrite(BUZZER, HIGH);
  delay(ms);
  digitalWrite(BUZZER, LOW);
}

// LED + BUZZER CONTROL (matches the on-screen temperature status)
// Green  = NORMAL (22-28)
// Yellow = COOL / WARM (18-22, 28-30)
// Red    = COLD / HOT (<18, >30) + double beep
void updateLEDs(float t) {
  bool green  = (t >= 22 && t <= 28);
  bool yellow = (t >= 18 && t < 22) || (t > 28 && t <= 30);
  bool red    = (t < 18 || t > 30);

  digitalWrite(LED_GREEN,  green  ? HIGH : LOW);
  digitalWrite(LED_YELLOW, yellow ? HIGH : LOW);
  digitalWrite(LED_RED,    red    ? HIGH : LOW);

  if (red) {
    beep(150);
    delay(100);
    beep(150);
  }
}

void setup() {
  Serial.begin(115200);
  delay(2000);

  // LED + BUZZER SETUP
  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_YELLOW, OUTPUT);
  pinMode(LED_RED, OUTPUT);
  pinMode(BUZZER, OUTPUT);
  digitalWrite(LED_GREEN, LOW);
  digitalWrite(LED_YELLOW, LOW);
  digitalWrite(LED_RED, LOW);
  digitalWrite(BUZZER, LOW);

  // OLED SETUP
  Wire.begin(21, 22);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED not found! Check wiring.");
    while (true);
  }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  // DHT11 SETUP
  dht.begin();
  delay(2000);
}

void loop() {
  float t = dht.readTemperature();
  float h = dht.readHumidity();

#if TEST_MODE
  // Override with fake values, stepping to the next one every loop
  t = testTemps[testIndex];
  h = testHums[testIndex];
  Serial.print("[TEST MODE] step ");
  Serial.println(testIndex + 1);
  testIndex = (testIndex + 1) % testCount;
#endif

  display.clearDisplay();

  // HEADER
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print("ENVIRONMENT MONITOR");
  display.drawLine(0, 11, 127, 11, SSD1306_WHITE);

  // SENSOR ERROR
  if (isnan(t) || isnan(h)) {

    Serial.println("Sensor read failed!");

    display.setTextSize(1);
    display.setCursor(20, 27);
    display.println("SENSOR ERROR");
    display.setCursor(12, 42);
    display.println("Check DHT11 wiring");

    digitalWrite(LED_GREEN, LOW);
    digitalWrite(LED_YELLOW, LOW);
    digitalWrite(LED_RED, HIGH);
    digitalWrite(BUZZER, LOW);

  } else {

    // SERIAL MONITOR
    Serial.print("Temperature: ");
    Serial.print(t);
    Serial.print(" C | Humidity: ");
    Serial.print(h);
    Serial.println(" %");

    // ---------- TEMPERATURE SECTION ----------
    drawThermometer(3, 19);

    display.setTextSize(1);
    display.setCursor(21, 17);
    display.print("TEMP");

    // Whole number (big)
    int tWhole = (int)t;
    int tDec   = (int)(fabs(t - tWhole) * 10);

    display.setTextSize(2);
    display.setCursor(20, 29);
    display.print(tWhole);

    // Decimal + unit (small), right after the big digits
    display.setTextSize(1);
    display.setCursor(display.getCursorX(), 36);
    display.print(".");
    display.print(tDec);
    display.print("C");

    // MIDDLE DIVIDER
    display.drawLine(66, 17, 66, 50, SSD1306_WHITE);

    // ---------- HUMIDITY SECTION ----------
    drawDrop(73, 22);

    display.setTextSize(1);
    display.setCursor(91, 17);
    display.print("HUM");

    display.setTextSize(2);
    display.setCursor(88, 29);
    display.print(h, 0);

    display.setTextSize(1);
    display.print("%");

    // ---------- STATUS SECTION ----------
    display.drawLine(0, 52, 127, 52, SSD1306_WHITE);

    display.setTextSize(1);
    display.setCursor(0, 55);
    display.print(getTempStatus(t));

    display.setCursor(68, 55);
    display.print(getHumidityStatus(h));

    // Show the new screen first, then LEDs + buzzer
    // (so the beep doesn't delay the display update)
    display.display();
    updateLEDs(t);
  }

  display.display();

#if TEST_MODE
  delay(3000);  // slower so you can check each state
#else
  delay(2000);
#endif
}