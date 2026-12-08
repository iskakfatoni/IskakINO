# 🧠 IskakINO Core & Framework Kernel

Pondasi utama (*Shared Core*) dan kerangka kerja modular (*Kernel Registry*) yang digunakan oleh seluruh modul di dalam ekosistem **IskakINO**.

---

## 📌 Komponen Core

Direktori `src/core/` menyediakan serangkaian header utilitas ringan tanpa dependensi eksternal:

| Berkas | Fungsi & Kemampuan Utama |
|---|---|
| [`IskakINO_Platform.h`](../src/core/IskakINO_Platform.h) | Deteksi arsitektur mikroprosesor (`ISKAKINO_PLATFORM_AVR`, `ISKAKINO_PLATFORM_ESP32`, `ISKAKINO_PLATFORM_ESP8266`) & driver register direct GPIO template `FastPin<P>`. |
| [`IskakINO_Scheduler.h`](../src/core/IskakINO_Scheduler.h) | Task manager asinkron non-blocking (`every()`, `everyPrecise()`, `once()`, `reset()`, `cancel()`) berbasis slot dan anti-drift. |
| [`IskakINO_Logger.h`](../src/core/IskakINO_Logger.h) | Utilitas logging seragam dengan sintaks `printf`-style dan kontrol debug runtime (`setDebug()`). |
| [`IskakINO_Diagnostic.h`](../src/core/IskakINO_Diagnostic.h) | Diagnostik hardware lintas platform: pemantau Free RAM/Heap, deteksi fragmentasi memori, dan alasan reset (`getResetReason()`). |
| [`IskakINO_Timer.h`](../src/core/IskakINO_Timer.h) | Stopwatch & countdown timer non-blocking ad-hoc (`IskakINO_Timer`, `IskakINO_TimerMicros`) untuk timeout dan durasi jeda mandiri. |
| [`IskakINO_RingBuffer.h`](../src/core/IskakINO_RingBuffer.h) | Circular FIFO ring buffer zero-heap berbasis template (`push`, `pop`, `peek`) untuk stream UART, sensor, dan komunikasi interupsi. |
| [`IskakINO_BitUtils.h`](../src/core/IskakINO_BitUtils.h) | Utilitas manipulasi bit, konversi Endianness Big/Little-Endian aman alignment, serta generator CRC-8, CRC-16, dan CRC-32. |
| [`IskakINO_Result.h`](../src/core/IskakINO_Result.h) | Standarisasi enum kode status dan hasil operasi di seluruh modul. |
| [`IskakINO_Version.h`](../src/core/IskakINO_Version.h) | Single source of truth untuk nomor versi library (`ISKAKINO_VERSION`). |
| [`IskakINO_Module.h`](../src/core/IskakINO_Module.h) | Interface dasar (`begin()`, `update()`, `moduleName()`) untuk adapter modul. |
| [`IskakINO_Kernel.h`](../src/core/IskakINO_Kernel.h) | Objek singleton global `IskakINO` untuk mendaftarkan dan menjalankan siklus hidup seluruh modul secara serentak. |
| [`IskakINO_TaskCore.h`](../src/core/IskakINO_TaskCore.h) | Pengelola dual-core ESP32 (FreeRTOS task pinning, mutex, queue) dengan fallback aman untuk platform non-ESP32. |

---

## ⚡ Direct Register I/O (`FastPin<P>`)

`FastPin<P>` adalah template C++ zero-cost abstraction untuk manipulasi pin mikrokontroler langsung ke register hardware:

```cpp
#include <IskakINO.h>

FastPin<13> ledPin;

void setup() {
    ledPin.mode(OUTPUT);
}

void loop() {
    ledPin.high();    // Set HIGH dalam 1-2 siklus clock
    delay(500);
    ledPin.low();     // Set LOW dalam 1-2 siklus clock
    delay(500);
    ledPin.toggle();  // Toggle pin langsung via register PINx / W1TC
    delay(500);
}
```

---

## ⚙️ Kernel Framework (`IskakINO_Kernel`)

Kernel memungkinkan beberapa modul berjalan bersamaan dengan manajemen siklus hidup terpusat:

```cpp
#include <IskakINO.h>

IskakINO_ArduFast fast;
LiquidCrystal_I2C lcd(16, 2);

IskakINO_ArduFastModule fastMod(fast, 115200);
IskakINO_LCDModule      lcdMod(lcd);

void setup() {
    IskakINO.registerModule(&fastMod);
    IskakINO.registerModule(&lcdMod);
    
    // Memanggil begin() seluruh modul sesuai urutan pendaftaran
    IskakINO.begin();
}

void loop() {
    // Memanggil update() seluruh modul secara otomatis
    IskakINO.update();
}
```

---

## 🔍 Diagnostik & Monitoring Memori (`IskakINO_Diagnostic`)

Mengetahui sisa RAM/Heap, mendeteksi fragmentasi, dan mendiagnosis penyebab reset tanpa library pihak ketiga:

```cpp
#include <IskakINO.h>

void setup() {
    Serial.begin(115200);

    // Cetak laporan lengkap status perangkat keras ke Serial
    IskakINO_Diagnostic::printSummary();

    // Atau ambil nilai metrik secara spesifik
    uint32_t freeBytes = IskakINO_Diagnostic::getFreeRAM();
    const char* reason = IskakINO_Diagnostic::getResetReason();
    Serial.print(F("Alasan Boot: "));
    Serial.println(reason);
}
```

---

## ⏱️ Standalone Non-Blocking Timer (`IskakINO_Timer`)

Stopwatch dan timer hitung mundur mandiri (tanpa slot ID) untuk timeout dan jeda:

```cpp
#include <IskakINO.h>

IskakINO_Timer wifiTimeout(10000); // 10 detik

void connectWiFi() {
    wifiTimeout.start();
    while (WiFi.status() != WL_CONNECTED) {
        if (wifiTimeout.hasExpired()) {
            Serial.println(F("Koneksi WiFi timeout!"));
            break;
        }
        delay(10);
    }
}
```

---

## 🔄 Zero-Heap Circular Ring Buffer (`IskakINO_RingBuffer`)

Antrean FIFO berkinerja tinggi berbasis template tanpa alokasi heap (`new`/`malloc`):

```cpp
#include <IskakINO.h>

IskakINO_RingBuffer<char, 64> serialQueue;

void loop() {
    while (Serial.available()) {
        serialQueue.push((char)Serial.read());
    }

    char c;
    while (serialQueue.pop(c)) {
        // Proses karakter data
    }
}
```

---

## 🔢 Manipulasi Bit, Endianness & CRC (`IskakINO_BitUtils`)

Konversi urutan byte network/sensor dan validasi integritas data:

```cpp
#include <IskakINO.h>

uint8_t payload[4] = {0x12, 0x34, 0x56, 0x78};
uint32_t val = IskakINO_BitUtils::readBE32(payload); // 0x12345678

// Hitung CRC-8 OneWire sensor atau CRC-16 Modbus
uint8_t crc = IskakINO_BitUtils::crc8(payload, 4);
```

---

## 📖 Penjelasan Contoh Terkait (`examples/01_Core_Basics`)

* **Lokasi Sketsa:** [`examples/01_Core_Basics/01_Core_Basics.ino`](../examples/01_Core_Basics/01_Core_Basics.ino)
* **Platform Target:** Universal (Arduino AVR, ESP8266, ESP32).
* **Fokus Pembelajaran:**
  1. Penggunaan I/O cepat dan task scheduler non-blocking (`fast.every()`, `fast.once()`).
  2. Implementasi antrean data zero-heap `IskakINO_RingBuffer` dan timer presisi `IskakINO_Timer`.
  3. Diagnostik hardware real-time (`IskakDiagnostic`) dan manipulasi data biner/CRC (`IskakBitUtils`).
  4. Penyimpanan persisten struct ke Flash/EEPROM dan serialisasi JSON terpadu.
