# 🗺️ Roadmap & Rencana Pengembangan IskakINO

Dokumen ini memuat daftar rencana fitur baru, modul inovatif, dan penyempurnaan arsitektur untuk pengembangan rilis **IskakINO** berikutnya (v1.2.0+).

> 💡 **Catatan Rilis:** Seluruh modul dan penyempurnaan versi **v1.1.0** telah selesai diimplementasikan secara penuh. Riwayat rilis lengkap dapat dilihat pada [RELEASE.md](RELEASE.md) dan [CHANGELOG.md](CHANGELOG.md).

---

## 🎯 Skala Prioritas Pengembangan (v1.2.0+)

| Prioritas | Modul / Fitur | Platform Target | Deskripsi Singkat | Status |
|:---:|---|---|---|:---:|
| **Tinggi** | **`IskakINO_Modbus`** | Universal (AVR / ESP32 / ESP8266) | Modbus RTU (RS485) & Modbus TCP untuk otomasi industri dan integrasi PLC. | 📋 Terencana |
| **Tinggi** | **`IskakINO_WebSockets`** | ESP32 / ESP8266 | Protokol komunikasi WebSocket real-time dua arah tanpa HTTP polling. | ✅ Selesai (v1.2.0-dev) |
| **Tinggi** | **`IskakINO_PrayerTimes`** | Universal (AVR / ESP32 / ESP8266) | Mesin jadwal sholat astronomis presisi tinggi, kalender Hijriah & arah kiblat. | ✅ Selesai (v1.2.0-dev) |
| **Sedang** | **`IskakINO_StepMotor`** | Universal | Kontrol motor stepper (A4988/DRV8825) dengan kurva akselerasi/deselerasi non-blocking. | 💡 Usulan |
| **Sedang** | **`IskakINO_CANBus`** | ESP32 / AVR | Komunikasi CAN Bus (MCP2515 / ESP32 TWAI) untuk telemetri otomotif & OBD-II. | 💡 Usulan |
| **Rendah** | **`IskakINO_LoRa`** | Universal | Komunikasi nirkabel jarak jauh (SX1276/SX1278) point-to-point tanpa internet. | 💡 Usulan |

---

## 📦 Rincian Rencana Modul Baru

### 1. 🏭 `IskakINO_Modbus` (Industrial Protocol Suite)
* **Target Hardware:** MAX485, SP3485, RS485 Shield, Modbus TCP over WiFi/Ethernet.
* **Fitur Utama:**
  * Master/Client & Slave/Server Mode untuk Modbus RTU dan Modbus TCP.
  * Pembacaan/penulisan register standar: *Discrete Inputs*, *Coils*, *Input Registers*, dan *Holding Registers*.
  * Non-blocking timing dengan toleransi frame silence 3.5 karakter (T3.5) berbasis `IskakINO_Scheduler`.

### 2. ⚡ `IskakINO_WebSockets` (Real-Time Two-Way Streaming)
* **Target Hardware:** ESP32 & ESP8266.
* **Fitur Utama:**
  * Komunikasi bidirectional full-duplex super cepat antara Web Dashboard dan ESP.
  * Mendukung text frame (JSON) dan binary stream.
  * Sinergi dengan `IskakINO_WifiPortal` untuk streaming telemetri sensor dengan latensi rendah (< 10 ms).

### 3. ⚙️ `IskakINO_StepMotor` & `IskakINO_Servo` (Motion & Robotics)
* **Target Hardware:** A4988, DRV8825, TMC2209, SG90, MG996R.
* **Fitur Utama:**
  * Profil gerak *Trapezoidal* & *S-Curve Acceleration/Deceleration* non-blocking.
  * Manajemen multi-stepper terkoordinasi (gerak linear interpolasi).
  * Posisi absolut, homing dengan limit switch, dan kontrol kecepatan dinamis.

### 4. 🚗 `IskakINO_CANBus` (Automotive Telemetry)
* **Target Hardware:** ESP32 internal TWAI driver, modul MCP2515 via SPI.
* **Fitur Utama:**
  * Pengiriman dan penerimaan frame CAN standard (11-bit) dan extended (29-bit).
  * Filter mask hardware untuk parsing PID OBD-II (kecepatan kendaraan, RPM, suhu mesin).

### 5. 📡 `IskakINO_LoRa` (Long-Range Point-to-Point)
* **Target Hardware:** Modul Semtech SX1276 / SX1278 (433MHz, 868MHz, 915MHz).
* **Fitur Utama:**
  * Komunikasi nirkabel jarak jauh antar-node tanpa dependensi gateway internet.
  * Konfigurasi Spreading Factor (SF), Bandwidth, dan Coding Rate yang mudah.
  * Paket data dengan enkripsi ringan bawaan IskakStorage.

---

## ⚡ Rencana Penyempurnaan Arsitektur & Core

### 1. Dual-Core FreeRTOS Task Manager (`ESP32`)
* Menyediakan helper task binding untuk mendelegasikan pemrosesan komputasi berat / kamera / streaming ke **Core 0**, sehingga eksekusi `loop()` di **Core 1** tetap responsif 100%.

### 2. Diagnostic Crash Dump & Watchdog Tracer
* Menyimpan rekaman riwayat *stack trace* dan penyebab restart (Watchdog Timeout, Brownout, Panic) secara otomatis ke Flash Storage (`IskakStorage`) untuk mempermudah audit perangkat di lapangan.

---

## 🤝 Kontribusi & Saran
Bagi komunitas, praktisi, dan pengembang yang ingin mengajukan ide modul baru atau membantu implementasi, silakan buka [Issue](https://github.com/iskakfatoni/IskakINO/issues) atau ajukan [Pull Request](https://github.com/iskakfatoni/IskakINO/pulls).
