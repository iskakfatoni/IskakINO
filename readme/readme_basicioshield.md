# 🛡️ Modul: IskakINO_BasicIOShield

Driver terpadu untuk modul pembelajaran **EMS Basic I/O Shield** (diproduksi oleh Innovative Electronics - Training Division) khusus untuk mikrokontroler berbasis **Arduino AVR** (Arduino Uno, Nano, Mega, Duemilanove, dll).

---

## 🛠️ Fitur & Spesifikasi Hardware

* 💡 **4x Output LED Digital:** LED Merah (*Red* / D9), Kuning (*Yellow* / D8), Biru (*Blue* / D7), dan Hijau (*Green* / D6).
* 🔘 **2x Push Button Input Digital:** Button 1 (D2) & Button 2 (D4).
* 🎛️ **1x Potensiometer Input Analog:** Pembacaan ADC tegangan putar (Pin A0, rentang 0 s/d 1023).
* 🔢 **Dual-Digit 7-Segment Display:** Peragaan angka multiplexing 2-digit *non-blocking* (Pin A2 & A3 untuk selektor transistor digit, Pin 6-13 untuk segmen A..DP).
* ⚡ **10-Bit I2C Digital-to-Analog Converter (DAC):** Output tegangan analog presisi via IC **AD5612** (Alamat I2C `0x0E`, Pin SDA A4 & SCL A5).
* 🔊 **Buzzer Audio Onboard:** Audio beeper aktif pada Pin D3 untuk nada feedback & alarm.
* 📡 **Sensor Jarak & Rintangan Infrared (IR):**
  - **IR Transmitter (LED Infra Merah):** Pin D5.
  - **IR Receiver (Fototransistor / Fotodioda):** Pin A1 (Deteksi pantulan objek).

---

## 📌 Pemetaan Pinout Hardware (Pin Mapping)

| Komponen Hardware | Pin Arduino | Fungsi & Arah Data |
|---|---|---|
| **Potensiometer** | `A0` | Input Analog ADC (0 – 1023) |
| **Receiver Infrared (Fotodioda)** | `A1` | Input Detektor Pantulan Objek / Cahaya IR |
| **Button 1** | `D2` | Input Digital (Aktif `HIGH`) |
| **Buzzer Onboard** | `D3` | Output Audio Feedback / Alarm (`HIGH`/`LOW`) |
| **Button 2** | `D4` | Input Digital (Aktif `HIGH`) |
| **Transmitter Infrared (LED IR)** | `D5` | Output Emitor Sinyal Infra Merah (`HIGH`/`LOW`) |
| **LED Hijau (*Green*)** | `D6` | Output Digital (`HIGH`/`LOW`) |
| **LED Biru (*Blue*)** | `D7` | Output Digital (`HIGH`/`LOW`) |
| **LED Kuning (*Yellow*)** | `D8` | Output Digital (`HIGH`/`LOW`) |
| **LED Merah (*Red*)** | `D9` | Output Digital (`HIGH`/`LOW`) |
| **7-Segment Segmen A..DP** | `D6` s/d `D13` | Jalur Bus Segmen A, B, C, D, E, F, G, DP |
| **7-Segment Transistor Digit 1** | `A2` | Selektor Digit Satuan / Multiplexer |
| **7-Segment Transistor Digit 2** | `A3` | Selektor Digit Puluhan / Multiplexer |
| **I2C DAC (IC AD5612)** | `SDA (A4)`, `SCL (A5)` | Antarmuka I2C DAC (Alamat `0x0E`) |

---

## ⚠️ Catatan Penting Arsitektur Hardware (Shared Bus D6 – D9)
Pada papan EMS Basic I/O Shield, **Pin D6, D7, D8, dan D9 terhubung paralel** antara 4 LED dengan 4 Segmen Pertama 7-Segment:
* `D6` = LED Hijau & Segmen A
* `D7` = LED Biru & Segmen B
* `D8` = LED Kuning & Segmen C
* `D9` = LED Merah & Segmen D

> [!WARNING]
> Jangan memanggil fungsi kendali LED (`RedOff()`, `GreenOff()`, dsb.) di dalam `loop()` saat 7-segment sedang aktif. Penulisan ke pin LED akan menimpa sinyal multiplexing segmen A–D sehingga angka 7-segment tampak rusak/kacau.
> Untuk menguji LED, nonaktifkan 7-segment sementara dengan `shield.clearDisplay()`, lalu aktifkan kembali dengan `shield.setDisplay()`.

---

## 💻 Contoh Penggunaan Singkat

```cpp
#include <IskakINO.h>

IskakINO_BasicIOShield shield;

void setup() {
    // Inisialisasi seluruh pin, komunikasi I2C, buzzer, dan IR
    shield.begin();

    // Nada pembuka
    shield.Beep(50);

    // Atur angka yang ingin ditampilkan (0 - 99) secara non-blocking
    shield.setDisplay(42);
}

void loop() {
    // Panggil update() di setiap loop untuk me-refresh 7-segment
    shield.update();

    // Baca potensiometer dan kirim ke output DAC
    uint16_t pot = shield.ReadPotentiometer();
    shield.WriteDAC(pot);

    // Periksa rintangan objek di depan sensor IR
    if (shield.IsIRObjectDetected()) {
        shield.BuzzerOn();
    } else {
        shield.BuzzerOff();
    }
}
```

---

## 📖 Referensi API

### Inisialisasi & Input
* `void begin()`: Mengonfigurasi `pinMode` seluruh LED, tombol, buzzer, IR, 7-segment, dan `Wire.begin()`.
* `uint16_t ReadPotentiometer()`: Membaca nilai ADC potensiometer (Pin A0, rentang 0 - 1023).
* `bool Button1State()`: Membaca status Button 1 (`HIGH` saat ditekan).
* `bool Button2State()`: Membaca status Button 2 (`HIGH` saat ditekan).

### Audio Buzzer
* `void BuzzerOn()` / `void BuzzerOff()`: Menyalakan / mematikan suara buzzer (Pin D3).
* `void Beep(uint16_t durationMs = 50)`: Membunyikan nada beep singkat dengan durasi tertentu dalam milidetik.

### Sensor Infrared (IR)
* `void IROn()` / `void IROff()`: Mengaktifkan / mematikan pemancar LED Infrared (Pin D5).
* `bool ReadIRReceiver()`: Membaca logika sensor fototransistor penerima (Pin A1).
* `bool IsIRObjectDetected()`: Menyalakan pemancar IR sesaat dan mendeteksi apakah ada halangan / objek pantulan di depan sensor.

### Kontrol LED
* `void RedOn()` / `void RedOff()`: Menyalakan / mematikan LED Merah (Pin D9).
* `void GreenOn()` / `void GreenOff()`: Menyalakan / mematikan LED Hijau (Pin D6).
* `void BlueOn()` / `void BlueOff()`: Menyalakan / mematikan LED Biru (Pin D7).
* `void YellowOn()` / `void YellowOff()`: Menyalakan / mematikan LED Kuning (Pin D8).

### 7-Segment Multiplexing
* `void setDisplay(uint8_t number)`: Menentukan angka 2-digit (0 s/d 99) untuk display non-blocking.
* `void update()`: Me-refresh pergantian transistor digit multiplexing tanpa fungsi `delay()`.
* `void clearDisplay()`: Mematikan seluruh segmen dan display 7-segment.
* `bool isDisplayEnabled() const`: Mengembalikan status apakah display 7-segment sedang aktif.
* `uint8_t getDisplay() const`: Mengambil nilai angka yang sedang aktif ditampilkan.
* `void setRefreshInterval(uint16_t intervalMicros = 3000)`: Mengatur durasi multiplexing antar-digit (default: 3 ms).
* `void PrintSevenSegment(uint8_t number, uint8_t times = 10, uint8_t delayTime = 5)`: Menampilkan angka dengan loop blocking (*legacy*).

### Output Analog I2C DAC
* `bool WriteDAC(uint16_t value)`: Mengirimkan data digital 10-bit (0 s/d 1023) ke IC DAC AD5612. Mengembalikan `true` jika komunikasi I2C berhasil.

---

## 📂 Penjelasan Contoh Sketsa (`examples/02_Basic_IO_Actuators`)

* **Lokasi Sketsa:** [`examples/02_Basic_IO_Actuators/02_Basic_IO_Actuators.ino`](../examples/02_Basic_IO_Actuators/02_Basic_IO_Actuators.ino)
* **Platform Target:** **Khusus Arduino AVR** (Arduino Uno, Nano, Mega, Duemilanove, dll) & Universal.
* **Fokus Pembelajaran:**
  1. Menjalankan inisialisasi shield dengan `shield.begin()`.
  2. Peragaan 7-segment 2-digit asinkron dan tombol/LED/buzzer terpadu.
  3. Integrasi harmonis antara tombol fisik, aktuator relay pintar, dan audio buzzer non-blocking.
