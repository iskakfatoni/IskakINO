# IskakINO

[![Platform](https://img.shields.io/badge/platform-AVR%20%7C%20ESP8266%20%7C%20ESP32-green.svg)](#)
[![Precompiled](https://img.shields.io/badge/precompiled-full-blue.svg)](#)
[![GitHub release](https://img.shields.io/github/v/release/iskakfatoni/IskakINO?color=blue&logo=github)](https://github.com/iskakfatoni/IskakINO/releases)
[![License](https://img.shields.io/badge/license-MIT-lightgrey.svg)](LICENSE)

**IskakINO** adalah library Arduino terpadu (*Unified Library*) untuk **AVR, ESP8266, dan ESP32** dengan satu entry point `#include <IskakINO.h>`. Paket rilis ini sudah dilengkapi biner *pre-compiled* (`libIskakINO.a`) sehingga kompilasi sketsa berlangsung lebih cepat.

## Instalasi

### Arduino IDE
1. Unduh rilis terbaru (`.zip`) dari halaman [Releases](https://github.com/iskakfatoni/IskakINO/releases) atau clone repositori:
   ```bash
   git clone https://github.com/iskakfatoni/IskakINO.git
   ```
2. Pasang melalui **Sketch > Include Library > Add .ZIP Library...** atau salin folder `IskakINO` ke `Documents/Arduino/libraries/`.

### Arduino CLI
```bash
arduino-cli lib install --git-url https://github.com/iskakfatoni/IskakINO.git
```

### PlatformIO (`platformio.ini`)
```ini
lib_deps =
    https://github.com/iskakfatoni/IskakINO.git
```

## Quick Start

```cpp
#include <IskakINO.h>

IskakINO_ArduFast fast;
LiquidCrystal_I2C lcd(16, 2);

void setup() {
    fast.begin(115200);
    lcd.begin();
    lcd.typewriterStart("Halo IskakINO!", 0, 80);
}

void loop() {
    lcd.update();
    if (fast.every(1000, 0)) {
        fast.logf("Uptime: %lu ms", millis());
    }
}
```

## Daftar Modul & Dukungan Platform

- **Universal (AVR / ESP8266 / ESP32):** `ArduFast`, `Storage` (termasuk `beginEncrypted()`), `Crypto` (SHA-256, HMAC, HKDF, ChaCha20 AEAD, AES-128/256), `JSON`, `Filter`, `Button`, `Relay`, `Buzzer`, `LCD`, `OLED`, `RTC`, `Sensors` (DHT, DS18B20, Ultrasonic), `SmartVoice`, `PrayerTimes`.
- **Khusus WiFi (ESP8266 / ESP32):** `WifiPortal` (Captive Portal + OTA), `FastNTP`, `MQTT` (v3.1.1), `Telegram`, `WebSockets`.
- **Khusus ESP32:** `TaskCore` (FreeRTOS Dual-Core), `BLE` (tambahkan `#define ISKAKINO_ENABLE_BLE` sebelum `#include <IskakINO.h>` di ESP32 Core 4.0+), `Cam` (OV2640).
- **Khusus AVR:** `BasicIOShield` (EMS Basic I/O Shield).

## Contoh & Dokumentasi

- **11 Suite Contoh:** Lihat folder [`examples/`](examples/) (`01_Core_Basics` s/d `11_Crypto_Security`).
- **Panduan Modul:** Lihat folder [`readme/`](readme/) dan [`docs/`](docs/).
- **Catatan Rilis:** Lihat [RELEASE.md](RELEASE.md) & [CHANGELOG.md](CHANGELOG.md).

## Lisensi & Author

Lisensi **MIT** ([LICENSE](LICENSE)) — **Iskak Fatoni** ([@iskakfatoni](https://github.com/iskakfatoni)).
