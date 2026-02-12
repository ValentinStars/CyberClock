#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ESP8266WiFi.h>
#include <WiFiUdp.h>
#include <NTPClient.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClient.h>
#include <ArduinoJson.h>

// ==================== НАСТРОЙКИ ЭКРАНА ====================
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define SCREEN_ADDRESS 0x3C
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// ==================== НАСТРОЙКИ WIFI ====================
const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// ==================== НАСТРОЙКИ ВРЕМЕНИ ====================
WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP, "pool.ntp.org", 18000, 60000);

// ==================== OPENWEATHER API ====================
const char* weatherAPI = "YOUR_OPENWEATHER_API_KEY";
const char* weatherCity = "YOUR_CITY";
const char* weatherCountry = "YOUR_COUNTRY_CODE";

// ==================== ПИНЫ КНОПОК ====================
#define BTN_MODE    14
#define BTN_GLITCH  12
#define BTN_SLEEP   13
#define BTN_SYNC    0

// ==================== ПЕРЕМЕННЫЕ СОСТОЯНИЯ ====================
int currentMode = 0;
bool glitchEnabled = false;
bool displaySleep = false;
unsigned long lastDraw = 0;
unsigned long lastWeatherUpdate = 0;
unsigned long lastSerialCheck = 0;

// ==================== ДАННЫЕ ПОГОДЫ ====================
float temperature = 0;
String weatherDescription = "";
int humidity = 0;
int cloudiness = 0;
bool weatherValid = false;

// ==================== ДАННЫЕ ПК ====================
String pcData = "";
float cpuUsage = 0;
float cpuTemp = 0;
float gpuUsage = 0;
float memUsed = 0;
float memTotal = 0;
float memPercent = 0;
int batteryPercent = 0;
bool pcDataValid = false;
float cpuHistory[50];
int historyIndex = 0;

// ==================== МАТРИЦА ====================
struct RainDrop {
  int x, y, speed, len;
  char symbol;
};
RainDrop drops[15];

// ==================== СКАНЕР СЕТИ ====================
int scanCount = 0;
unsigned long lastScan = 0;

// ==================== ДЕБАУНС КНОПОК ====================
unsigned long lastBtnMode = 0;
unsigned long lastBtnGlitch = 0;
unsigned long lastBtnSleep = 0;
unsigned long lastBtnSync = 0;
#define DEBOUNCE_DELAY 200

// ==================== ФУНКЦИИ ДИСПЛЕЯ ====================

void setDisplayState(bool on) {
  Wire.beginTransmission(SCREEN_ADDRESS);
  Wire.write(0x00);
  if (on) {
    Wire.write(0xAF);
  } else {
    Wire.write(0xAE);
  }
  Wire.endTransmission();
}

void drawHUD() {
  display.drawLine(0, 0, 10, 0, WHITE);
  display.drawLine(0, 0, 0, 10, WHITE);
  display.drawLine(117, 0, 127, 0, WHITE);
  display.drawLine(127, 0, 127, 10, WHITE);
  display.drawLine(0, 63, 10, 63, WHITE);
  display.drawLine(0, 63, 0, 53, WHITE);
  display.drawLine(117, 63, 127, 63, WHITE);
  display.drawLine(127, 63, 127, 53, WHITE);
  if ((millis() / 500) % 2 == 0) {
    display.fillCircle(120, 5, 2, WHITE);
  }
}

void drawScanline() {
  int scanY = (millis() / 20) % 64;
  for(int x = 0; x < 128; x += 2) {
    display.drawPixel(x, scanY, WHITE);
  }
}

void doGlitchEffect() {
  if (random(0, 100) > 92) {
    display.invertDisplay(true);
  } else {
    display.invertDisplay(false);
  }
  if (random(0, 100) > 96) {
     int y = random(0, 64);
     display.drawFastHLine(0, y, 128, BLACK);
  }
  if (random(0, 100) > 97) {
     int x = random(0, 128);
     display.drawFastVLine(x, 0, 64, WHITE);
  }
}

// ==================== РЕЖИМЫ ОТОБРАЖЕНИЯ ====================

void drawCyberClock() {
  String timeStr = timeClient.getFormattedTime();
  
  display.fillRect(0, 0, 128, 10, WHITE);
  display.setTextColor(BLACK);
  display.setTextSize(1);
  display.setCursor(2, 2);
  display.print(">> CHRONO_NET <<");
  
  display.setTextColor(WHITE);
  display.setTextSize(3);
  display.setCursor(10, 20);
  display.print(timeStr.substring(0, 5));
  
  display.setTextSize(1);
  display.setCursor(100, 35);
  display.print(timeStr.substring(6, 8));
  
  int barWidth = map(timeClient.getSeconds(), 0, 59, 0, 128);
  display.drawRect(0, 52, 128, 6, WHITE);
  display.fillRect(0, 52, barWidth, 6, WHITE);
  
  display.setCursor(2, 60);
  display.print("GMT+5");
  display.setCursor(90, 60);
  display.print("SYNC");
}

void drawBinaryClock() {
  int h = timeClient.getHours();
  int m = timeClient.getMinutes();
  int s = timeClient.getSeconds();
  
  display.fillRect(0, 0, 128, 10, WHITE);
  display.setTextColor(BLACK);
  display.setTextSize(1);
  display.setCursor(15, 2);
  display.print("BINARY_CLOCK");
  
  display.setTextColor(WHITE);
  
  int startX = 20;
  int startY = 18;
  int boxSize = 8;
  int spacing = 10;
  
  for(int i = 0; i < 6; i++) {
    int val;
    if(i < 2) val = h;
    else if(i < 4) val = m;
    else val = s;
    
    int bit = (i % 2 == 0) ? 4 : 0;
    
    for(int b = 0; b < 4; b++) {
      int x = startX + i * spacing;
      int y = startY + b * spacing;
      
      if(val & (1 << (3 - b + bit))) {
        display.fillRect(x, y, boxSize, boxSize, WHITE);
      } else {
        display.drawRect(x, y, boxSize, boxSize, WHITE);
      }
    }
  }
  
  display.setCursor(22, 13);
  display.print("H");
  display.setCursor(42, 13);
  display.print("M");
  display.setCursor(62, 13);
  display.print("S");
}

void drawHexClock() {
  int h = timeClient.getHours();
  int m = timeClient.getMinutes();
  int s = timeClient.getSeconds();
  
  display.fillRect(0, 0, 128, 10, WHITE);
  display.setTextColor(BLACK);
  display.setTextSize(1);
  display.setCursor(20, 2);
  display.print("HEX_TEMPORAL");
  
  display.setTextColor(WHITE);
  display.setTextSize(4);
  display.setCursor(15, 25);
  
  if(h < 16) display.print("0");
  display.print(h, HEX);
  display.print(":");
  if(m < 16) display.print("0");
  display.print(m, HEX);
  
  display.setTextSize(2);
  display.setCursor(95, 35);
  if(s < 16) display.print("0");
  display.print(s, HEX);
  
  display.setTextSize(1);
  display.drawLine(0, 57, 128, 57, WHITE);
  display.setCursor(2, 59);
  display.print("DEC:");
  display.print(h);
  display.print(":");
  display.print(m);
  display.print(":");
  display.print(s);
}

void drawSystemInfo() {
  display.fillRect(0, 0, 128, 10, WHITE);
  display.setTextColor(BLACK);
  display.setTextSize(1);
  display.setCursor(5, 2);
  display.print("SYSTEM_MONITOR");
  
  display.setTextColor(WHITE);
  display.setCursor(0, 15);
  display.print("IP:");
  display.println(WiFi.localIP());
  display.print("RSSI:");
  display.print(WiFi.RSSI());
  display.println("dBm");
  display.print("UP:");
  display.print(millis()/1000);
  display.println("s");
  display.print("RAM:");
  display.print(ESP.getFreeHeap()/1024);
  display.println("KB");
  
  long rssi = WiFi.RSSI();
  int barHeight = map(constrain(rssi, -100, -50), -100, -50, 0, 25);
  display.drawRect(105, 20, 15, 30, WHITE);
  display.fillRect(105, 50-barHeight, 15, barHeight, WHITE);
}

void drawMatrixRain() {
  for (int i = 0; i < 15; i++) {
    display.setTextSize(1);
    display.setCursor(drops[i].x, drops[i].y);
    display.print(drops[i].symbol);
    
    drops[i].y += drops[i].speed;
    if (drops[i].y > 64) {
      drops[i].x = random(0, 120);
      drops[i].y = random(-30, 0);
      drops[i].speed = random(1, 4);
      drops[i].symbol = random(33, 126);
    }
  }
  
  display.fillRect(20, 25, 88, 14, BLACK);
  display.drawRect(20, 25, 88, 14, WHITE);
  display.setCursor(30, 28);
  display.setTextSize(1);
  display.print("MATRIX_MODE");
}

void drawNetworkScanner() {
  unsigned long currentMillis = millis();
  
  if (currentMillis - lastScan > 15000 || scanCount == 0) {
    display.clearDisplay();
    display.fillRect(0, 0, 128, 10, WHITE);
    display.setTextColor(BLACK);
    display.setCursor(10, 2);
    display.print("SCANNING...");
    display.display();
    
    scanCount = WiFi.scanNetworks(false, true);
    lastScan = currentMillis;
  }

  display.fillRect(0, 0, 128, 10, WHITE);
  display.setTextColor(BLACK);
  display.setTextSize(1);
  display.setCursor(15, 2);
  display.print("NET_SCANNER");
  
  display.setTextColor(WHITE);
  
  if (scanCount < 0) {
    display.setCursor(30, 30);
    display.print("NO SIGNAL");
    return;
  }

  for (int i = 0; i < min(scanCount, 4); i++) {
    display.setCursor(2, 15 + (i*12));
    display.print(">");
    
    String ssidName = WiFi.SSID(i);
    if(ssidName.length() > 9) ssidName = ssidName.substring(0, 9);
    display.print(ssidName);
    
    if(WiFi.encryptionType(i) != ENC_TYPE_NONE) {
      display.setCursor(70, 15 + (i*12));
      display.print("[*]");
    }
    
    display.setCursor(90, 15 + (i*12));
    display.print(WiFi.RSSI(i));
    display.print("db");
  }
}

void drawMinimalistClock() {
  String timeStr = timeClient.getFormattedTime();
  
  display.setTextSize(4);
  display.setCursor(5, 18);
  display.print(timeStr.substring(0, 5));
  
  display.setTextSize(1);
  display.setCursor(105, 35);
  display.print(timeStr.substring(6, 8));
  
  display.setCursor(25, 55);
  display.print("STEALTH_MODE");
  
  for(int i = 0; i < 4; i++) {
    display.fillCircle(10 + i*10, 5, 1, WHITE);
  }
}

void drawPCMonitor() {
  display.fillRect(0, 0, 128, 10, WHITE);
  display.setTextColor(BLACK);
  display.setTextSize(1);
  display.setCursor(10, 2);
  display.print("PC_INTERFACE");
  
  display.setTextColor(WHITE);
  
  if(!pcDataValid) {
    display.setCursor(15, 30);
    display.print("NO DATA LINK");
    return;
  }
  
  display.setCursor(2, 13);
  display.print("CPU:");
  display.print(cpuUsage, 0);
  display.print("%");
  display.setCursor(50, 13);
  display.print(cpuTemp, 0);
  display.print("C");
  
  for(int i = 0; i < 50; i++) {
    int barHeight = map(cpuHistory[i], 0, 100, 0, 12);
    if(barHeight > 0) {
      display.drawFastVLine(78 + i, 22 - barHeight, barHeight, WHITE);
    }
  }
  display.drawRect(78, 11, 50, 12, WHITE);
  
  display.setCursor(2, 26);
  display.print("GPU:");
  display.print(gpuUsage, 0);
  display.print("%");
  
  display.setCursor(2, 36);
  display.print("MEM:");
  display.print(memUsed, 1);
  display.print("/");
  display.print(memTotal, 1);
  display.print("GB");
  
  display.setCursor(2, 46);
  display.print("RAM:");
  display.print(memPercent, 0);
  display.print("%");
  
  int memBar = map(memPercent, 0, 100, 0, 50);
  display.drawRect(2, 56, 52, 6, WHITE);
  display.fillRect(2, 56, memBar, 6, WHITE);
  
  display.setCursor(60, 46);
  display.print("BAT:");
  display.print(batteryPercent);
  display.print("%");
  
  int batBar = map(batteryPercent, 0, 100, 0, 50);
  display.drawRect(60, 56, 52, 6, WHITE);
  display.fillRect(60, 56, batBar, 6, WHITE);
}

void drawWeatherDisplay() {
  display.fillRect(0, 0, 128, 10, WHITE);
  display.setTextColor(BLACK);
  display.setTextSize(1);
  display.setCursor(5, 2);
  display.print("PETROPAVL_KZ");
  
  display.setTextColor(WHITE);
  
  if(!weatherValid) {
    display.setCursor(20, 30);
    display.print("LOADING...");
    return;
  }
  
  display.setTextSize(3);
  display.setCursor(15, 18);
  display.print(temperature, 1);
  display.setTextSize(1);
  display.setCursor(85, 20);
  display.print("o");
  display.setTextSize(2);
  display.setCursor(90, 22);
  display.print("C");
  
  display.setTextSize(1);
  display.setCursor(2, 45);
  display.print("CLOUD:");
  display.print(cloudiness);
  display.print("%");
  
  display.setCursor(2, 55);
  display.print("HUM:");
  display.print(humidity);
  display.print("%");
  
  display.setCursor(65, 45);
  String desc = weatherDescription;
  if(desc.length() > 10) desc = desc.substring(0, 10);
  display.print(desc);
  
  int cloudBar = map(cloudiness, 0, 100, 0, 60);
  display.drawRect(65, 55, 62, 6, WHITE);
  display.fillRect(65, 55, cloudBar, 6, WHITE);
}

// ==================== ОБРАБОТКА ДАННЫХ ====================

void parseSerialData() {
  if(Serial.available() > 0) {
    pcData = Serial.readStringUntil('\n');
    pcData.trim();
    
    if(pcData.startsWith("CPU:")) {
      int idx1 = pcData.indexOf(':');
      int idx2 = pcData.indexOf('%', idx1);
      int idx3 = pcData.indexOf('*', idx2);
      int idx4 = pcData.indexOf('C', idx3);
      
      cpuUsage = pcData.substring(idx1 + 1, idx2).toFloat();
      cpuTemp = pcData.substring(idx3 + 1, idx4).toFloat();
      
      cpuHistory[historyIndex] = cpuUsage;
      historyIndex = (historyIndex + 1) % 50;
      
      idx1 = pcData.indexOf("GPU:");
      idx2 = pcData.indexOf('%', idx1);
      gpuUsage = pcData.substring(idx1 + 4, idx2).toFloat();
      
      idx1 = pcData.indexOf("Mem:");
      idx2 = pcData.indexOf('/', idx1);
      idx3 = pcData.indexOf('G', idx2);
      idx4 = pcData.indexOf('G', idx3 + 1);
      int idx5 = pcData.indexOf('%', idx4);
      
      memUsed = pcData.substring(idx1 + 4, idx2).toFloat();
      memTotal = pcData.substring(idx2 + 1, idx3).toFloat();
      memPercent = pcData.substring(idx4 + 2, idx5).toFloat();
      
      idx1 = pcData.indexOf("Bat:");
      idx2 = pcData.indexOf('%', idx1);
      batteryPercent = pcData.substring(idx1 + 4, idx2).toInt();
      
      pcDataValid = true;
    }
  }
}

void updateWeather() {
  if(!WiFi.isConnected()) return;
  
  WiFiClient client;
  HTTPClient http;
  
  String url = "http://api.openweathermap.org/data/2.5/weather?q=";
  url += weatherCity;
  url += ",";
  url += weatherCountry;
  url += "&appid=";
  url += weatherAPI;
  url += "&units=metric";
  
  http.begin(client, url);
  int httpCode = http.GET();
  
  if(httpCode == 200) {
    String payload = http.getString();
    
    StaticJsonDocument<1024> doc;
    DeserializationError error = deserializeJson(doc, payload);
    
    if(!error) {
      temperature = doc["main"]["temp"];
      humidity = doc["main"]["humidity"];
      cloudiness = doc["clouds"]["all"];
      weatherDescription = doc["weather"][0]["main"].as<String>();
      weatherValid = true;
    }
  }
  
  http.end();
}

// ==================== ОБРАБОТКА КНОПОК ====================

void handleButtons() {
  unsigned long currentMillis = millis();
  
  if (digitalRead(BTN_MODE) == LOW && (currentMillis - lastBtnMode > DEBOUNCE_DELAY)) {
    lastBtnMode = currentMillis;
    currentMode++;
    if (currentMode > 8) currentMode = 0;
  }
  
  if (digitalRead(BTN_GLITCH) == LOW && (currentMillis - lastBtnGlitch > DEBOUNCE_DELAY)) {
    lastBtnGlitch = currentMillis;
    glitchEnabled = !glitchEnabled;
    if(!glitchEnabled) display.invertDisplay(false);
  }

  if (digitalRead(BTN_SLEEP) == LOW && (currentMillis - lastBtnSleep > DEBOUNCE_DELAY)) {
    lastBtnSleep = currentMillis;
    displaySleep = !displaySleep;
    
    if (displaySleep) {
      setDisplayState(false);
      WiFi.disconnect();
      WiFi.mode(WIFI_OFF);
      ESP.deepSleep(0);
    }
  }

  if (digitalRead(BTN_SYNC) == LOW && (currentMillis - lastBtnSync > DEBOUNCE_DELAY)) {
    lastBtnSync = currentMillis;
    
    if(displaySleep) {
      displaySleep = false;
      setDisplayState(true);
    }
    
    display.clearDisplay();
    display.fillRect(0, 0, 128, 10, WHITE);
    display.setTextColor(BLACK);
    display.setCursor(20, 2);
    display.print("SYNCING...");
    display.setTextColor(WHITE);
    display.setCursor(20, 30);
    display.print("TIME + WEATHER");
    display.display();
    
    timeClient.forceUpdate();
    updateWeather();
    delay(1000);
  }
}

// ==================== ЗАГРУЗКА ====================

void bootSequence() {
  String logs[] = {
    "INIT_MEMORY...",
    "CPU_CHECK_OK",
    "LOAD_KERNEL...",
    "WIFI_MODULE...",
    "NTP_SYNC...",
    "ACCESS_GRANTED"
  };
  
  for (int i = 0; i < 6; i++) {
    display.clearDisplay();
    display.setTextSize(1);
    
    for(int j = 0; j <= i; j++) {
      display.setCursor(0, j * 10);
      display.print(">");
      display.print(logs[j]);
    }
    
    display.display();
    delay(300);
  }
  delay(800);
}

void connectWiFi() {
  display.clearDisplay();
  display.fillRect(0, 0, 128, 10, WHITE);
  display.setTextColor(BLACK);
  display.setCursor(10, 2);
  display.print("CONNECTING");
  
  display.setTextColor(WHITE);
  display.setCursor(0, 15);
  display.print("SSID:");
  display.println(ssid);
  display.display();
  
  WiFi.begin(ssid, password);
  
  int dots = 0;
  display.setCursor(0, 35);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    display.print(".");
    display.display();
    dots++;
    if(dots > 20) {
      display.clearDisplay();
      display.setCursor(0, 30);
      display.print("RETRY...");
      display.display();
      dots = 0;
    }
  }
  
  display.clearDisplay();
  display.setCursor(20, 30);
  display.print("CONNECTED!");
  display.display();
  delay(1000);
}

// ==================== SETUP ====================

void setup() {
  Serial.begin(115200);

  pinMode(BTN_MODE, INPUT_PULLUP);
  pinMode(BTN_GLITCH, INPUT_PULLUP);
  pinMode(BTN_SLEEP, INPUT_PULLUP);
  pinMode(BTN_SYNC, INPUT_PULLUP);

  if(!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    for(;;);
  }
  
  display.clearDisplay();
  display.setTextColor(WHITE);
  
  bootSequence();
  connectWiFi();

  timeClient.begin();
  
  for(int i = 0; i < 15; i++) {
    drops[i].x = random(0, 120);
    drops[i].y = random(-30, 0);
    drops[i].speed = random(1, 4);
    drops[i].symbol = random(33, 126);
  }
  
  for(int i = 0; i < 50; i++) {
    cpuHistory[i] = 0;
  }
  
  updateWeather();
}

// ==================== LOOP ====================

void loop() {
  timeClient.update();
  handleButtons();

  if (displaySleep) return;

  unsigned long currentMillis = millis();
  
  if(currentMillis - lastSerialCheck > 1000) {
    parseSerialData();
    lastSerialCheck = currentMillis;
  }
  
  if(currentMillis - lastWeatherUpdate > 600000) {
    updateWeather();
    lastWeatherUpdate = currentMillis;
  }

  if (currentMillis - lastDraw > 33) {
    display.clearDisplay();
      
    switch (currentMode) {
      case 0: drawCyberClock(); break;
      case 1: drawBinaryClock(); break;
      case 2: drawHexClock(); break;
      case 3: drawSystemInfo(); break;
      case 4: drawMatrixRain(); break;
      case 5: drawNetworkScanner(); break;
      case 6: drawMinimalistClock(); break;
      case 7: drawPCMonitor(); break;
      case 8: drawWeatherDisplay(); break;
    }
    
    if (currentMode != 6) {
      drawHUD();
      drawScanline();
    }
    
    if (glitchEnabled) doGlitchEffect();
    
    display.display();
    lastDraw = currentMillis;
  }
}
