#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

// UUIDs لخدمة البلوتوث والخصائص
#define SERVICE_UUID        "4fafc201-1fb5-459e-8fcc-c5c9c331914b"
#define GESTURE_CHAR_UUID   "beb5483e-36e1-4688-b7f5-ea07361b26a8"
#define HAPTIC_CHAR_UUID    "beb5483e-36e1-4688-b7f5-ea07361b26a9"

// تعريف المنافذ (Pins)
const int flexPins[3] = {32, 33, 34}; // ADC1 pins للثبات مع WiFi/BLE
const int hapticPin = 25;             // منفذ محرك الاهتزاز (عبر ترانزستور/موسفيت)

// إعداد مرشح المتوسط المتحرك (Moving Average Filter)
const int numSamples = 10;
int flexHistory[3][numSamples];
int sampleIndex = 0;
long flexTotals[3] = {0, 0, 0};

Adafruit_MPU6050 mpu;
BLECharacteristic *pGestureChar = nullptr;
bool deviceConnected = false;
int lastSentGesture = -1;

// Callback عند الاتصال أو فصل الاتصال عبر BLE
class ServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer *pServer) override {
    deviceConnected = true;
    Serial.println("BLE Client Connected");
  }
  void onDisconnect(BLEServer *pServer) override {
    deviceConnected = false;
    lastSentGesture = -1;
    Serial.println("BLE Client Disconnected");
    pServer->getAdvertising()->start();
  }
};

// Callback لاستقبال أمر الاهتزاز من التطبيق
class HapticCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *pChar) override {
    String val = pChar->getValue();
    if (val == "VIBRATE") {
      digitalWrite(hapticPin, HIGH);
      delay(140);
      digitalWrite(hapticPin, LOW);
    }
  }
};

int readFilteredFlex(int sensorIdx) {
  flexTotals[sensorIdx] -= flexHistory[sensorIdx][sampleIndex];
  flexHistory[sensorIdx][sampleIndex] = analogRead(flexPins[sensorIdx]);
  flexTotals[sensorIdx] += flexHistory[sensorIdx][sampleIndex];
  return (int)(flexTotals[sensorIdx] / numSamples);
}

// تصنيف الإشارة بناءً على قراءات الأصابع المفلترة وحركة المحاور
int classifyGesture(int f0, int f1, int f2, float ax, float ay, float az) {
  // اضبط العتبات (Thresholds) حسب معايرة قفازك الفعلي بعد التثبيت
  bool bent0 = f0 > 2400; // الإبهام
  bool bent1 = f1 > 2400; // السبابة
  bool bent2 = f2 > 2400; // الوسطى

  if (!bent0 && !bent1 && !bent2 && az > 7.5) return 1; // أهلاً / Hello
  if (bent0 && bent1 && bent2)               return 2; // شكراً / Thanks
  if (bent1 && bent2 && !bent0)              return 3; // محتاج مساعدة / Help
  if (abs(ax) > 8.5)                         return 4; // طوارئ / Emergency
  return 0;                                            // وضع محايد / Neutral
}

void setup() {
  Serial.begin(115200);
  pinMode(hapticPin, OUTPUT);
  digitalWrite(hapticPin, LOW);

  analogReadResolution(12); // نطاق 0 - 4095
  for (int s = 0; s < 3; s++) {
    for (int i = 0; i < numSamples; i++) {
      flexHistory[s][i] = analogRead(flexPins[s]);
      flexTotals[s] += flexHistory[s][i];
    }
  }

  Wire.begin(21, 22); // SDA = 21, SCL = 22
  if (!mpu.begin()) {
    Serial.println("Warning: MPU6050 not detected, continuing with flex sensors.");
  } else {
    mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
    mpu.setGyroRange(MPU6050_RANGE_500_DEG);
    mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
  }

  BLEDevice::init("Jusoor_Glove");
  BLEServer *pServer = BLEDevice::createServer();
  pServer->setCallbacks(new ServerCallbacks());

  BLEService *pService = pServer->createService(SERVICE_UUID);

  pGestureChar = pService->createCharacteristic(
    GESTURE_CHAR_UUID,
    BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY
  );
  pGestureChar->addDescriptor(new BLE2902());

  BLECharacteristic *pHapticChar = pService->createCharacteristic(
    HAPTIC_CHAR_UUID,
    BLECharacteristic::PROPERTY_WRITE
  );
  pHapticChar->setCallbacks(new HapticCallbacks());

  pService->start();
  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(SERVICE_UUID);
  pAdvertising->setScanResponse(true);
  pAdvertising->start();

  Serial.println("Jusoor Firmware Ready (BLE Advertising)...");
}

void loop() {
  int f0 = readFilteredFlex(0);
  int f1 = readFilteredFlex(1);
  int f2 = readFilteredFlex(2);
  sampleIndex = (sampleIndex + 1) % numSamples;

  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  int gesture = classifyGesture(f0, f1, f2, a.acceleration.x, a.acceleration.y, a.acceleration.z);

  // إرسال الكود فقط عند تغيّره لتقليل الضوضاء والتكرار
  if (gesture != 0 && gesture != lastSentGesture) {
    lastSentGesture = gesture;
    Serial.printf("Gesture Code: %d | Flex: [%d, %d, %d]\n", gesture, f0, f1, f2);

    if (deviceConnected && pGestureChar != nullptr) {
      String payload = String(gesture);
      pGestureChar->setValue(payload.c_str());
      pGestureChar->notify();
    }
  } else if (gesture == 0) {
    lastSentGesture = 0; // السماح بإعادة إرسال نفس الإشارة بعد العودة للوضع المحايد
  }

  delay(50);
}
