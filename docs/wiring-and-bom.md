# مخطط التوصيل وقائمة المكونات (Wiring & BOM)

## 1. توصيل المكونات مع ESP32 (38-Pin)
| المكون | طرف التوصيل | منفذ ESP32 | ملاحظات |
| :--- | :--- | :--- | :--- |
| **Flex Sensor 1 (الإبهام)** | مخرج مقسم الجهد (10KΩ) | `GPIO 32` | يعمل كـ ADC1 مستقر مع BLE |
| **Flex Sensor 2 (السبابة)** | مخرج مقسم الجهد (10KΩ) | `GPIO 33` | يعمل كـ ADC1 مستقر مع BLE |
| **Flex Sensor 3 (الوسطى)** | مخرج مقسم الجهد (10KΩ) | `GPIO 34` | يعمل كـ ADC1 مستقر مع BLE |
| **MPU-6050** | `SDA` | `GPIO 21` | ناقل I2C |
| **MPU-6050** | `SCL` | `GPIO 22` | ناقل I2C |
| **MPU-6050** | `VCC` / `GND` | `3.3V` / `GND` | تغذية 3.3 فولت |
| **Vibration Motor** | قاعدة الترانزستور (Driver) | `GPIO 25` | يوصّل عبر ترانزستور ودايود حماية |

## 2. قائمة المكونات (BOM)
- **ESP32 (38-Pin)** + Baseboard Breakout
- **3x Flex Sensors (2.2")** + مقاومات **10KΩ**
- **MPU-6050** (6-Axis Accelerometer & Gyroscope)
- **Vibration Motor** (Coin Haptic Motor)
- **18650 Battery** + Holder + **TP4056 Type-C** Charging Module
