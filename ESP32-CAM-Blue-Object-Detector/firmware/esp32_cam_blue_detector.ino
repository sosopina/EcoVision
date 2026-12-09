#include <Arduino.h>
#include "esp_camera.h"
#include <WiFi.h>
#include "esp_http_server.h"

// ======================================================
// 1. SELECT YOUR CAMERA MODEL
// ======================================================
#define CAMERA_MODEL_AI_THINKER 
#include "camera_pins.h" 

// ======================================================
// 2. CAMERA CONFIGURATION (LOWERED QUALITY)
// ======================================================
camera_config_t camera_config = {
  .pin_pwdn     = PWDN_GPIO_NUM,
  .pin_reset    = RESET_GPIO_NUM,
  .pin_xclk     = XCLK_GPIO_NUM,
  .pin_sscb_sda = SIOD_GPIO_NUM,
  .pin_sscb_scl = SIOC_GPIO_NUM,

  .pin_d7 = Y9_GPIO_NUM,
  .pin_d6 = Y8_GPIO_NUM,
  .pin_d5 = Y7_GPIO_NUM,
  .pin_d4 = Y6_GPIO_NUM,
  .pin_d3 = Y5_GPIO_NUM,
  .pin_d2 = Y4_GPIO_NUM,
  .pin_d1 = Y3_GPIO_NUM,
  .pin_d0 = Y2_GPIO_NUM,

  .pin_vsync = VSYNC_GPIO_NUM,
  .pin_href  = HREF_GPIO_NUM,
  .pin_pclk  = PCLK_GPIO_NUM,

  .xclk_freq_hz = 20000000,
  .ledc_timer   = LEDC_TIMER_0,
  .ledc_channel = LEDC_CHANNEL_0,

  .pixel_format = PIXFORMAT_JPEG, 
  .frame_size   = FRAMESIZE_QVGA,    // EVEN SMALLER (176x144)FRAMESIZE_QCIF,
  .jpeg_quality = 12,                 // Slightly lower quality KAN 15
  .fb_count     = 1,                 
  .fb_location  = CAMERA_FB_IN_DRAM, 
  .grab_mode    = CAMERA_GRAB_WHEN_EMPTY,
};

// ======================================================
// 3. WIFI SETTINGS (CHANGE THESE TO YOUR WIFI)
// ======================================================
const char* ssid = "Orange-1A86";
const char* password = "55555555";

httpd_handle_t server = NULL;
#define LED_PIN 4  

// ======================================================
// 4. HTTP HANDLERS
// ======================================================
static esp_err_t led_handler(httpd_req_t *req) {
  char buf[32];
  size_t buf_len = httpd_req_get_url_query_len(req) + 1;
  if (buf_len > 1) {
    if (httpd_req_get_url_query_str(req, buf, buf_len) == ESP_OK) {
      if (strstr(buf, "state=on")) {
        digitalWrite(LED_PIN, HIGH);
        httpd_resp_send(req, "LED ON", HTTPD_RESP_USE_STRLEN);
        return ESP_OK;
      } else if (strstr(buf, "state=off")) {
        digitalWrite(LED_PIN, LOW);
        httpd_resp_send(req, "LED OFF", HTTPD_RESP_USE_STRLEN);
        return ESP_OK;
      }
    }
  }
  httpd_resp_send(req, "Invalid LED command", HTTPD_RESP_USE_STRLEN);
  return ESP_OK;
}

static esp_err_t capture_handler(httpd_req_t *req) {
  camera_fb_t *fb = esp_camera_fb_get();
  if (!fb) {
    httpd_resp_send_500(req);
    return ESP_FAIL;
  }
  httpd_resp_set_type(req, "image/jpeg");
  httpd_resp_send(req, (const char *)fb->buf, fb->len);
  esp_camera_fb_return(fb);
  return ESP_OK;
}

void startCameraServer() {
  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  config.max_uri_handlers = 8;

  httpd_uri_t led_uri = { .uri = "/led", .method = HTTP_GET, .handler = led_handler, .user_ctx = NULL };
  httpd_uri_t capture_uri = { .uri = "/picture", .method = HTTP_GET, .handler = capture_handler, .user_ctx = NULL };

  if (httpd_start(&server, &config) == ESP_OK) {
    httpd_register_uri_handler(server, &led_uri);
    httpd_register_uri_handler(server, &capture_uri);
    Serial.println("HTTP server started");
  }
}

// ======================================================
// 5. SETUP AND LOOP
// ======================================================
void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  
  if (esp_camera_init(&camera_config) != ESP_OK) {
    Serial.println("Camera init failed!");
    while (1);
  }

  IPAddress local_IP(192, 168, 0, 10);
  IPAddress gateway(192, 168, 0, 1);
  IPAddress subnet(255, 255, 255, 0);
  WiFi.config(local_IP, gateway, subnet);

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  startCameraServer();
  Serial.print("Stream URL: http://");
  Serial.println(WiFi.localIP());
}

void loop() { 
  delay(10000); 
}
