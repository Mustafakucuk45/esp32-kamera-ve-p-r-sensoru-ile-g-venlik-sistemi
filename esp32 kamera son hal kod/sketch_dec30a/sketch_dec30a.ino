/*************************************************
 * ESP32-CAM + PIR Motion + Telegram Image Alert
 * Düzeltilmiş Versiyon
 *************************************************/

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include "esp_camera.h"
#include "soc/soc.h"
#include "soc/rtc_cntl_reg.h"

// ================= AYARLAR =================
// İlk mesajındaki bilgileri buraya ekledim:
const char* ssid     = "Serkan";
const char* password = "srkn1234";

// Telegram Bilgileri (LÜTFEN KONTROL ET)
// Token genelde "123456:ABC-..." formatında olur. Eksikse düzeltmelisin.
String token   = "8569245749:AAExvmcIyDAavAoXyXzO6tgkqOZZzgPZB4A";  
String chat_id = "7506526820";

// ================= PIN TANIMLAMALARI =================
#define PIR_PIN        13
#define FLASH_LED_PIN   4

// AI Thinker ESP32-CAM Pin Haritası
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

// Fonksiyon prototipi
String sendPhotoTelegram();

void setup() {
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0); // Brownout korumasını kapat

  Serial.begin(115200);
  delay(1000);

  pinMode(PIR_PIN, INPUT);
  pinMode(FLASH_LED_PIN, OUTPUT);
  digitalWrite(FLASH_LED_PIN, LOW);

  // Wi-Fi Bağlantısı
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.print("WiFi baglaniyor");
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi baglandi!");
  Serial.println(WiFi.localIP());

  // Kamera Ayarları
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
    config.frame_size = FRAMESIZE_VGA;
    config.jpeg_quality = 10;
    config.fb_count = 2;
  } else {
    config.frame_size = FRAMESIZE_SVGA;
    config.jpeg_quality = 12;
    config.fb_count = 1;
  }

  // Kamerayı başlat
  if (esp_camera_init(&config) != ESP_OK) {
    Serial.println("Kamera baslatilamadi!");
    ESP.restart();
  }
  Serial.println("Sistem Hazir! Hareket bekleniyor...");
  
  // Başlangıçta çalıştığını anlamak için bir kere flaş yakıp söndür
  digitalWrite(FLASH_LED_PIN, HIGH);
  delay(100);
  digitalWrite(FLASH_LED_PIN, LOW);
}

void loop() {
  int motion = digitalRead(PIR_PIN);

  if (motion == HIGH) {
    Serial.println("Hareket Algilandi! Fotograf cekiliyor...");
    
    // Karanlık ortamda fotoğraf çekmek için flaşı aç (İstersen yorum satırını kaldır)
    // digitalWrite(FLASH_LED_PIN, HIGH);
    // delay(200); 

    String sonuc = sendPhotoTelegram();
    Serial.println("Gonderim Durumu: " + sonuc);

    // digitalWrite(FLASH_LED_PIN, LOW);

    delay(10000); // Spam olmaması için 10 saniye bekle
  }
  delay(100);
}

// ================= TELEGRAM FONKSIYONU (DÜZELTİLDİ) =================
String sendPhotoTelegram() {
  const char* myDomain = "api.telegram.org";
  String getAll = "";
  String getBody = "";

  camera_fb_t * fb = NULL;
  fb = esp_camera_fb_get();
  if(!fb) {
    Serial.println("Kamera yakalama hatasi");
    delay(1000);
    ESP.restart();
    return "Camera capture failed";
  }

  WiFiClientSecure client_tcp;
  client_tcp.setInsecure(); // Sertifika kontrolünü atla

  if (client_tcp.connect(myDomain, 443)) {
    Serial.println("Telegram sunucusuna baglanildi");
    
    String head = "--ESP32CAM\r\nContent-Disposition: form-data; name=\"chat_id\"; \r\n\r\n" + chat_id + "\r\n--ESP32CAM\r\nContent-Disposition: form-data; name=\"photo\"; filename=\"esp32-cam.jpg\"\r\nContent-Type: image/jpeg\r\n\r\n";
    String tail = "\r\n--ESP32CAM--\r\n";
    
    uint32_t imageLen = fb->len;
    uint32_t extraLen = head.length() + tail.length();
    uint32_t totalLen = imageLen + extraLen;
  
    client_tcp.println("POST /bot" + token + "/sendPhoto HTTP/1.1");
    client_tcp.println("Host: " + String(myDomain));
    client_tcp.println("Content-Length: " + String(totalLen));
    client_tcp.println("Content-Type: multipart/form-data; boundary=ESP32CAM");
    client_tcp.println();
    client_tcp.print(head);
  
    uint8_t *fbBuf = fb->buf;
    
    // --- HATA BURADAYDI, DÜZELTİLDİ ---
    size_t fbLen = fb->len; 
    // ----------------------------------
    
    for (size_t n=0; n<fbLen; n=n+1024) {
      if (n+1024 < fbLen) {
        client_tcp.write(fbBuf, 1024);
        fbBuf += 1024;
      } else if (fbLen%1024>0) {
        size_t remainder = fbLen%1024;
        client_tcp.write(fbBuf, remainder);
      }
    }  
    
    client_tcp.print(tail);
    esp_camera_fb_return(fb);
    
    String response = client_tcp.readString();
    Serial.println(response);
    
    client_tcp.stop();
    return "OK";
  }
  else {
    Serial.println("Telegram baglantisi basarisiz");
    esp_camera_fb_return(fb);
    return "Connection failed";
  }
}