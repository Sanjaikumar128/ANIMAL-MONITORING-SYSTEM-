/**
 * IoT-Based Animal Husbandry Monitoring System
 * 
 * Hardware: ESP32
 * Sensors: 
 *  - GY906 (MLX90614) Temperature Sensor (I2C: SDA=21, SCL=22)
 *  - HW-827 Heart Rate Sensor (Analog: A0=35)
 *  - MQ-2 Gas Sensor (Analog: A0=34)
 *  - IR Obstacle/Movement Sensor (Digital: OUT=27)
 *  - HC-SR04 Ultrasonic Distance Sensor (Digital: TRIG=18, ECHO=19)
 */

#include <WiFi.h>
#include <Wire.h>
#include <Adafruit_MLX90614.h>
#include <Firebase_ESP_Client.h>
#include <addons/RTDBHelper.h>

// ================= NETWORK CREDENTIALS =================
#define WIFI_SSID "Animal"
#define WIFI_PASSWORD "12345678"

// =============== FIREBASE CONFIGURATION ===============
#define API_KEY "AIzaSyByMuj4EQtiURyOgzJ4OvWLOhMEuh4nar0"
#define DATABASE_URL "https://livi-care-web-default-rtdb.firebaseio.com/"

#define USER_EMAIL "animallivic@gmail.com"
#define USER_PASSWORD "Animal@123"

// =============== SENSOR PINS ===============
#define HEART_PIN 35
#define GAS_PIN   34
#define IR_PIN    27
#define TRIG_PIN  18
#define ECHO_PIN  19

// =============== THRESHOLDS ===============
const float TEMP_LOW  = 36.0;
const float TEMP_HIGH = 39.0;
const int HEART_MIN = 1800;
const int GAS_MODERATE = 1000;
const int GAS_HIGH = 2500;
const float DIST_NEAR = 30.0;

// =============== OBJECTS ===============
Adafruit_MLX90614 mlx = Adafruit_MLX90614();

FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

unsigned long sendDataPrevMillis = 0;
const long UPLOAD_INTERVAL = 5000; // Upload every 5 seconds

// ==========================================
// Function to measure distance using HC-SR04
// ==========================================
float readDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);

  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH);
  float distance = duration * 0.034 / 2.0;

  return distance;
}

// ==========================================
// Setup Function
// ==========================================
void setup() {
  Serial.begin(115200);
  Serial.println("\n--- Initializing Livi-Care Monitoring System ---");

  // Initialize Pins
  pinMode(IR_PIN, INPUT);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  // Initialize I2C and Temperature Sensor
  Wire.begin(21, 22);
  if (!mlx.begin()) {
    Serial.println("ERROR: MLX90614 Temperature Sensor not detected! Check wiring.");
    while (1); // Halt execution if sensor fails
  }
  Serial.println("MLX90614 initialized successfully.");

  // Connect to WiFi
  Serial.print("Connecting to WiFi (");
  Serial.print(WIFI_SSID);
  Serial.print(")");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(500);
  }
  Serial.println("\nWiFi Connected!");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  // Configure Firebase
  Serial.println("Configuring Firebase...");
  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;
  auth.user.email = USER_EMAIL;
  auth.user.password = USER_PASSWORD;

  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);
  Serial.println("Firebase initialized.");
  Serial.println("------------------------------------------------\n");
}

// ==========================================
// Main Loop
// ==========================================
void loop() {
  // Read Sensors
  float bodyTemp = mlx.readObjectTempC();
  int heartValue = analogRead(HEART_PIN);
  int gasValue = analogRead(GAS_PIN);
  int movement = digitalRead(IR_PIN); // HIGH = Active, LOW = Not moving (depending on IR module logic)
  float distance = readDistance();

  // Print Status to Serial Monitor
  Serial.println("========================================");
  Serial.println("         ANIMAL HEALTH STATUS");
  Serial.println("========================================");

  // Temperature
  Serial.printf("Body Temperature : %.2f °C\n", bodyTemp);
  if (bodyTemp < TEMP_LOW) Serial.println("  -> Status: Low Body Temperature");
  else if (bodyTemp <= TEMP_HIGH) Serial.println("  -> Status: Normal");
  else Serial.println("  -> Status: High Temperature - Fever");

  // Heart Sensor
  Serial.printf("Heart Sensor     : %d\n", heartValue);
  if (heartValue > HEART_MIN) Serial.println("  -> Status: Heartbeat Detected");
  else Serial.println("  -> Status: Weak/No Heartbeat");

  // Gas Sensor
  Serial.printf("Gas Sensor       : %d\n", gasValue);
  if (gasValue < GAS_MODERATE) Serial.println("  -> Status: Air Quality Normal");
  else if (gasValue < GAS_HIGH) Serial.println("  -> Status: Moderate Gas Detected");
  else Serial.println("  -> Status: Harmful Gas Detected");

  // Movement
  Serial.printf("Movement Status  : %s\n", (movement == HIGH) ? "Active" : "Stationary");

  // Proximity
  Serial.printf("Distance         : %.2f cm\n", distance);
  if (distance < DIST_NEAR) Serial.println("  -> Status: Object Nearby");
  else Serial.println("  -> Status: Clear");

  // Firebase Upload
  if (Firebase.ready() && (millis() - sendDataPrevMillis > UPLOAD_INTERVAL || sendDataPrevMillis == 0)) {
    sendDataPrevMillis = millis();
    Serial.println("\n[UPLOADING DATA TO FIREBASE...]");

    // Optional: You can bundle these into a JSON object for efficiency, 
    // but individual writes are fine for this interval.
    Firebase.RTDB.setFloat(&fbdo, "/Animal/Temperature", bodyTemp);
    Firebase.RTDB.setInt(&fbdo, "/Animal/HeartSensor", heartValue);
    Firebase.RTDB.setInt(&fbdo, "/Animal/GasSensor", gasValue);
    Firebase.RTDB.setInt(&fbdo, "/Animal/Movement", movement);
    Firebase.RTDB.setFloat(&fbdo, "/Animal/Distance", distance);

    Serial.println("[UPLOAD COMPLETE]");
  }

  Serial.println("========================================\n");
  delay(1000); // 1-second delay for serial monitor readability
}
