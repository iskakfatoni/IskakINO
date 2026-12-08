# ⚡ Modul `IskakINO_WebSockets` (Real-Time Two-Way Streaming)

Modul **`IskakINO_WebSockets`** menyediakan implementasi protokol WebSocket (RFC 6455) mandiri, zero-dependency, ultra-cepat, dan hemat RAM untuk platform **ESP32** dan **ESP8266**.

Memungkinkan komunikasi dua arah *full-duplex* antara mikrokontroler dan web browser dashboard atau backend cloud dengan latensi sangat rendah (< 10 ms) tanpa overhead HTTP polling.

---

## 🌟 Fitur Utama
* **Zero-Dependency Handshake:** Algoritma hashing SHA-1 dan Base64 mandiri tanpa dynamic memory leak.
* **Server & Client Mode:**
  * `IskakINO_WebSocketsServer`: Host server lokal untuk dashboard web, multi-client, dan broadcasting data sensor.
  * `IskakINO_WebSocketsClient`: Client yang terhubung ke cloud backend (Node.js, Python, AWS, Cloudflare).
* **Non-Blocking & Event-Driven:** Callback terpadu (`CONNECTED`, `DISCONNECTED`, `TEXT`, `BINARY`, `PING`, `PONG`).
* **Frame Masking Compliance:** Memenuhi spesifikasi RFC 6455 (masking otomatis untuk frame client).

---

## 💻 Contoh Penggunaan Singkat

```cpp
#include <IskakINO.h>

IskakINO_WebSocketsServer ws(81);

void setup() {
    Serial.begin(115200);
    // Koneksi WiFi ...

    ws.onEvent([](uint8_t clientId, IskakWSEvent type, uint8_t* payload, size_t len) {
        if (type == IskakWSEvent::CONNECTED) {
            Serial.printf("Client #%u Terhubung!\n", clientId);
        } else if (type == IskakWSEvent::TEXT) {
            Serial.printf("Pesan Masuk: %s\n", (char*)payload);
        }
    });

    ws.begin();
}

void loop() {
    ws.tick(); // Event pump non-blocking

    // Broadcast data sensor setiap 500 ms
    static unsigned long lastSend = 0;
    if (millis() - lastSend >= 500) {
        lastSend = millis();
        ws.broadcastText("{\"temp\": 28.5}");
    }
}
```
