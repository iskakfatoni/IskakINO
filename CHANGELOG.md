# Changelog — IskakINO

Semua modul IskakINO kini berada dalam satu library dengan satu versi
global (`ISKAKINO_VERSION`, lihat `src/core/IskakINO_Version.h`). Library
lama (`IskakINO_ArduFast`, `IskakINO_Storage`, `IskakINO_LiquidCrystal_I2C`,
`IskakINO_WifiPortal`, `IskakINO_FastNTP`, `IskakINO_SmartVoice`) resmi
**deprecated** per rilis ini — histori versi masing-masing sebelum
penggabungan tetap didokumentasikan di bawah untuk keperluan migrasi.

## [1.1.8] — Modul Kriptografi Universal, Enkripsi Storage, & Audit Keamanan Menyeluruh

Pembaruan fitur keamanan & kriptografi universal lintas platform (AVR, ESP8266, ESP32), pengerasan modul jaringan, serta perbaikan menyeluruh hasil audit memori, ISR, dan portabilitas.

### crypto/ & storage/ [BARU & PENYEMPURNAAN]
- **Modul `IskakINO_Crypto` (`IskakINO_SHA256`):** Implementasi mandiri SHA-256, HMAC-SHA256, HKDF-SHA256, ChaCha20, AEAD (`seal`/`open`), AES-128/256 (CTR/CBC), Base64, Hex, dan `secureZero()`/`constantTimeEquals()`.
- **Enkripsi Storage (`IskakStorage.beginEncrypted()`):** Penyimpanan terenkripsi dengan ChaCha20 + keyed MAC di EEPROM/Preferences/LittleFS, perbaikan `exists()` AVR pada slot terenkripsi, `secureZero()` buffer sebelum `delete[]`, serta proteksi overflow `size_t` 16-bit pada AVR.
- **Contoh Sketsa Baru:** `examples/11_Crypto_Security/11_Crypto_Security.ino`.

### core/, networking/, drivers/, & examples/ [PERBAIKAN]
- **Core & Filter:** `IskakINO_RingBuffer` kini aman untuk konteks ISR (`volatile` + critical section); perbaikan overflow `int8_t` di `IskakINO_MedianFilter<N>=129` dan `int` 16-bit di `IskakINO_EMAFilter::computeFast`.
- **Networking & JSON:** Dukungan 64-bit `chat.id` di `IskakINO_Telegram`, akumulasi handshake multi-paket di `IskakINO_WebSocketsServer`, validasi akhir header di `IskakINO_WebSocketsClient`, guard `payload == nullptr` & 4-byte Remaining Length di `IskakINO_MQTT`, penanganan `UPLOAD_FILE_ABORTED` & auto-mount LittleFS di `IskakINO_WifiPortal`, guard `nullptr` di `IskakINO_FastNTP`, serta overload `addValue(double)` & validasi ketat `isValidRawJson` di `IskakINO_JSON`.
- **Drivers & Examples:** Perbaikan suhu negatif *two's complement* DS3231 di `IskakINO_RTC`, guard `_connected`/clipping di `IskakINO_OLED`, guard `_addr == 0x00` & `delayTime < 0` di `LiquidCrystal_I2C`, perbaikan `_presetStep` di `IskakINO_Buzzer`, `_hasSwitched` & counter blink di `IskakINO_Relay`, guard `_pin == 255` di `IskakINO_DS18B20`, serta sinkronisasi `examples/` dan `keywords.txt`.
- **Host-Side Unit Tests:** Penambahan test suite `tests/host/test_iskakino.cpp` (`-Wall -Wextra -Werror`).

## [1.1.7] — Utilitas Core Baru, Konsolidasi 10 Suite Contoh, & Optimasi

Pembaruan penyempurnaan arsitektur core, pengurangan duplikasi kode, perbaikan kompatibilitas ESP32 Core 3.x, serta konsolidasi seluruh contoh sketsa menjadi 10 suite tematik.

### core/ & ardufast/ [BARU & PENYEMPURNAAN]
- **Utilitas Core Baru:** Menambahkan `IskakINO_Diagnostic` (`IskakINO_Memory`), `IskakINO_Timer` / `IskakINO_TimerMicros`, `IskakINO_RingBuffer`, dan `IskakINO_BitUtils` (byte swap, aligned read/write BE/LE, CRC-8/16/32).
- **Kompatibilitas ESP32 Core 3.x:** Memperbaiki akses register `GPIO.out` pada `FastPin<P>` untuk ESP32 Core 3.x.
- **Optimasi & Hardening:** Memperbaiki proteksi pembagian nol dan clamping pada analog/EMA, optimasi `ArduFast`, pengerasan `Logger`, `Scheduler`, dan `TaskCore`, serta penghapusan kode redundan/stub.
- **Eliminasi Duplikasi:** Menyatukan kalkulasi EMA (`IskakINO_EMAFilter::compute` / `computeFast`) dan mendelegasikan CRC-8 1-Wire (`IskakINO_DS18B20`) ke `IskakINO_BitUtils::crc8`.

### lcd/, ble/, voice/, websockets/, & examples/ [PERBAIKAN]
- **ESP32 Core 4.0.0 BLE Support:** Menambahkan dukungan API BLE baru (`<BLE.h>`) di `IskakINO_BLE` (header-only, opt-in via `#define ISKAKINO_ENABLE_BLE` di Core 4.0+ agar sketch non-BLE tetap hemat Flash ~600 KB) dengan tetap mempertahankan kompatibilitas penuh Core 2.x/3.x.
- **LCD Icons:** Menghapus kondisi unsigned tautologis `&& r >= 0` di `generateWifiIcon()` (`IskakINO_LCD_Icons.h`) agar bebas warning `-Wtype-limits`.
- **Konsolidasi Contoh (`examples/`):** Merapikan 28 sketsa lama menjadi 10 thematic suites (`01_Core_Basics` s/d `10_SmartMosqueClock`) dengan API alias (`voice`, `websockets`) dan pembaruan `keywords.txt` serta `README.md`.

## [1.1.5] — Modul WebSockets, PrayerTimes, & Penyempurnaan Basic I/O Shield

Pembaruan yang menghadirkan modul WebSockets streaming RFC 6455 dua arah, mesin kalkulator astronomis PrayerTimes (jadwal sholat, kalender Hijriah & arah kiblat), serta penyempurnaan menyeluruh modul hardware EMS Basic I/O Shield (Buzzer, Infrared, perbaikan peragaan 7-segment).

### shield/ (IskakINO_BasicIOShield) [PENYEMPURNAAN]
- **Koreksi Peragaan 7-Segment di Board Riil:** Mengisolasi kontrol LED dari multiplexer 7-segment pada sketsa contoh `10_BasicIOShield_Overview.ino`, mengatasi masalah tabrakan jalur sinyal (shared bus Pin D6..D9) yang sebelumnya menyebabkan tampilan angka di 7-segment menjadi cacat/kacau.
- **Dukungan Audio Buzzer Onboard (Pin D3):** Menambahkan method `BuzzerOn()`, `BuzzerOff()`, dan `Beep(durationMs)` untuk audio click feedback dan alarm.
- **Sensor Rintangan & Proximity Infrared (TX: D5, RX: A1):** Menambahkan method `IROn()`, `IROff()`, `ReadIRReceiver()`, dan `IsIRObjectDetected()`.
- **Koreksi Pin Potensiometer:** Memperbarui pemetaan pin ADC potensiometer ke `A0` (sesuai skematik hardware EMS Basic I/O Shield) dan `A1` untuk fototransistor receiver IR.
- **Getter Status Display:** Menambahkan `isDisplayEnabled()` dan `getDisplay()` untuk inspeksi status display.
- **Contoh Sketsa:** `10_BasicIOShield_Overview.ino` diperbarui untuk mendemonstrasikan seluruh I/O secara harmonis tanpa tabrakan pin.

### websockets/ (IskakINO_WebSockets) [BARU]
- **IskakINO_WebSocketsServer:** Server WebSocket multi-client non-blocking zero-dependency untuk ESP32 & ESP8266 dengan dukungan broadcasting dan unicast.
- **IskakINO_WebSocketsClient:** Klien WebSocket dengan auto-reconnect, masking frame RFC 6455, dan koneksi cloud backend.
- **IskakINO_WS_SHA1 & IskakINO_WS_Frame:** Engine hashing SHA-1 dan Base64 mandiri zero-malloc untuk kalkulasi handshake `Sec-WebSocket-Accept`.
- **Event-Driven Callback:** Mendukung event `CONNECTED`, `DISCONNECTED`, `TEXT`, `BINARY`, `PING`, `PONG`.
- **Contoh Sketsa:** `27_WebSockets_RealtimeDashboard.ino` (Web dashboard interaktif dengan kontrol relay instan & streaming sensor <10ms).

### prayertimes/ (IskakINO_PrayerTimes) [BARU]
- **Mesin Jadwal Sholat Astronomis Presisi Tinggi:** Menghitung 7 jadwal sholat utama & sunnah (*Imsak, Subuh, Syuruq, Dhuha, Dzuhur, Ashar, Maghrib, Isya, Midnight*) secara 100% offline tanpa internet.
- **Standar Resmi Kemenag RI (Default):** Menggunakan sudut Subuh -20°, Isya -18°, dan koreksi *Ihtiyath* +2 menit. Mendukung pula MWL, Egypt, Makkah, ISNA, Karachi, dan Custom.
- **Kalender Hijriah & Kompas Arah Kiblat:** Konverter kalender Masehi ke Hijriah otomatis dan penghitungan sudut derajat arah kiblat ke Ka'bah.
- **Helper Jam Masjid (JWS):** Menghitung mundur waktu sholat (`getTimeRemaining()`), jadwal sholat berikutnya (`getNextPrayer()`), dan deteksi adzan (`isPrayerTimeNow()`).
- **Universal:** Berjalan di Arduino AVR (Uno/Nano/Mega), ESP8266, dan ESP32 dengan memory footprint < 200 bytes.
- **Contoh Sketsa:** `28_PrayerTimes_SmartMosqueClock.ino`

## [1.1.0] — Ekspansi Modul IoT, Periferal, Sensor Suite, & BLE

Pembaruan besar (*Minor Release*) ekosistem IskakINO yang menambahkan modul komunikasi IoT (MQTT, Telegram), driver hardware RTC (DS3231/DS1307/PCF8563), suite sensor zero-dependency (DHT, DS18B20 1-Wire, Ultrasonic), BLE NUS UART bridge, multi-SSID fallback, buzzer RTTTL, OLED hemat RAM, button gestures, smart relay, filter sinyal lanjutan, dan driver kamera ESP32-CAM.

### core/ (IskakINO_TaskCore) [BARU]
- **Dual-Core FreeRTOS Task Manager (Khusus ESP32):** Eksekusi worker task terdedikasi di Core 0 atau Core 1 (`run()`, `runEvery()`, `runOnce()`) tanpa memblokir `loop()` utama di Core 1.
- **IskakINO_Queue<T, Capacity>:** Antrean data FIFO thread-safe inter-core untuk bertukar data antar-core tanpa *race condition*.
- **IskakINO_Mutex & IskakINO_LockGuard:** Sinkronisasi variabel bersama berbasis RAII lock guard.
- **Contoh Sketsa:** `26_DualCore_TaskManager.ino`

### json/ (IskakINO_JSON) [BARU]
- **IskakJSONBuilder:** Fluid string & stream builder untuk menyusun payload format JSON objek dan array bersarang tanpa overhead alokasi ganda.
- **IskakJSONReader:** Parser zero-copy tokenizer yang mem-parsing key-value secara instan dan *type-safe* tanpa alokasi pohon DOM dinamis di RAM heap.
- **Universal:** Berjalan di Arduino AVR Uno/Nano (2KB RAM), ESP8266, dan ESP32 dengan memory footprint < 48 Bytes RAM dan < 2.5 KB Flash.
- **Contoh Sketsa:** `25_JSON_BuildAndParse.ino`

### ble/ (IskakINO_BLE) [BARU]
- **Nordic UART Service (NUS):** Komunikasi nirkabel BLE dua arah berbasis standar NUS khusus ESP32.
- **Komunikasi Dua Arah & Command Dispatcher:** Telemetri via BLE Notify (`send()`, `sendf()`) dan command dispatcher (`onCommand("/relay", cb)`).
- **Auto Re-Advertising:** Otomatis memulai ulang advertising saat smartphone terputus.
- **Kernel Adapter:** `IskakINO_BLEModule` untuk pendaftaran otomatis ke kernel `IskakINO`.
- **Contoh Sketsa:** `24_BLE_SerialTerminal.ino`

### sensors/ (IskakINO_Sensors) [BARU]
- **IskakINO_DHT (DHT11, DHT22, AM2302, DHT21):** Pembacaan suhu, kelembapan, dan Heat Index dengan validasi checksum 8-bit otomatis dan pembatasan interval sampling non-blocking.
- **IskakINO_DS18B20 (Maxim 1-Wire Digital Thermometer):** Protokol 1-Wire native mandiri dengan validasi CRC-8 internal dan resolusi 12-bit (0.0625°C).
- **IskakINO_Ultrasonic (HC-SR04, JSN-SR04T):** Pengukuran jarak ultrasonik dengan filter penghalus sinyal bawaan (`IskakINO_MedianFilter` 5-sample).
- **Contoh Sketsa:** `21_Sensors_DHT_Environment.ino`, `22_Sensors_DS18B20_1Wire.ino`, `23_Sensors_Ultrasonic_Filtered.ino`

### rtc/ (IskakINO_RTC) [BARU]
- **Multi-Chip Auto Detection:** Deteksi otomatis chip RTC pada bus I2C: **DS3231**, **DS1307**, atau **PCF8563**.
- **Struktur Waktu & Formatter `IskakDateTime`:** Konversi dua arah UNIX epoch, nama hari & bulan dalam Bahasa Indonesia/Inggris, serta algoritma Day-of-Week Tomohiko Sakamoto.
- **Sensor Suhu Presisi (DS3231):** Membaca temperatur on-chip resolusi 0.25°C via `getTemperature()`.
- **Hybrid Clock Sinergi FastNTP:** Pada ESP32/ESP8266, metode `syncWithNTP(ntp)` secara otomatis memperbarui jam fisik RTC dari NTP saat online dan beralih mulus membaca jam dari RTC saat offline.
- **Kernel Adapter:** `IskakINO_RTCModule` untuk pendaftaran otomatis ke kernel `IskakINO`.
- **Contoh Sketsa:** `19_RTC_ClockCalendar.ino`, `20_RTC_HybridNTP.ino`

### mqtt/ (IskakINO_MQTT) [BARU]
- **MQTT v3.1.1 Client Mandiri:** Implementasi protokol native di atas `WiFiClient` tanpa library pihak ketiga.
- **Fitur Lengkap:** Publish/Subscribe, topic-specific callback, global message callback, Last Will and Testament (LWT), keepalive ping (15s), dan auto-reconnect loop non-blocking.
- **Kernel Adapter:** `IskakINO_MQTTModule` untuk pendaftaran otomatis ke kernel `IskakINO`.
- **Contoh Sketsa:** `17_MQTT_Telemetry.ino`

### telegram/ (IskakINO_Telegram) [BARU]
- **Telegram Bot Client via HTTPS:** Menggunakan `WiFiClientSecure` dengan mode `setInsecure()` otomatis untuk efisiensi RAM.
- **Fitur Lengkap:** `sendMessage()`, `sendAlert(title, message, emoji)`, pendaftaran command handler interaktif (`onCommand("/cmd", cb)`), dan polling pesan masuk asinkron non-blocking (`enablePolling()`).
- **Kernel Adapter:** `IskakINO_TelegramModule` untuk pendaftaran otomatis ke kernel `IskakINO`.
- **Contoh Sketsa:** `18_Telegram_AlertBot.ino`

### wifi/ (IskakINO_WifiPortal) [PENYEMPURNAAN]
- **Multi-SSID Profile Fallback:** Manajemen multi-profil WiFi tersimpan di NVS/LittleFS lengkap dengan Web UI daftar profil dan tombol hapus (`/delete_wifi`).
- **Runtime Auto-Failover di `tick()`:** Reconnect loop 3x dan pemicu *async scan* untuk berpindah otomatis ke SSID cadangan dengan sinyal RSSI terkuat sebelum membuka AP Portal.
- **Contoh Sketsa:** Pembaruan pada `05_WifiPortal_CaptivePortal.ino`.

### buzzer/, oled/, button/, relay/, filter/, cam/ [BARU]
- **`IskakINO_Buzzer`:** Piezo buzzer driver, nada status beeping, chime, dan RTTTL player (`11_Buzzer_MelodyBeep.ino`).
- **`IskakINO_OLED`:** Display driver SSD1306/SH1106 I2C ultra-hemat RAM (< 40B RAM), animasi teks, dan grafik ikon IoT (`12_OLED_GraphicsAnimation.ino`).
- **`IskakINO_Button`:** Deteksi gesture single, double, multi-click, & hold (`13_Button_MultiGesture.ino`).
- **`IskakINO_Relay`:** Smart relay actuator dengan auto-off pulse timer dan blink cadence (`14_Relay_PulseBlink.ino`).
- **`IskakINO_Filter`:** DSP Kalman 1D, Moving Median, EMA, & Linear Calibrator (`15_Filter_SensorSmoothing.ino`).
- **`IskakINO_Cam`:** Driver kamera ESP32-CAM OV2640, JPEG capture, & Flash LED (`16_ESP32Cam_SnapshotStream.ino`).

## [1.0.0] — Rilis pertama IskakINO gabungan

Penggabungan 6 library standalone menjadi satu library dengan shared
`src/core/` (Platform, Result, Logger, Scheduler, Version). Signature
seluruh fungsi publik tiap modul **tidak berubah** dari versi standalone
terakhirnya — lihat catatan per-modul di bawah untuk detail perubahan
internal dan penambahan opsional.

### core/ (baru)
- `IskakINO_Platform.h` — deteksi platform & `FastPin<P>` terpusat (diambil dari ArduFast).
- `IskakINO_Result.h` — enum status operasi terpusat; `IskakStorageResult` kini alias darinya.
- `IskakINO_Logger.h` — logging printf-style dengan flag debug per-instance (diekstrak dari ArduFast).
  - **Bug fix (ditemukan lewat CI sungguhan `arduino:avr:uno`):** avr-libc `<math.h>` (ke-include transitif lewat `Arduino.h`) mendefinisikan `log`/`logf` sebagai macro saling terhubung (arahnya `#define logf log`, dikonfirmasi lewat 2 iterasi CI karena dugaan awal arahnya terbalik). Ini bikin method `logf()` (variadic) di `IskakINO_Logger` (dan `IskakINO_ArduFast`, yang punya pola sama) diam-diam "dibajak" jadi `log()` saat preprocessing, bentrok-ambigu dengan method `log()` yang sudah ada — `error: call of overloaded 'log(...)' is ambiguous`. Diperbaiki dengan `#undef log` **dan** `#undef logf` (di-guard `#ifdef`, aman di platform yang tidak punya macro ini) di `core/IskakINO_Logger.h` — fix terpusat di sini otomatis berlaku ke semua modul yang compose Logger (Storage, LCD, SmartVoice), bukan cuma ArduFast.
- `IskakINO_Scheduler.h` — task manager non-blocking `every()`/`once()`/`reset()`/`cancel()` (diekstrak dari ArduFast).
- `IskakINO_Version.h` — satu sumber versi (`ISKAKINO_VERSION`) untuk seluruh library.
- `IskakINO_Module.h` + `IskakINO_Kernel.h` — **lapisan framework opsional**: interface `begin()`/`update()` seragam + kernel/registry global (`IskakINO`) yang otomatis memanggil `begin()`/`update()` semua modul terdaftar. Tiap modul asli (ArduFast/Storage/LCD/WifiPortal/FastNTP/SmartVoice) TIDAK diubah sama sekali — didaftarkan lewat kelas adapter tipis (`IskakINO_*Module`) satu per modul, supaya API publik yang sudah diverifikasi lintas 6 pilot migrasi tetap 100% backward-compatible. Pola manual (panggil `begin()`/`tick()`/`update()` tiap modul sendiri-sendiri) tetap didukung penuh — kernel murni kenyamanan opsional. Lihat `examples/08_Framework_Kernel`.

### ardufast/ (dari IskakINO_ArduFast v1.1.0)
- Kini compose `IskakINO_Scheduler` & `IskakINO_Logger` dari core, bukan duplikasi kode sendiri.
- **Baru:** `setDebug(bool)` — bungkam logging tanpa hapus baris `logf()` di sketsa.
- Perilaku publik 100% identik (diverifikasi lewat re-run test suite asli, 20/20 lolos).

### storage/ (dari IskakINO_Storage v1.1.0)
- `enum class IskakStorageResult` lokal dihapus, kini alias dari `core/IskakINO_Result.h` (nilai numerik identik).
- Logging (`_printDebug`) kini lewat `IskakINO_Logger`.
- **Baru:** `setDebug(bool)` — ubah mode debug tanpa `begin()` ulang.
- **Bug fix (ditemukan lewat CI sungguhan `arduino:avr:uno`, bukan mock):** `#include <type_traits>` gagal compile di avr-gcc lama milik core `arduino:avr` (`fatal error: type_traits: No such file or directory`). Diganti builtin compiler GCC (`__has_trivial_copy`/`__has_trivial_destructor`) yang tidak butuh header apa pun, tersedia di semua toolchain berbasis GCC tanpa kecuali — `static_assert` trivially-copyable di `save()`/`load()` tetap berfungsi sama persis.

### wifi/ (dari IskakINO_WifiPortal v1.1.0)
- Macro platform (`#if defined(ESP32)`, dll.) terpusat lewat `core/IskakINO_Platform.h`.
- Portal timeout & auto-reconnect 30 detik kini pakai `IskakINO_Scheduler` bersama (dulu masing-masing variabel `millis()` manual).
- **Bug fix:** varian ESP8266 di `saveParams()`/`saveWifiList()`/`loadParams()`/`loadWifiList()` tidak pernah memvalidasi `LittleFS.open()` — sekarang divalidasi.
- **Baru:** `lastError()` (`IskakINO_Result`), `setDebug(bool)`.
- **Perbaikan struktural:** seluruh header/cpp kini dibungkus `#if defined(ISKAKINO_HAS_WIFI)` supaya aman di-include dari `IskakINO.h` di board non-WiFi (AVR) tanpa gagal compile.

### shield/ (dari BASIC-I-O-SHIELD-LIBRARY)
- **Baru:** Integrasi modul driver hardware **EMS Basic I/O Shield** (`IskakINO_BasicIOShield`, alias `BasicIOShield`) khusus untuk mikrokontroler **Arduino AVR**.
- Fitur lengkap: 4x LED Output, 2x Push Button Input, 1x Potensiometer ADC, Dual-digit 7-Segment multiplexing non-blocking (`setDisplay()`, `update()`, `clearDisplay()`), dan 10-Bit I2C DAC AD5612 (`WriteDAC()`).
- Adapter kernel framework `IskakINO_BasicIOShieldModule` untuk integrasi otomatis ke `IskakINO_Kernel`.
- Seluruh file dibungkus guard platform `#if defined(ISKAKINO_PLATFORM_AVR)` sehingga silent-skip (no-op aman) jika di-compile pada board non-AVR (ESP32/ESP8266).

### examples/
- **Bug fix (ditemukan lewat CI sungguhan `arduino:avr:uno`):** `04_SmartVoice_PlayTrack` hardcode `Serial2` untuk komunikasi ke DFPlayer Mini — gagal compile di Arduino Uno/Nano (`error: 'Serial2' was not declared in this scope`) karena ATmega328P cuma punya SATU UART hardware. Diperbaiki jadi portable: `SoftwareSerial` (pin 10/11) untuk board tanpa UART kedua, `Serial2` asli tetap dipakai di ESP32 (punya UART hardware ekstra, lebih baik daripada SoftwareSerial).
- **Baru:** Contoh sketsa `10_BasicIOShield_Overview` yang mendemonstrasikan pengoperasian LED, Button, Potensiometer, 7-Segment non-blocking, dan I2C DAC pada board Arduino Uno (AVR).

### storage, lcd, voice, ntp, wifi, shield — semua modul (rangkuman tambahan opsional)
- `lcd/` (dari IskakINO_LiquidCrystal_I2C):
  - Backlight auto-timeout & interval typewriter/scroll kini pakai `IskakINO_Scheduler` bersama. `LCD_ENABLE_SERIAL_DEBUG` (compile-time) tetap didukung, plus `setDebug()` runtime baru.
  - **Baru:** **Custom Icon Generator** — helper dinamis untuk baterai (`createBatteryIcon()` / `drawBattery()`), sinyal Wi-Fi bar (`createWifiIcon()` / `drawWifiSignal()` / `drawWifiSignalRssi()`), dan termometer (`createThermometerIcon()` / `drawThermometer()`) tanpa manipulasi byte manual.
  - **Baru:** **Dynamic Banner / Page Flipper** — transisi multi-halaman non-blocking otomatis (`bannerStart()`, `bannerStop()`, `bannerPause()`, `bannerResume()`, `bannerNext()`, `bannerPrev()`, `bannerSetPage()`) mendukung daftar statis `LCDPage` maupun callback realtime `LCDBannerCallback`.
- `voice/` (dari IskakINO_SmartVoice, rilis sebelumnya belum bernomor versi resmi): **baru** `IskakINO_Logger` (default nonaktif) dan `lastError()` (`IskakINO_Result`) — banyak fungsi yang dulu diam-diam gagal validasi kini punya `NOT_CONNECTED`/`INVALID_ARG`/`TIMEOUT`/`WRITE_FAILED` yang bisa dicek.
- `ntp/` (dari IskakINO_FastNTP v1.1.0): **baru** `IskakINO_Logger` opsional (default nonaktif). State machine backoff/rotate sengaja **tidak** dipetakan ke Scheduler (lihat komentar di header) karena logikanya terlalu spesifik.
- `ntp/` dan `wifi/`: kedua header dibungkus `#if defined(ISKAKINO_HAS_WIFI)` secara menyeluruh (silent-skip di board non-WiFi, bukan `#error`) — penting karena Arduino mengkompilasi semua `.cpp` di `src/` terlepas dari pemakaian sketch.

---

## Histori versi sebelum penggabungan (per-modul, standalone)

### IskakINO_ArduFast
- **1.1.0** — Runtime-configurable task slot, `once()`/`reset()`/`cancel()`, `readEMA()`, `logFloat()`, `logf()`, `library.json`, native unit test.
- **1.0.1** — `FastPin<P>` diperbaiki jadi direct register access sungguhan (sebelumnya cuma wrapper `digitalWrite()`).
- **1.0.0** — Rilis awal.

### IskakINO_Storage
- **1.1.0** — `reserve()`, `exists()`/`remove()`, `IskakStorageResult`+`lastError()`, callback korup/migrasi, `saveString()`/`loadString()`, mode log ring-buffer, enkripsi XOR, dukungan RP2040.
- **1.0.1** — Fix instance global `IskakStorage` yang tidak pernah didefinisikan, `save()` selalu return true, validasi `File::open()` ESP8266, bounds-check EEPROM AVR.
- **1.0.0** — Rilis awal.

### IskakINO_WifiPortal
- **1.1.0** — Multi-WiFi dengan fallback RSSI, `beginAsync()` non-blocking, `isConnected()`/`state()`, deteksi OS captive portal, `setAdminPin()`.
- **1.0.1** — Rilis pertama di Arduino Library Manager.
- **1.0.0** — Rilis awal.

### IskakINO_FastNTP
- **1.1.0** — Multi-server failover, `getUtcEpoch()`/`setUtcEpoch()`, event callback, deteksi Kiss-of-Death (RFC 5905), dukungan Ethernet shield.
- **1.0.1** — Fix `isAlarmActive()` one-shot, validasi ukuran paket UDP, overflow `isTimeReliable()`.
- **1.0.0** — Rilis awal.

### IskakINO_LiquidCrystal_I2C
- **1.1.0** — Typewriter/scroll non-blocking, `printCenter`/`typewriter` overload `const char*`, backlight auto-timeout, progress bar, safe multi-LCD init, `printFormatted()`, `IskakINO_LCD_Icons.h`.
- **1.0.3** — Rilis di Arduino Library Manager.
- **1.0.0** — Rilis awal.

### IskakINO_SmartVoice
- **1.0.0** — Rilis awal: kontrol DFPlayer Mini via `Stream&`, fix `isSDCardReady()` false positive, null pointer guard, checksum di `readResponse()`.
