#include <WiFi.h>
#include <WiFiMulti.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <WebServer.h>
#include <ArduinoJson.h>
#include "DHT.h"
#include "secrets.h"

// Initialisation de WiFiMulti
WiFiMulti wifiMulti;

// --- CONFIGURATION RECOURS ---
const char* ssid_secours = SECRET_AP_SSID;
const char* pass_secours = SECRET_AP_PASS; 

// --- CONFIGURATION WEBHOOKS HOME ASSISTANT ---
const char* urlWebhookEau = SECRET_WEBHOOK_EAU;
const char* urlWebhookDHT = SECRET_WEBHOOK_DHT;

// --- DÉFINITION DES BROCHES (GPIO) WAVESHARE ESP32-S3-ZERO ---
const int pinY25_25  = 10;
const int pinY25_50  = 9;
const int pinY25_75  = 8;
const int pinY25_100 = 7;

const int pinOpto_25  = 3;
const int pinOpto_50  = 4;
const int pinOpto_75  = 5;
const int pinOpto_100 = 6;

const int pinControleMode = 11;

// Capteur DHT11
#define DHTPIN 1
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// --- VARIABLES DE SUIVI ---
int dernierNiveau = -1; 
float derniereTemp = NAN;
float derniereHum = NAN;
bool modeAP = false;
WebServer server(80);

// --- TIMERS NON-BLOQUANTS ---
unsigned long dernierScanWifi = 0;
const unsigned long intervalleScanWifi = 300000; // 5 minutes

unsigned long dernierEnvoiDHT = 0;
const unsigned long intervalleEnvoiDHT = 30000;  // 30 secondes

int calculerNiveau() {
  if (digitalRead(pinY25_100) == LOW) return 100;
  if (digitalRead(pinY25_75) == LOW)  return 75;
  if (digitalRead(pinY25_50) == LOW)  return 50;
  if (digitalRead(pinY25_25) == LOW)  return 25;
  return 0;
}

void envoyerWebhookEau(int niveau) {
  if (WiFi.status() == WL_CONNECTED) {
    WiFiClientSecure client;
    client.setInsecure(); // Contourne la vérification du certificat racine

    HTTPClient http;
    if (http.begin(client, urlWebhookEau)) {
      http.addHeader("Content-Type", "application/json");
      
      String httpRequestData = "{\"niveau\": " + String(niveau) + "}";
      int httpResponseCode = http.POST(httpRequestData);
      
      Serial.print("[Eau] HTTP Response code: ");
      Serial.println(httpResponseCode);
      if (httpResponseCode < 0) {
        Serial.printf("[Eau] Détail erreur : %s\n", http.errorToString(httpResponseCode).c_str());
      }
      http.end();
    } else {
      Serial.println("[Eau] Échec initialisation http.begin()");
    }
  }
}

void envoyerWebhookDHT(float temp, float hum) {
  if (WiFi.status() == WL_CONNECTED && !isnan(temp) && !isnan(hum)) {
    WiFiClientSecure client;
    client.setInsecure(); // Contourne la vérification du certificat racine

    HTTPClient http;
    if (http.begin(client, urlWebhookDHT)) {
      http.addHeader("Content-Type", "application/json");

      StaticJsonDocument<200> doc;
      doc["temperature"] = temp;
      doc["humidite"] = hum;

      String requestBody;
      serializeJson(doc, requestBody);

      int httpResponseCode = http.POST(requestBody);
      Serial.print("[DHT11] HTTP Response code: ");
      Serial.println(httpResponseCode);
      if (httpResponseCode < 0) {
        Serial.printf("[DHT11] Détail erreur : %s\n", http.errorToString(httpResponseCode).c_str());
      }
      http.end();
    } else {
      Serial.println("[DHT11] Échec initialisation http.begin()");
    }
  }
}

void handleRoot() {
  int niveauActuel = calculerNiveau();
  String html = "<!DOCTYPE html><html><head><meta charset='utf-8'><meta name='viewport' content='width=device-width, initial-scale=1'>";
  html += "<meta http-equiv='refresh' content='10'>";
  html += "<style>body{font-family:Arial,sans-serif; text-align:center; margin-top:30px; background:#f4f4f9; color:#333;}";
  html += ".card{background:white; padding:20px; border-radius:12px; box-shadow:0 4px 6px rgba(0,0,0,0.1); display:inline-block; margin:10px; min-width:220px; vertical-align:top;}";
  html += ".gauge{font-size:44px; font-weight:bold; color:#0077b6; margin:10px 0;}";
  html += ".temp{font-size:36px; font-weight:bold; color:#e63946; margin:10px 0;}</style></head>";
  html += "<body><h1>Tableau de bord Caravane</h1>";
  
  html += "<div class='card'><h2>Réservoir Eau</h2>";
  html += "<div class='gauge'>" + String(niveauActuel) + " %</div>";
  html += "<p>25% : <b>" + String(digitalRead(pinY25_25) == LOW ? "EAU" : "SEC") + "</b><br>";
  html += "50% : <b>" + String(digitalRead(pinY25_50) == LOW ? "EAU" : "SEC") + "</b><br>";
  html += "75% : <b>" + String(digitalRead(pinY25_75) == LOW ? "EAU" : "SEC") + "</b><br>";
  html += "100% : <b>" + String(digitalRead(pinY25_100) == LOW ? "EAU" : "SEC") + "</b></p></div>";

  html += "<div class='card'><h2>Climat Intérieur</h2>";
  if (isnan(derniereTemp) || isnan(derniereHum)) {
    html += "<p style='color:red;'>Lecture DHT11 en attente...</p>";
  } else {
    html += "<div class='temp'>" + String(derniereTemp, 1) + " °C</div>";
    html += "<p style='font-size:20px;'>Humidité : <b>" + String(derniereHum, 1) + " %</b></p>";
  }
  html += "</div></body></html>";
  
  server.send(200, "text/html", html);
}

void activerModeAP() {
  Serial.println("\nActivation du Point d'Accès de secours...");
  WiFi.disconnect(true);
  delay(100);
  WiFi.mode(WIFI_AP);
  WiFi.softAP(ssid_secours, pass_secours);
  Serial.print("IP du point d'accès '");
  Serial.print(ssid_secours);
  Serial.print("' : ");
  Serial.println(WiFi.softAPIP());
  modeAP = true;
}

void setup() {
  Serial.begin(115200);
  dht.begin();

  pinMode(pinY25_25, INPUT_PULLUP);
  pinMode(pinY25_50, INPUT_PULLUP);
  pinMode(pinY25_75, INPUT_PULLUP);
  pinMode(pinY25_100, INPUT_PULLUP);

  pinMode(pinOpto_25, OUTPUT);
  pinMode(pinOpto_50, OUTPUT);
  pinMode(pinOpto_75, OUTPUT);
  pinMode(pinOpto_100, OUTPUT);

  digitalWrite(pinOpto_25, LOW);
  digitalWrite(pinOpto_50, LOW);
  digitalWrite(pinOpto_75, LOW);
  digitalWrite(pinOpto_100, LOW);

  pinMode(pinControleMode, OUTPUT);
  digitalWrite(pinControleMode, HIGH);

  wifiMulti.addAP(SECRET_WIFI_1_SSID, SECRET_WIFI_1_PASS);
  wifiMulti.addAP(SECRET_WIFI_2_SSID, SECRET_WIFI_2_PASS);

  Serial.println("Recherche initiale des réseaux Wi-Fi...");
  WiFi.mode(WIFI_STA);
  
  unsigned long startAttemptTime = millis();
  while (wifiMulti.run() != WL_CONNECTED && millis() - startAttemptTime < 10000) {
    delay(500);
    Serial.print(".");
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("\nWi-Fi connecté sur ");
    Serial.print(WiFi.SSID());
    Serial.print(" ! IP : ");
    Serial.println(WiFi.localIP());
    modeAP = false;
  } else {
    activerModeAP();
  }

  server.on("/", handleRoot);
  server.begin();
  dernierScanWifi = millis();

  derniereHum = dht.readHumidity();
  derniereTemp = dht.readTemperature();
  if (!modeAP) {
    envoyerWebhookDHT(derniereTemp, derniereHum);
  }
  dernierEnvoiDHT = millis();
}

void loop() {
  server.handleClient();

  if (modeAP) {
    if (millis() - dernierScanWifi > intervalleScanWifi) {
      Serial.println("\nVérification périodique des Wi-Fi connus...");
      WiFi.mode(WIFI_AP_STA); 
      delay(100);
      
      if (wifiMulti.run() == WL_CONNECTED) {
        Serial.println("\nRéseau connu récupéré ! Désactivation du mode AP Secours.");
        WiFi.mode(WIFI_STA);
        Serial.print("Nouvelle IP : "); Serial.println(WiFi.localIP());
        modeAP = false;
        dernierNiveau = -1;
        dernierEnvoiDHT = 0;
      } else {
        Serial.println("Réseaux connus toujours indisponibles. On reste en mode Secours.");
        WiFi.mode(WIFI_AP);
      }
      dernierScanWifi = millis();
    }
  } else {
    if (wifiMulti.run() != WL_CONNECTED) {
      Serial.println("\nConnexion perdue ! Basculement immédiat en mode AP Secours.");
      activerModeAP();
      dernierScanWifi = millis();
    }
  }

  bool eau25  = (digitalRead(pinY25_25) == LOW);
  bool eau50  = (digitalRead(pinY25_50) == LOW);
  bool eau75  = (digitalRead(pinY25_75) == LOW);
  bool eau100 = (digitalRead(pinY25_100) == LOW);

  digitalWrite(pinOpto_25,  eau25  ? HIGH : LOW);
  digitalWrite(pinOpto_50,  eau50  ? HIGH : LOW);
  digitalWrite(pinOpto_75,  eau75  ? HIGH : LOW);
  digitalWrite(pinOpto_100, eau100 ? HIGH : LOW);

  int niveauActuel = calculerNiveau();

  if (niveauActuel != dernierNiveau) {
    Serial.print("Changement niveau d'eau : ");
    Serial.print(niveauActuel);
    Serial.println("%");
    
    if (!modeAP) {
      envoyerWebhookEau(niveauActuel);
    }
    dernierNiveau = niveauActuel;
  }

  if (millis() - dernierEnvoiDHT > intervalleEnvoiDHT) {
    float lectureH = dht.readHumidity();
    float lectureT = dht.readTemperature();

    if (!isnan(lectureH) && !isnan(lectureT)) {
      derniereHum = lectureH;
      derniereTemp = lectureT;
      Serial.print("Climat : "); Serial.print(derniereTemp); Serial.print("°C / ");
      Serial.print(derniereHum); Serial.println("%");

      if (!modeAP) {
        envoyerWebhookDHT(derniereTemp, derniereHum);
      }
    } else {
      Serial.println("Erreur de lecture sur le capteur DHT11 !");
    }
    dernierEnvoiDHT = millis();
  }

  delay(200);
}