/**************  BLYNK SETTINGS  **************/
#include "secrets.h"   // BLYNK_TEMPLATE_ID, BLYNK_TEMPLATE_NAME, BLYNK_AUTH_TOKEN, WIFI_SSID, WIFI_PASS, GOOGLE_SCRIPT_URL

#include <WiFi.h>
#include <HTTPClient.h>
#include <BlynkSimpleEsp32.h>

/**************  WIFI DETAILS  **************/
char ssid[] = WIFI_SSID;
char pass[] = WIFI_PASS;

/**************  GOOGLE SCRIPT URL  **************/
String GOOGLE_URL = GOOGLE_SCRIPT_URL;

/**************  PIN CONFIG  **************/
int soilPin    = 35;   // Soil moisture
int voltagePin = 34;   // Voltage sensor
int currentPin = 32;   // Current sensor (ACS712)
int relayPin   = 25;   // Relay

/**************  PUMP STATUS  **************/
int pumpStatus = 0;

/**************  TIME TRACKERS **************/
unsigned long pumpStartTime = 0;
unsigned long totalPumpSeconds = 0;

unsigned long lastSendTime = 0;     // 30 sec to Google Sheet
unsigned long lastSerialTime = 0;   // 30 sec serial print

unsigned long bootTime;

/**************  SENSOR CALIBRATION  **************/
int dryValue  = 3050;
int wetValue  = 2150;

/************** RELAY CONTROL (ACTIVE LOW) **************/
void setPump(int state) {

  // If turning ON
  if (state == 1 && pumpStatus == 0) {
    pumpStartTime = millis();
  }

  // If turning OFF
  if (state == 0 && pumpStatus == 1) {
    totalPumpSeconds += (millis() - pumpStartTime) / 1000;
    pumpStartTime = 0;
  }

  pumpStatus = state;
  digitalWrite(relayPin, state ? LOW : HIGH);   // active low relay
}

/**************  BLYNK BUTTON – V0  **************/
BLYNK_WRITE(V0)
{
  int cmd = param.asInt();
  setPump(cmd);
}

/************** SEND TO GOOGLE SHEETS **************/
void sendToGoogle(int soilRaw, float voltage, float current, int soilPercent, int pumpState)
{
  if (WiFi.status() == WL_CONNECTED)
  {
    HTTPClient http;
    http.begin(GOOGLE_URL);
    http.addHeader("Content-Type", "application/json");

    String jsonString =
      "{\"soilRaw\":" + String(soilRaw) +
      ",\"voltage\":" + String(voltage) +
      ",\"current\":" + String(current) +
      ",\"soil\":" + String(soilPercent) +
      ",\"pump\":" + String(pumpState) +
      ",\"runtime\":" + String(totalPumpSeconds) +
      "}";

    http.POST(jsonString);
    http.end();
  }
}

/************** SETUP **************/
void setup()
{
  Serial.begin(115200);

  pinMode(relayPin, OUTPUT);
  setPump(0); // Start with pump OFF

  bootTime = millis();

  WiFi.begin(ssid, pass);
  Serial.print("Connecting to WiFi");

  while (WiFi.status() != WL_CONNECTED)
  {
    Serial.print(".");
    delay(500);
  }

  Serial.println("\nWiFi Connected!");
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);
}

/************** MAIN LOOP **************/
void loop()
{
  Blynk.run();

  /************** SENSOR READINGS **************/
  int soilRaw = analogRead(soilPin);
  int soilPercent = constrain(map(soilRaw, dryValue, wetValue, 0, 100), 0, 100);

  float voltage = analogRead(voltagePin) * (3.3 / 4095.0);

  // ************** Correct ACS712 Calculation **************
  float currentVoltage = analogRead(currentPin) * (3.3 / 4095.0);
  float current = (currentVoltage - 1.65) / 0.185;  // for ACS712-5A
  if (current < 0) current = 0;  // ignore negative noise

  /************** BLYNK WIDGET UPDATES **************/
  Blynk.virtualWrite(V1, soilPercent);
  Blynk.virtualWrite(V2, soilRaw);
  Blynk.virtualWrite(V3, voltage);
  Blynk.virtualWrite(V4, current);
  Blynk.virtualWrite(V5, totalPumpSeconds);
  Blynk.virtualWrite(V6, pumpStatus);  // Optional status widget

  /************** AUTO PUMP CONTROL **************/
  if (millis() - bootTime > 5000)
  {
    if (soilPercent <= 40) setPump(1);
    else setPump(0);
  }

  /************** SERIAL PRINT EVERY 30 SECONDS **************/
  if (millis() - lastSerialTime >= 30000)
  {
    Serial.println("----- 30 Sec Update -----");
    Serial.print("SoilRaw: "); Serial.println(soilRaw);
    Serial.print("Soil%: "); Serial.println(soilPercent);
    Serial.print("Volt: "); Serial.print(voltage); Serial.println(" V");
    Serial.print("Current: "); Serial.print(current); Serial.println(" A");
    Serial.print("Pump: "); Serial.println(pumpStatus);
    Serial.print("Runtime: "); Serial.print(totalPumpSeconds); Serial.println(" sec");
    lastSerialTime = millis();
  }

  /************** SEND TO GOOGLE EVERY 30 SECONDS **************/
  if (millis() - lastSendTime >= 30000)
  {
    sendToGoogle(soilRaw, voltage, current, soilPercent, pumpStatus);
    lastSendTime = millis();
  }
}