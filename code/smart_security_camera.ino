 #include <WiFi.h>
#include <WiFiClientSecure.h>
#include "esp_camera.h"
#include <UniversalTelegramBot.h>
#include <ArduinoJson.h>

const char* WIFI_SSID     = "aya";
const char* WIFI_PASSWORD = "aya1995aa123Bb";

#define BOT_TOKEN "9293382409:AAG_NKvAj6L4lRMOZzgAKxxh0fLAMnqOlFI"
#define CHAT_ID   "7712048209"

#define PIR_PIN        13
#define FLASH_LED_PIN  4
#define USE_FLASH_ON_CAPTURE false

const unsigned long COOLDOWN_MS = 30000;
const int PIR_WARMUP_SEC = 60;

#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27
#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22

WiFiClientSecure clientTCP;
UniversalTelegramBot bot(BOT_TOKEN, clientTCP);
unsigned long lastTriggerTime = 0;
bool firstTrigger = true;

void blinkFlash(int times, int onMs, int offMs) {
  for (int i = 0; i < times; i++) {
    digitalWrite(FLASH_LED_PIN, HIGH);
    delay(onMs);
    digitalWrite(FLASH_LED_PIN, LOW);
    delay(offMs);
  }
}

bool initCamera() {
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer   = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk  = XCLK_GPIO_NUM;
  config.pin_pclk  = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href  = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn  = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;
  config.grab_mode    = CAMERA_GRAB_LATEST;

  if (psramFound()) {
    config.frame_size   = FRAMESIZE_SVGA;
    config.jpeg_quality = 10;
    config.fb_count     = 2;
    config.fb_location  = CAMERA_FB_IN_PSRAM;
  } else {
    config.frame_size   = FRAMESIZE_VGA;
    config.jpeg_quality = 12;
    config.fb_count     = 1;
    config.fb_location  = CAMERA_FB_IN_DRAM;
  }

  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed: 0x%x\n", err);
    return false;
  }
  return true;
}

void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to Wi-Fi");
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
    if (millis() - start > 30000) {
      Serial.println("\nRetrying...");
      WiFi.disconnect();
      WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
      start = millis();
    }
  }
  Serial.println("\nConnected!");
  Serial.println(WiFi.localIP());
  blinkFlash(3, 150, 150);
}

bool sendPhotoTelegram() {
  camera_fb_t* fb = NULL;

  if (USE_FLASH_ON_CAPTURE) { digitalWrite(FLASH_LED_PIN, HIGH); delay(200); }

  for (int i = 0; i < 2; i++) {
    fb = esp_camera_fb_get();
    if (fb) esp_camera_fb_return(fb);
    delay(50);
  }
  fb = esp_camera_fb_get();

  if (USE_FLASH_ON_CAPTURE) digitalWrite(FLASH_LED_PIN, LOW);

  if (!fb) {
    Serial.println("Capture failed");
    return false;
  }

  if (!clientTCP.connect("api.telegram.org", 443)) {
    Serial.println("Telegram connection failed");
    esp_camera_fb_return(fb);
    return false;
  }

  String boundary = "ESP32CAMBoundary";
  String head =
    "--" + boundary + "\r\n"
    "Content-Disposition: form-data; name=\"chat_id\"\r\n\r\n" +
    String(CHAT_ID) + "\r\n"
    "--" + boundary + "\r\n"
    "Content-Disposition: form-data; name=\"caption\"\r\n\r\n"
    "Motion detected!\r\n"
    "--" + boundary + "\r\n"
    "Content-Disposition: form-data; name=\"photo\"; filename=\"esp32-cam.jpg\"\r\n"
    "Content-Type: image/jpeg\r\n\r\n";
  String tail = "\r\n--" + boundary + "--\r\n";

  uint32_t totalLen = head.length() + fb->len + tail.length();

  clientTCP.println("POST /bot" + String(BOT_TOKEN) + "/sendPhoto HTTP/1.1");
  clientTCP.println("Host: api.telegram.org");
  clientTCP.println("Content-Length: " + String(totalLen));
  clientTCP.println("Content-Type: multipart/form-data; boundary=" + boundary);
  clientTCP.println("Connection: close");
  clientTCP.println();
  clientTCP.print(head);

  uint8_t* buf = fb->buf;
  size_t len = fb->len;
  for (size_t i = 0; i < len; i += 1024) {
    size_t chunk = (i + 1024 < len) ? 1024 : (len - i);
    clientTCP.write(buf + i, chunk);
  }
  clientTCP.print(tail);

  esp_camera_fb_return(fb);

  String response = "";
  unsigned long t0 = millis();
  while (millis() - t0 < 10000) {
    while (clientTCP.available()) {
      response += (char)clientTCP.read();
      t0 = millis();
    }
    if (!clientTCP.connected() && !clientTCP.available()) break;
    delay(10);
  }
  clientTCP.stop();

  bool ok = response.indexOf("\"ok\":true") != -1;
  Serial.println(ok ? "Photo sent" : "Send failed");
  if (!ok) Serial.println(response);
  return ok;
}

void setup() {
  Serial.begin(115200);
  Serial.println();

  pinMode(PIR_PIN, INPUT);
  pinMode(FLASH_LED_PIN, OUTPUT);
  digitalWrite(FLASH_LED_PIN, LOW);

  delay(2000);

  if (!initCamera()) {
    Serial.println("Camera error, restarting...");
    delay(5000);
    ESP.restart();
  }
  blinkFlash(2, 100, 100);

  connectWiFi();
  clientTCP.setInsecure();

  bot.sendMessage(CHAT_ID, "Security camera is online", "");

  Serial.printf("PIR warm-up: %d seconds...\n", PIR_WARMUP_SEC);
  delay(PIR_WARMUP_SEC * 1000UL);
  Serial.println("System ready");
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Wi-Fi lost, reconnecting...");
    connectWiFi();
  }

  if (digitalRead(PIR_PIN) == HIGH) {
    unsigned long now = millis();
    if (firstTrigger || (now - lastTriggerTime >= COOLDOWN_MS)) {
      Serial.println("Motion detected!");
      if (sendPhotoTelegram()) {
        lastTriggerTime = millis();
        firstTrigger = false;
        blinkFlash(1, 800, 100);
      } else {
        blinkFlash(5, 80, 80);
        delay(3000);
      }
    }
  }
  delay(100);
}
