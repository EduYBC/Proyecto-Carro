#include "esp_camera.h"
#include <WiFi.h>
//#include <ArduinoOTA.h>



#define RXD2 15  //Rx for serial2
#define TXD2 13  // Tx for serial2
//#define RXD2 14 //Rx for serial2
//#define TXD2 2 // Tx for serial2

/* define CAMERA_MODEL_AI_THINKER */
#define PWDN_GPIO_NUM 32
#define RESET_0GPIO_NUM -1
#define XCLK_GPIO_NUM 0
#define SIOD_GPIO_NUM 26
#define SIOC_GPIO_NUM 27
#define Y9_GPIO_NUM 35
#define Y8_GPIO_NUM 34
#define Y7_GPIO_NUM 39
#define Y6_GPIO_NUM 36
#define Y5_GPIO_NUM 21
#define Y4_GPIO_NUM 19
#define Y3_GPIO_NUM 18
#define Y2_GPIO_NUM 5
#define VSYNC_GPIO_NUM 25
#define HREF_GPIO_NUM 23
#define PCLK_GPIO_NUM 22

/* Defining motor and servo pins */
//extern int IN1 = 14;
//extern int IN2 = 15;
//extern int IN3 = 13;
//extern int IN4 = 12;

extern int ledVal = 10;  // setting bright of flash LED 0-255
extern int LED1 = 33;
extern int flsh_lamp = 4;  // set digital pin GPIO4 as LED pin (use biult-in LED)
//extern int servoPin = 2;  // set digital pin GPIO2 as servo pin (use SG90)

unsigned long previousMillis = 0;

void startCameraServer();

//void initServo() {
//  ledcSetup(8, 50, 16); /*50 hz PWM, 16-bit resolution and range from 3250 to 6500 */
//  ledcAttachPin(servoPin, 8);
//}
//
//void initLed() {
//  ledcSetup(7, 5000, 8); /* 5000 hz PWM, 8-bit resolution and range from 0 to 255 */
//  ledcAttachPin(flsh_lamp, 7);
//}

void setup() {
  Serial.begin(115200);  // set up seriamonitor at 115200 bps
  Serial2.begin(115200, SERIAL_8N1, RXD2, TXD2);
  Serial.setDebugOutput(true);
  Serial.println();
  Serial.println("*ESP32 Camera Remote Control - L298N Motor Driver*");
  Serial.println("-------------------------------------------------------");

  // Set all the motor control pin to Output
  //  pinMode(IN1, INPUT);
  //  pinMode(IN2, INPUT);
  //  pinMode(IN3, INPUT);
  //  pinMode(IN4, INPUT);

  pinMode(flsh_lamp, OUTPUT);  // set the LED pin as an Output
  pinMode(LED1, OUTPUT);
  //  pinMode(servoPin, OUTPUT); // set the servo pin as an Output

  // Initial state - turn off motors, LED & buzzer
  //digitalWrite(IN1, LOW);
  //digitalWrite(IN2, LOW);
  //digitalWrite(IN3, LOW);
  //digitalWrite(IN4, HIGH);
  digitalWrite(flsh_lamp, LOW);
  digitalWrite(LED1, HIGH);
  //  digitalWrite(servoPin, LOW);

  /* Initializing Servo and LED */
  //  initServo();
  //  initLed();
  ledcSetup(7, 5000, 8);
  ledcAttachPin(flsh_lamp, 7);  //pin4 is LED
  ledcWrite(7, 0);              // flash led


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
  //config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 10000000;
  config.pixel_format = PIXFORMAT_JPEG;
  //init with high specs to pre-allocate larger buffers
  if (psramFound()) {
    config.frame_size = FRAMESIZE_QVGA;
    config.jpeg_quality = 15;
    config.fb_count = 1;
    //Serial2.printf("jpeg_quality:10");
  } else {
    config.frame_size = FRAMESIZE_SVGA;
    config.jpeg_quality = 12;
    config.fb_count = 1;
    //Serial2.printf("jpeg_quality:12");
  }

  // camera init
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed with error 0x%x", err);
    //ledcWrite(7, ledVal);  // flash led
    return;
  }

  //drop down frame size for higher initial frame rate
  sensor_t* s = esp_camera_sensor_get();
  s->set_framesize(s, FRAMESIZE_CIF);
  
  // Set vertical flip (Vertically flip the camera image)
  s->set_vflip(s, 1);  // 1 = Enable vertical flip OV3660, 0 = Disable vertical flip OV2640

  // Set NodeMCU Wifi hostname based on chip mac address
  char chip_id[15];
  snprintf(chip_id, 15, "%04X", (uint16_t)(ESP.getEfuseMac() >> 32));
  String hostname = "esp32cam-" + String(chip_id);


  // if failed to connect with Wifi network set NodeMCU as AP mode
  IPAddress myIP;

  WiFi.mode(WIFI_AP);
  WiFi.softAP(hostname.c_str());
  myIP = WiFi.softAPIP();
  Serial.println("*WiFi-AP-Mode*");
  Serial.print("AP IP address: ");
  Serial.println(myIP);
  delay(2000);

  // Start camera server to get realtime view
  startCameraServer();
  Serial.print("Camera Ready! Use 'http://");
  Serial.print(myIP);
  Serial.println("' to connect ");
  digitalWrite(LED1, LOW);

  //ArduinoOTA.begin();   // enable to receive update/upload firmware via Wifi OTA
}

void loop() {
}
