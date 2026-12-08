# ⚡ Modul: IskakINO_TaskCore (Dual-Core FreeRTOS Task Manager)

Modul pengelola proses multi-core (*multi-threading*) berbasis **FreeRTOS** yang dirancang khusus untuk memaksimalkan potensi kedua inti prosesor (**Core 0 & Core 1**) pada mikrokontroler **ESP32**.

---

## 🛠️ Fitur Utama

1. **Pemanfaatan Dual-Core Simultan:** Menjalankan task intensif (seperti kamera, filtering sinyal, kalkulasi matematika, kompresi data) di **Core 0** tanpa mengganggu responsivitas `loop()` di **Core 1**.
2. **Abstraksi Bersih & Type-Safe:** Menghilangkan kerumitan sintaks FreeRTOS tingkat rendah (`xTaskCreatePinnedToCore`, alokasi parameter pointer mentah).
3. **Pola Eksekusi Fleksibel:**
   * `runEvery(intervalMs, callback)`: Menjalankan task berkala non-blocking.
   * `run(callback)`: Menjalankan loop task kontinu.
   * `runOnce(callback)`: Menjalankan task sekali di background (*self-terminating*).
4. **Thread-Safe Data Exchange (`IskakINO_Queue`):** Antrean data FIFO inter-core untuk mengirim data antar-core dengan aman tanpa *race condition*.
5. **Sinkronisasi Resource (`IskakINO_Mutex` & `IskakINO_LockGuard`):** Proteksi variabel bersama dengan pola RAII (*Resource Acquisition Is Initialization*).
6. **Proteksi Task Watchdog Timer (TWDT):** Dilengkapi otomatisasi *delay yield* untuk mencegah *watchdog panic*.
7. **Stack High Watermark Monitor:** Memantau sisa memori stack task melalui `getFreeStack()`.

---

## 💻 Contoh Penggunaan Singkat

```cpp
#include <IskakINO.h>

// 1. Antrean data aman dari Core 0 ke Core 1
struct DataPaket {
    float suhu;
};
IskakINO_Queue<DataPaket, 10> antrean;

// 2. Buat worker task di Core 0 (Stack 4096 bytes, Prioritas 1)
IskakINO_TaskCore workerCore0(ISKAK_CORE_0, 4096, 1);

void setup() {
    Serial.begin(115200);

    // Jalankan pembacaan di Core 0 setiap 100 ms
    workerCore0.runEvery(100, []() {
        DataPaket p;
        p.suhu = analogRead(34) * 0.1f; // Eksekusi di Core 0
        antrean.push(p);
    });
}

void loop() {
    // Core 1 bebas melayani antarmuka pengguna & tombol tanpa lag!
    DataPaket terima;
    if (antrean.pop(terima)) {
        Serial.print("Suhu: ");
        Serial.println(terima.suhu);
    }
}
```

---

## 📖 Referensi API Publik

### Kelas `IskakINO_TaskCore`
* `IskakINO_TaskCore(uint8_t core = 0, uint32_t stackSize = 4096, uint8_t priority = 1)`: Konstruktor dengan pilihan target core (0 atau 1).
* `bool begin(const char* taskName = "IskakTask")`: Menginisialisasi nama task.
* `bool run(std::function<void()> taskFunc)`: Menjalankan loop task kontinu di core yang dipilih.
* `bool runEvery(uint32_t intervalMs, std::function<void()> taskFunc)`: Menjalankan task secara periodik di core yang dipilih.
* `bool runOnce(std::function<void()> taskFunc)`: Menjalankan task satu kali secara asinkron (*fire-and-forget*).
* `void pause()` / `void resume()`: Menjeda dan melanjutkan eksekusi task.
* `void stop()`: Menghentikan dan menghapus task dari memori FreeRTOS.
* `bool isRunning() const` / `bool isPaused() const`: Status eksekusi task.
* `uint8_t getCoreID() const`: Mengembalikan nomor core (0 atau 1).
* `uint32_t getFreeStack() const`: Mengembalikan sisa memori stack (*Stack High Watermark* dalam satuan bytes).

### Kelas `IskakINO_Mutex` & `IskakINO_LockGuard`
* `bool lock(uint32_t waitMs = portMAX_DELAY)`: Mengunci mutex.
* `void unlock()`: Membuka kunci mutex.
* `IskakINO_LockGuard(IskakINO_Mutex& mutex, uint32_t waitMs)`: RAII wrapper untuk auto-lock dan auto-unlock saat keluar dari scope `{}`.

### Kelas Template `IskakINO_Queue<T, Capacity>`
* `bool push(const T& item, uint32_t waitMs = 0)`: Memasukkan data ke antrean.
* `bool pop(T& outItem, uint32_t waitMs = 0)`: Mengambil data terdepan dari antrean.
* `bool peek(T& outItem, uint32_t waitMs = 0) const`: Melihat data terdepan tanpa mengeluarkannya.
* `size_t count() const`: Menghitung total data di dalam antrean.
* `bool isEmpty() const` / `bool isFull() const`: Status kapasitas antrean.
* `void clear()`: Mengosongkan seluruh antrean.

---

## 📂 Penjelasan Contoh Sketsa (`examples/08_ESP32_Advanced`)

* **Lokasi Sketsa:** [`examples/08_ESP32_Advanced/08_ESP32_Advanced.ino`](../examples/08_ESP32_Advanced/08_ESP32_Advanced.ino)
* **Platform Target:** **Khusus ESP32**.
* **Fokus Pembelajaran:**
  1. Cara mendelegasikan tugas intensif ke Core 0 menggunakan `IskakINO_TaskCore`.
  2. Mengirim data hasil komputasi ke Core 1 menggunakan `IskakINO_Queue`.
  3. Sinkronisasi thread-safe resource bersama.
  4. Sinergi background tasking dengan terminal Bluetooth Low Energy (BLE NUS) dan kamera.
