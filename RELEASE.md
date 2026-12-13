# Release Notes — IskakINO v1.1.8

**Versi:** `1.1.8`  
**Tanggal:** 13 Desember 2026  
**Author:** Iskak Fatoni ([@iskakfatoni](https://github.com/iskakfatoni))

## Sorotan Utama
- **Modul Baru `IskakINO_Crypto`:** SHA-256, HMAC-SHA256, HKDF, ChaCha20, AEAD (`seal`/`open`), AES-128/256 (CTR/CBC), dan Base64/Hex (AVR, ESP8266, ESP32) + contoh [`11_Crypto_Security`](examples/11_Crypto_Security/).
- **Encrypted Storage:** `IskakStorage.beginEncrypted()` untuk enkripsi data & log di EEPROM, Preferences, dan LittleFS.
- **Hardening & Perbaikan Bug:** Perbaikan keamanan memori AVR 16-bit, ISR-safe `IskakINO_RingBuffer`, dukungan 64-bit `chat.id` Telegram, handshake WebSockets multi-paket, dekode suhu negatif DS3231, serta perbaikan driver OLED, LCD, Relay, Buzzer, MQTT, FastNTP, dan WifiPortal.

## Instalasi / Update
- **Arduino IDE / CLI:** `arduino-cli lib install --git-url https://github.com/iskakfatoni/IskakINO.git`
- **PlatformIO:** `https://github.com/iskakfatoni/IskakINO.git#1.1.8`
