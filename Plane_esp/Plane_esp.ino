#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <Wire.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>

Adafruit_MPU6050 mpu;

// MAC Address بتاع كارت الهكر
uint8_t hackerMacAddress[] = {0x94, 0xE6, 0x86, 0x2C, 0x02, 0xF0}; 

unsigned long lastTime = 0;
float drone_X = 5.0; 
float drone_Y = 5.0;
float heading_rad = 0.0;

typedef struct PlaneData {
  float true_x;
  float true_y;
} PlaneData;

typedef struct AttackPacket {
  uint32_t timestamp;
  float hacked_x;
  float hacked_y;
  int mode;
} AttackPacket;

PlaneData myLocation;
AttackPacket incomingAttack;

bool hackerPacketReceived = false;

// الاستقبال من الهكر والرد المباشر عليه بالإحداثيات الحقيقية
void OnDataRecv(const esp_now_recv_info_t *info, const uint8_t *incomingData, int len) {
  if (len == sizeof(AttackPacket)) {
    memcpy(&incomingAttack, incomingData, sizeof(AttackPacket));
    hackerPacketReceived = true;

    // رد فوري بكارت الطيارة للهكر
    myLocation.true_x = drone_X;
    myLocation.true_y = drone_Y;
    esp_now_send(hackerMacAddress, (uint8_t *)&myLocation, sizeof(myLocation));
  }
}

void setup() {
  Serial.begin(115200);
  WiFi.mode(WIFI_STA);

  // تثبيت القناة على Channel 1
  esp_wifi_set_promiscuous(true);
  esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE);
  esp_wifi_set_promiscuous(false);

  if (esp_now_init() == ESP_OK) {
    esp_now_register_recv_cb(OnDataRecv);
  }

  // تسجيل كارت الهكر كـ Peer
  esp_now_peer_info_t peerInfo = {};
  memcpy(peerInfo.peer_addr, hackerMacAddress, 6);
  peerInfo.channel = 1;
  peerInfo.encrypt = false;
  esp_now_add_peer(&peerInfo);

  if (!mpu.begin()) {
    while (1) { delay(10); }
  }
  lastTime = millis();
}

void loop() {
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  unsigned long currentTime = millis();
  float dt = (currentTime - lastTime) / 1000.0; 
  if (dt <= 0.001) dt = 0.001;
  lastTime = currentTime;

  // حساب الموقع الحقيقي من MPU6050
  float gyroZ = g.gyro.z; 
  if (abs(gyroZ) > 0.15) heading_rad += gyroZ * dt;
  if (heading_rad < 0) heading_rad += 2 * PI;
  if (heading_rad >= 2 * PI) heading_rad -= 2 * PI;

  float accMagnitude = sqrt(a.acceleration.x * a.acceleration.x + a.acceleration.y * a.acceleration.y);
  float netAcc = abs(accMagnitude - 9.81); 
  float speed = (netAcc > 2.2) ? (netAcc * 0.4) : 0.0;

  drone_X += speed * cos(heading_rad) * dt;
  drone_Y += speed * sin(heading_rad) * dt;

  // قراءة الـ GPS الحقين من الهكر (أو العودة للموقع الحقيقي لو مفيش إشارة)
  float current_gps_x = hackerPacketReceived ? incomingAttack.hacked_x : drone_X;
  float current_gps_y = hackerPacketReceived ? incomingAttack.hacked_y : drone_Y;

  // حساب الفرق بين الـ GPS والموقع الحقيقي للحساس
  float diff_x = abs(current_gps_x - drone_X);
  float diff_y = abs(current_gps_y - drone_Y);

  int trustScore = 100;
  String status = "SAFE";

  if (diff_x > 15.0 || diff_y > 15.0) {
    trustScore = 0;
    status = "SPOOFING_DETECTED";
  }

  // إرسال البيانات إلى Python عبر الـ Serial
  Serial.print("TELEMETRY:");
  Serial.print(heading_rad * (180.0 / PI), 1); Serial.print(",");
  Serial.print(drone_X, 1); Serial.print(",");
  Serial.print(drone_Y, 1); Serial.print(",");
  Serial.print(current_gps_x, 1); Serial.print(",");
  Serial.print(current_gps_y, 1); Serial.print(",");
  Serial.print(trustScore); Serial.print(",");
  Serial.println(status);

  delay(100);
}