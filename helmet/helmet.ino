#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <Wire.h>
#include <LiquidCrystal_PCF8574.h>
#include <MPU9250_WE.h>

// Config of the access point
const char* AP_SSID = "Smart_Helmet_Setup";
const char* AP_PASSWORD = "12345678";

// Config of the I2C bus
#define SDA D2
#define SCL D1

// Config of the LiquidCrystal
LiquidCrystal_PCF8574 display(0x27); // Obtained using I2C_Scanner

// Config of the MPU9250
MPU9250_WE mpu(0x68);
xyzFloat Acc;
xyzFloat Gyro;
xyzFloat Mag;

// Button config
bool previous_button = false;
bool current_button = false;
#define BUTTON D5

// Braking led (red)
#define LED_BRAKING D6

// Satelitte lock led (blue)
#define LED_GPS D7

// Server HTTP
ESP8266WebServer server(80);

// Ids Wi-Fi
String wifiSSID;
String wifiPassword;

// Page HTML
const char HTML_PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>Config WiFi</title>
  <style>
    body {
      font-family: Arial;
      background: #f2f2f2;
      padding: 25px;
    }
    .container {
      max-width: 400px;
      margin: auto;
      background: white;
      padding: 25px;
      border-radius: 12px;
    }
    input, button {
      width: 100%;
      padding: 12px;
      margin: 10px 0;
      box-sizing: border-box;
    }
    button {
      background: #007bff;
      color: white;
      border: none;
      border-radius: 6px;
    }
  </style>
</head>
<body>
  <div class="container">
    <h2>Config WiFi</h2>
    <form action="/save" method="POST">
      <label>Name of the network (SSID)</label>
      <input name="ssid" required>

      <label>Password</label>
      <input name="password" type="password">

      <button type="submit">Save</button>
    </form>
  </div>
</body>
</html>
)rawliteral";

// Home page
void handleRoot() {
  server.send(200, "text/html", FPSTR(HTML_PAGE));
}

// Saving id
void handleSave() {
  if (!server.hasArg("ssid") || !server.hasArg("password")) {
    server.send(400, "text/plain", "Missing parameters");
    return;
  }

  wifiSSID = server.arg("ssid");
  wifiPassword = server.arg("password");

  WiFi.persistent(true);
  WiFi.begin(wifiSSID.c_str(), wifiPassword.c_str());

  server.send(200, "text/html",
    "<h2>Connexion in progress...</h2>"
    "<p>NodeMCU is trying to join your WiFi.</p>");

  delay(1000);

  ESP.restart();
}

// Mode Access Point
void startConfigPortal() {
  Serial.println("Starting the WiFi portal...");

  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASSWORD);

  Serial.print("Adresse IP : ");
  Serial.println(WiFi.softAPIP());

  server.on("/", HTTP_GET, handleRoot);
  server.on("/save", HTTP_POST, handleSave);

  server.begin();
}

// Starting up
void setup() {
  Serial.begin(115200);

  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);

  Serial.println("\nStarting...");

  // Tentative de connexion avec les identifiants sauvegardes
  WiFi.begin();

  unsigned long start = millis();

  while (WiFi.status() != WL_CONNECTED &&
         millis() - start < 15000) {
    delay(500);
    Serial.print(".");
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi connecte !");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("\nAucun WiFi disponible.");
    startConfigPortal();
  }

  Wire.begin(SDA, SCL);

  display.begin(16, 2);
  display.setBacklight(255);
  
  display.clear();
  display.setCursor(0, 0);
  display.print("Setup complete!");
  
  display.setCursor(0, 1);
  display.print(WiFi.SSID());

  // MPU9250 setup
  if(!mpu.init()){
    Serial.println("MPU does not respond.");
  } else {
    Serial.println("MPU is connected.");
  }
  if (!mpu.initMagnetometer()) {
    Serial.println("Magnetometer does not respond.");
  } else {
    Serial.println("Magnetometer is connected.");
  }
  mpu.autoOffsets();
  mpu.setAccRange(MPU6050_ACC_RANGE_2G);

  // Button setup
  pinMode(BUTTON, INPUT);

  // Braking led setup
  pinMode(LED_BRAKING, OUTPUT);
  digitalWrite(LED_BRAKING, LOW);

  // Satelitte lock led setup
  pinMode(LED_GPS, OUTPUT);
  digitalWrite(LED_GPS, LOW);

  // The folowing code is to make sure that everything works, delete when you don't need it
  digitalWrite(LED_BRAKING, HIGH);
  digitalWrite(LED_GPS, HIGH);
}

// This function is made to print xyzFloat values easily
void printXYZ(String s, xyzFloat val) {
  Serial.print(s);
  Serial.print(" : ");
  Serial.print(val.x, 3);
  Serial.print(", ");
  Serial.print(val.y, 3);
  Serial.print(", ");
  Serial.println(val.z, 3);
}

void loop() {
  server.handleClient();

  // The folowing code is to make sure that everything works, delete when you don't need it
  // Checking the button
  current_button = digitalRead(BUTTON);
  if (current_button && !previous_button) {
    Serial.println("Button have been pressed!");
  }
  previous_button = current_button;

  // Checking the accelerometer
  Acc = mpu.getGValues();
  printXYZ("Accelerometer (g)", Acc);

  // Gyroscope
  Gyro = mpu.getGyrValues();
  printXYZ("Gyroscope (deg/s)", Gyro);

  // Reading magnetometer
  Mag = mpu.getMagValues();
  printXYZ("Magnetometer (uT)", Mag);

  // Delay
  delay(200);
}
