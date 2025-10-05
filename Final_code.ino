#define BLYNK_TEMPLATE_ID "TMPL3WdQuQHvS"
#define BLYNK_TEMPLATE_NAME "Smart Doorbell"
#define BLYNK_AUTH_TOKEN "cUy9fIqtmcOUHj4amITwf6Jp7j_b-nCg"

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <ESP32Servo.h>
#include "esp_camera.h"
#include <WebServer.h>

// WiFi Credentials
const char* ssid = "Device1";
const char* password = "Pass@1234";

char auth[] = BLYNK_AUTH_TOKEN;

#define BUTTON1_PIN 13   // Outside button
#define BUTTON2_PIN 14   // Inside button
#define BUZZER_PIN 15    // Buzzer
unsigned long lastButton1Press = 0;
bool buzzerState = false;

#define SERVO_PIN 12
Servo doorServo;

WebServer server(80);

// Camera configuration (AI Thinker ESP32-CAM)
// Camera configuration for AI Thinker
//#define CAMERA_MODEL_AI_THINKER 
#define PWDN_GPIO_NUM  32
#define RESET_GPIO_NUM -1
#define XCLK_GPIO_NUM  0
#define SIOD_GPIO_NUM  26
#define SIOC_GPIO_NUM  27

#define Y9_GPIO_NUM    35
#define Y8_GPIO_NUM    34
#define Y7_GPIO_NUM    39
#define Y6_GPIO_NUM    36
#define Y5_GPIO_NUM    21
#define Y4_GPIO_NUM    19
#define Y3_GPIO_NUM    18
#define Y2_GPIO_NUM    5
#define VSYNC_GPIO_NUM 25
#define HREF_GPIO_NUM  23
#define PCLK_GPIO_NUM  22

// 4 for flash led or 33 for normal led
#define LED_GPIO_NUM   4

void startCameraServer() {
  server.on("/captured.jpg", HTTP_GET, []() {
    camera_fb_t * fb = esp_camera_fb_get();
    if (!fb) {
      server.send(500, "text/plain", "Camera capture failed");
      return;
    }
    server.sendHeader("Content-Type", "image/jpeg");
    server.send_P(200, "image/jpeg", (char *)fb->buf, fb->len);
    esp_camera_fb_return(fb);
  });
  server.begin();
}

// Blynk Door Control
BLYNK_WRITE(V2) {
  int doorState = param.asInt();
  if (doorState == 1) {
    for (int pos = 0; pos <= 180; pos += 5) {
      doorServo.write(pos);
      delay(20);
    }
    Blynk.virtualWrite(V6, "Door Open");
  } else {
    for (int pos = 180; pos >= 0; pos -= 5) {
      doorServo.write(pos);
      delay(20);
    }
    Blynk.virtualWrite(V6, "Door Closed");
  }
}

// Capture Image
BLYNK_WRITE(V4) {
  int captureCommand = param.asInt();
  if (captureCommand == 1) {
    String imageUrl = "http://" + WiFi.localIP().toString() + "/captured.jpg";
    Blynk.virtualWrite(V5, imageUrl); // Send image URL as string
    Blynk.virtualWrite(V4, 0);
  }
}




// Doorbell button
BLYNK_WRITE(V7) {
  int ringCommand = param.asInt();
  if (ringCommand == 1) {

    for (int i = 0; i < 5; i++) {
      digitalWrite(BUZZER_PIN, HIGH);
      delay(500);
      digitalWrite(BUZZER_PIN, LOW);
      delay(500);
    }
    Blynk.logEvent("doorbell_pressed", "Someone is at the door!");
    String imageUrl = "http://" + WiFi.localIP().toString() + "/captured.jpg";
    Blynk.virtualWrite(V5, imageUrl);
    Blynk.virtualWrite(V7, 0);
  }
}



  // Camera config
  void setup() {

  pinMode(BUTTON1_PIN, INPUT_PULLUP);
  pinMode(BUTTON2_PIN, INPUT_PULLUP);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  Serial.begin(115200);


  
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sscb_sda = SIOD_GPIO_NUM;
  config.pin_sscb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;

  if(psramFound()){
    config.frame_size = FRAMESIZE_UXGA;
    config.jpeg_quality = 10;
    config.fb_count = 2;
  } else {
    config.frame_size = FRAMESIZE_SVGA;
    config.jpeg_quality = 12;
    config.fb_count = 1;
  }

  // --- Fix camera init block ---
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed with error 0x%x", err);
    delay(2000);
    ESP.restart();
  }



  // WiFi Connect
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi Connected");

  // Start Web Server
  startCameraServer();
  Serial.println("Camera Stream Ready!");
  Serial.println("Go to: http://192.168.95.98/captured.jpg");

  // Start Blynk
  Blynk.begin(auth, ssid, password);

  // Attach servo
  doorServo.attach(SERVO_PIN);
  doorServo.write(0); // Locked
}



  void loop() {
  Blynk.run();
  server.handleClient();

  // Button 1: Doorbell outside
  if (digitalRead(BUTTON1_PIN) == LOW) {
    if (millis() - lastButton1Press > 2000) { // debounce
      lastButton1Press = millis();
      
      // Buzz for 3 seconds with 1 second blink pattern
      for (int i = 0; i < 5; i++) {
        digitalWrite(BUZZER_PIN, HIGH);
        delay(500);
        digitalWrite(BUZZER_PIN, LOW);
        delay(500);
      }

      // Send notification & image
      Blynk.logEvent("doorbell_pressed", "Someone is at the door! [Hardware]");
      String imageUrl = "http://" + WiFi.localIP().toString() + "/captured.jpg";
      Blynk.virtualWrite(V5, imageUrl);
    }
  }

  // Button 2: Open door from inside
  static unsigned long lastButton2Press = 0;
if (digitalRead(BUTTON2_PIN) == LOW) {
  if (millis() - lastButton2Press > 2000) {
    lastButton2Press = millis();
    for (int pos = 0; pos <= 180; pos += 5) {
      doorServo.write(pos);
      delay(20);
    }
    Blynk.virtualWrite(V6, "Door Opened (Manual)");
    Blynk.virtualWrite(V2, 1); // Reflect door is now open in Blynk
  }
}
}

  

  
