
#include <ESP8266WiFi.h>
#include <DHT.h>
#include <KiwisIoT.h>

// WiFi Configuration
const char* ssid = "wifiname";
const char* password = "wifipassword";

// KiwisIoT Dashboard ID
const char* topic = "dash_ID";

// KiwisIoT Object
KiwisIoT kiwis(ssid, password, topic);

// DHT11
#define DHTPIN D4
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// HC-SR04
#define TRIG_PIN D1
#define ECHO_PIN D2

// Other Sensors and Outputs
#define LDR_PIN D5
#define BUZZER_PIN D6
#define RED_LED D7
#define GREEN_LED D0

// Tank Configuration
const float TANK_HEIGHT = 30.0;
const float LOW_LEVEL = 20.0;

// Sensor Variables
float temperature = NAN;
float humidity = NAN;
float distance = -1;
float waterLevel = -1;
int lightStatus = HIGH;

// Timing
unsigned long previousMillis = 0;
const unsigned long interval = 3000;

// Read Ultrasonic Sensor
float readDistance() {

  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  unsigned long duration =
    pulseIn(ECHO_PIN, HIGH, 30000);

  if (duration == 0) {
    return -1;
  }

  return duration * 0.0343 / 2.0;
}

// Calculate Water Level
float calculateWaterLevel(float cm) {

  if (cm < 0 || cm > TANK_HEIGHT) {
    return -1;
  }

  float level =
    ((TANK_HEIGHT - cm) / TANK_HEIGHT) * 100.0;

  return constrain(level, 0.0, 100.0);
}

// Read Sensors
void readSensors() {

  temperature = dht.readTemperature();
  humidity = dht.readHumidity();

  distance = readDistance();
  waterLevel = calculateWaterLevel(distance);

  lightStatus = digitalRead(LDR_PIN);
}

// Control Outputs
void controlOutputs() {

  if (waterLevel >= 0 && waterLevel <= LOW_LEVEL) {

    digitalWrite(RED_LED, HIGH);
    digitalWrite(GREEN_LED, LOW);
    digitalWrite(BUZZER_PIN, HIGH);

  }
  else if (waterLevel > LOW_LEVEL) {

    digitalWrite(RED_LED, LOW);
    digitalWrite(GREEN_LED, HIGH);
    digitalWrite(BUZZER_PIN, LOW);

  }
  else {

    digitalWrite(RED_LED, LOW);
    digitalWrite(GREEN_LED, LOW);
    digitalWrite(BUZZER_PIN, LOW);
  }
}

// Display Sensor Data
void displayData() {

  Serial.println();
  Serial.println("========== HYDROPONICS ==========");

  Serial.print("Temperature: ");
  if (!isnan(temperature)) {
    Serial.print(temperature);
    Serial.println(" C");
  } else {
    Serial.println("Sensor Error");
  }

  Serial.print("Humidity: ");
  if (!isnan(humidity)) {
    Serial.print(humidity);
    Serial.println(" %");
  } else {
    Serial.println("Sensor Error");
  }

  Serial.print("Distance: ");
  Serial.print(distance);
  Serial.println(" cm");

  Serial.print("Water Level: ");
  if (waterLevel >= 0) {
    Serial.print(waterLevel);
    Serial.println(" %");
  } else {
    Serial.println("Invalid Reading");
  }

  Serial.print("Light: ");
  Serial.println(lightStatus == LOW ? "Bright" : "Dark");

  Serial.print("Tank Status: ");

  if (waterLevel < 0) {
    Serial.println("Sensor Error");
  }
  else if (waterLevel <= LOW_LEVEL) {
    Serial.println("LOW WATER");
  }
  else {
    Serial.println("NORMAL");
  }

  Serial.println("=================================");
}

// Send Data to KiwisIoT
void sendKiwisData() {

  Serial.println("Sending data to KiwisIoT...");

  // Channel 0 - Temperature
  if (!isnan(temperature)) {
    kiwis.send("0", temperature);
    Serial.println("Temperature sent");
  }

  // Channel 1 - Humidity
  if (!isnan(humidity)) {
    kiwis.send("1", humidity);
    Serial.println("Humidity sent");
  }

  // Channel 2 - Water Level
  if (waterLevel >= 0) {
    kiwis.send("2", waterLevel);
    Serial.println("Water level sent");
  }

  // Channel 3 - Light Status
  kiwis.send("3", lightStatus == LOW ? 1 : 0);
  Serial.println("Light status sent");

  Serial.println("Send commands completed.");
}

void setup() {

  Serial.begin(115200);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  pinMode(LDR_PIN, INPUT);

  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(GREEN_LED, OUTPUT);

  digitalWrite(TRIG_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);
  digitalWrite(RED_LED, LOW);
  digitalWrite(GREEN_LED, LOW);

  dht.begin();

  Serial.println();
  Serial.println("Smart Hydroponics Monitoring");
  Serial.println("Starting KiwisIoT...");

  // Initialize KiwisIoT
  kiwis.begin();

  Serial.println("KiwisIoT begin() called.");
}

void loop() {

  // IMPORTANT:
  // Keep this running continuously for MQTT communication.
  kiwis.run();

  unsigned long currentMillis = millis();

  if (currentMillis - previousMillis >= interval) {

    previousMillis = currentMillis;

    readSensors();

    controlOutputs();

    displayData();

    sendKiwisData();
  }
}
