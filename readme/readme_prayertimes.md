# 🕌 Modul `IskakINO_PrayerTimes` (Universal Prayer Times Engine)

Modul **`IskakINO_PrayerTimes`** menyediakan kalkulasi waktu sholat astronomis presisi tinggi, konversi kalender Hijriah, dan penentuan arah kiblat kompas secara 100% offline tanpa internet untuk platform **Universal (Arduino AVR, ESP8266, ESP32)**.

---

## 🌟 Fitur Utama
* **7 Jadwal Sholat Lengkap:** Imsak, Subuh (Fajr), Syuruq (Terbit), Dhuha, Dzuhur (Zuhr), Ashar (Asr), Maghrib, Isya (Isha), serta Tengah Malam (Midnight).
* **Standar Resmi Kemenag RI:** Preset default Indonesia (Subuh $-20^\circ$, Isya $-18^\circ$, *Ikhtiyat* $+2$ menit).
* **Standar Internasional:** Mendukung MWL, Egypt, Makkah, ISNA, Karachi, dan Custom.
* **Kalender Hijriah:** Konversi tanggal Masehi ke Hijriah offline (*Muharram* s/d *Dzulhijjah*).
* **Kompas Arah Kiblat:** Menghitung sudut derajat kiblat ke Ka'bah berdasarkan koordinat pengguna.
* **Helper Jam Digital Masjid (JWS):** `getNextPrayer()`, `getTimeRemaining()`, `isPrayerTimeNow()`.

---

## 💻 Contoh Penggunaan Singkat

```cpp
#include <IskakINO.h>

IskakINO_PrayerTimes pt;

void setup() {
    Serial.begin(115200);

    // Lokasi: Jakarta (Lintang, Bujur, Timezone, Elevasi)
    pt.setLocation(-6.2088, 106.8456, 7.0, 25);
    pt.setMethod(IskakPrayerMethod::KEMENAG);
    pt.setIkhtiyat(2); // +2 menit pengaman

    pt.compute(2026, 8, 30);

    Serial.println("Subuh   : " + pt.getFormattedTime(IskakPrayer::FAJR));
    Serial.println("Dzuhur  : " + pt.getFormattedTime(IskakPrayer::DHUHR));
    Serial.println("Ashar   : " + pt.getFormattedTime(IskakPrayer::ASR));
    Serial.println("Maghrib : " + pt.getFormattedTime(IskakPrayer::MAGHRIB));
    Serial.println("Isya    : " + pt.getFormattedTime(IskakPrayer::ISHA));

    // Arah Kiblat & Hijriah
    Serial.printf("Arah Kiblat: %.1f°\n", pt.getQiblaDirection());
    IskakHijriDate h = pt.getHijriDate(2026, 8, 30);
    Serial.println("Hijriah: " + h.toString());
}

void loop() {}
```
