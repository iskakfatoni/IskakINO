/*
 * 09_SmartSchoolBell.ino
 * IskakINO Framework — Smart School Bell System (ESP32)
 *
 * Menggabungkan seluruh 6 modul IskakINO:
 *   - ArduFast   : FastPin I/O & Non-Blocking Scheduler
 *   - Storage    : Flash non-volatile schedule memory
 *   - LCD        : LiquidCrystal_I2C display driver
 *   - SmartVoice : DFPlayer Mini MP3 controller
 *   - WifiPortal : Web configuration portal & HTTP server
 *   - FastNTP    : SNTP clock synchronization & day tracker
 */

#include <IskakINO.h>
#include <WiFiUdp.h>
#include "BellWebPage.h"

#if !defined(ARDUINO_ARCH_ESP32) && !defined(ESP32) && !defined(ISKAKINO_PLATFORM_ESP32)
  #error "Sketch ini dirancang khusus untuk board ESP32 (menggunakan hardware UART Serial2, WifiPortal & FastNTP)."
#endif

#if defined(SOC_UART_NUM) && (SOC_UART_NUM < 3)
  #define VOICE_SERIAL Serial1
#else
  #define VOICE_SERIAL Serial2
#endif

// --- Pinout Hardware ---
#define PIN_RELAY_AMPLI   18
#define PIN_BUTTON_BELL   19
#define PIN_DFPLAYER_BUSY 4

// --- Objek Modul IskakINO ---
IskakINO_ArduFast   fast;
LiquidCrystal_I2C   lcd(16, 2);
IskakINO_SmartVoice voice;
IskakINO_WifiPortal portal;
WiFiUDP             ntpUdp;
IskakINO_FastNTP    ntp(ntpUdp, "pool.ntp.org");
IskakINO_RTC        rtc;

bool rtcAvailable = false;
String timeSourceStr = "Inisialisasi...";

// --- Profil Jadwal ---
enum BellProfile : uint8_t {
    PROFILE_AUTO     = 0,
    PROFILE_REGULER  = 1,
    PROFILE_JUMAT    = 2,
    PROFILE_UJIAN    = 3,
    PROFILE_RAMADHAN = 4,
    PROFILE_LIBUR    = 5
};

const char* profileNames[] = {
    "Otomatis", "Reguler", "Khusus Jumat", "Ujian", "Ramadhan", "Libur"
};

// --- Struktur Data Jadwal ---
struct BellSchedule {
    uint8_t hour;
    uint8_t minute;
    uint8_t profileMask;
    uint8_t days;
    uint8_t track;
    bool    enabled;
    char    label[16];
};

#define MAX_BELLS 16

struct BellConfig {
    uint8_t      activeProfile;
    uint8_t      count;
    uint8_t      volume;
    BellSchedule bells[MAX_BELLS];
};

BellConfig bellConfig;
int configStorageAddr;
int epochStorageAddr;

// --- Task Scheduler ID ---
#define TASK_CHECK_SCHEDULE 0
#define TASK_REFRESH_LCD    1

// --- State Machine Bel & Amplifier ---
enum BellState {
    BELL_IDLE,
    BELL_PRE_AMP,
    BELL_PLAYING,
    BELL_POST_AMP
};

BellState bellState = BELL_IDLE;
uint32_t stateTimer = 0;
uint8_t currentPlayTrack = 1;
int lastTriggeredMinute = -1;

#define DAYS_WEEKDAY 0x3E // Senin s/d Jumat
#define DAYS_SAT     0x7E // Senin s/d Sabtu
#define DAYS_ALL     0x7F // Setiap Hari

#define MASK_REGULER  (1 << 1)
#define MASK_JUMAT    (1 << 2)
#define MASK_UJIAN    (1 << 3)
#define MASK_RAMADHAN (1 << 4)

uint8_t getEffectiveProfile(int currentDay) {
    if (bellConfig.activeProfile != PROFILE_AUTO) {
        return bellConfig.activeProfile;
    }
    if (currentDay == 0) return PROFILE_LIBUR;
    if (currentDay == 5) return PROFILE_JUMAT;
    return PROFILE_REGULER;
}

void initDefaultSchedule() {
    bellConfig.activeProfile = PROFILE_AUTO;
    bellConfig.count = 8;
    bellConfig.volume = 25;

    // Profil Reguler
    bellConfig.bells[0] = {7, 0, MASK_REGULER, DAYS_WEEKDAY, 1, true, "Masuk Pagi"};
    bellConfig.bells[1] = {9, 45, MASK_REGULER, DAYS_WEEKDAY, 2, true, "Istirahat 1"};
    bellConfig.bells[2] = {10, 15, MASK_REGULER, DAYS_WEEKDAY, 3, true, "Masuk Kelas"};
    bellConfig.bells[3] = {14, 0, MASK_REGULER, DAYS_WEEKDAY, 4, true, "Pulang Sekolah"};

    // Profil Jumat
    bellConfig.bells[4] = {7, 0, MASK_JUMAT, (1 << 5), 1, true, "Masuk Jumat"};
    bellConfig.bells[5] = {11, 0, MASK_JUMAT, (1 << 5), 4, true, "Pulang Jumat"};

    // Profil Ujian
    bellConfig.bells[6] = {7, 30, MASK_UJIAN, DAYS_WEEKDAY, 1, true, "Ujian Sesi 1"};
    bellConfig.bells[7] = {11, 30, MASK_UJIAN, DAYS_WEEKDAY, 4, true, "Ujian Selesai"};

    IskakStorage.save(configStorageAddr, bellConfig);
}

void triggerBell(uint8_t trackNumber, const char* label) {
    if (bellState != BELL_IDLE) return;

    currentPlayTrack = trackNumber;
    bellState = BELL_PRE_AMP;
    stateTimer = millis();

    digitalWrite(PIN_RELAY_AMPLI, HIGH);

    lcd.clear();
    lcd.printCenter("BEL BERBUNYI!", 0);
    lcd.printCenter(label ? label : "Manual", 1);
}

String exportScheduleJson() {
    IskakJSONBuilder jb;
    jb.beginObject();
    jb.add("activeProfile", (long)bellConfig.activeProfile);
    jb.add("volume", (long)bellConfig.volume);
    jb.beginArray("schedules");
    uint8_t safeCount = (bellConfig.count <= MAX_BELLS) ? bellConfig.count : MAX_BELLS;
    for (uint8_t i = 0; i < safeCount; i++) {
        jb.beginObject();
        jb.add("id", (long)(i + 1));
        jb.add("hour", (long)bellConfig.bells[i].hour);
        jb.add("minute", (long)bellConfig.bells[i].minute);
        jb.add("label", bellConfig.bells[i].label);
        jb.add("profileMask", (long)bellConfig.bells[i].profileMask);
        jb.add("days", (long)bellConfig.bells[i].days);
        jb.add("track", (long)bellConfig.bells[i].track);
        jb.add("enabled", bellConfig.bells[i].enabled);
        jb.endObject();
    }
    jb.endArray();
    jb.endObject();
    return jb.toString();
}

void setupCustomWebRoutes() {
    IskakWebServer* server = portal.server();
    if (!server) return;

    // Sajikan Halaman Web Dashboard dari Flash Memory (PROGMEM)
    server->on("/bell", HTTP_GET, [server]() {
        server->send_P(200, "text/html", BELL_INDEX_HTML);
    });

    // API Endpoint: Ganti Mode Profil
    server->on("/bell/profile", HTTP_POST, [server]() {
        if (server->hasArg("profile")) {
            long prof = server->arg("profile").toInt();
            if (prof >= PROFILE_AUTO && prof <= PROFILE_LIBUR) {
                bellConfig.activeProfile = (uint8_t)prof;
                IskakStorage.save(configStorageAddr, bellConfig);
            }
        }
        server->send(200, "application/json", "{\"status\":\"ok\",\"activeProfile\":" + String(bellConfig.activeProfile) + "}");
    });

    // API Endpoint: Trigger Bel Manual (POST agar aman dari prefetch/CSRF GET)
    server->on("/bell/trigger", HTTP_POST, [server]() {
        uint8_t track = 1;
        if (server->hasArg("track")) {
            long t = server->arg("track").toInt();
            if (t >= 1 && t <= 255) track = (uint8_t)t;
        }
        triggerBell(track, "Web Trigger");
        server->send(200, "application/json", "{\"status\":\"triggered\",\"track\":" + String(track) + "}");
    });

    // API Endpoint: Ekspor Jadwal ke File JSON
    server->on("/bell/export_json", HTTP_GET, [server]() {
        server->sendHeader("Content-Disposition", "attachment; filename=jadwal_bel_sekolah.json");
        server->send(200, "application/json", exportScheduleJson());
    });

    // API Endpoint: Baca Data Jadwal JSON Realtime
    server->on("/bell/api/schedules", HTTP_GET, [server]() {
        server->send(200, "application/json", exportScheduleJson());
    });

    // API Endpoint: Impor Jadwal Format JSON (menggunakan IskakJSONReader tervalidasi)
    server->on("/bell/import_json", HTTP_POST, [server]() {
        if (server->hasArg("plain") || server->hasArg("data")) {
            String jsonPayload = server->hasArg("plain") ? server->arg("plain") : server->arg("data");
            IskakJSONReader root(jsonPayload);
            if (!root.isValid()) {
                server->send(400, "application/json", "{\"error\":\"Invalid JSON\"}");
                return;
            }
            size_t total = root.getArrayLength("schedules");
            uint8_t count = 0;
            for (size_t i = 0; i < total && count < MAX_BELLS; i++) {
                String itemJson = root.getArrayItem(i, "schedules");
                IskakJSONReader item(itemJson);
                if (!item.isValid()) continue;

                long h = item.getInt("hour", -1);
                long m = item.getInt("minute", -1);
                if (h < 0 || h > 23 || m < 0 || m > 59) continue;

                long trk = item.getInt("track", 1);
                if (trk < 1 || trk > 255) trk = 1;
                long dMask = item.getInt("days", DAYS_WEEKDAY);
                long pMask = item.getInt("profileMask", MASK_REGULER);
                bool en = item.getBool("enabled", true);
                String lbl = item.getString("label", "Jadwal");

                bellConfig.bells[count].hour = (uint8_t)h;
                bellConfig.bells[count].minute = (uint8_t)m;
                bellConfig.bells[count].track = (uint8_t)trk;
                bellConfig.bells[count].days = (uint8_t)(dMask & 0x7F);
                bellConfig.bells[count].profileMask = (uint8_t)(pMask & 0xFF);
                bellConfig.bells[count].enabled = en;
                strncpy(bellConfig.bells[count].label, lbl.c_str(), sizeof(bellConfig.bells[count].label) - 1);
                bellConfig.bells[count].label[sizeof(bellConfig.bells[count].label) - 1] = '\0';
                count++;
            }
            if (count > 0) {
                bellConfig.count = count;
                IskakStorage.save(configStorageAddr, bellConfig);
            }
            server->send(200, "application/json", "{\"status\":\"success\",\"count\":" + String(bellConfig.count) + "}");
            return;
        }
        server->send(400, "text/plain", "Bad Request");
    });
}

void onSyncSukses(uint32_t utcEpoch) {
    (void)utcEpoch;
    uint32_t toSave = ntp.getUtcEpoch();
    IskakStorage.save(epochStorageAddr, toSave);
}

void setup() {
    Serial.begin(115200);
    fast.begin(115200);
    VOICE_SERIAL.begin(9600);

    pinMode(PIN_RELAY_AMPLI, OUTPUT);
    digitalWrite(PIN_RELAY_AMPLI, LOW);
    pinMode(PIN_BUTTON_BELL, INPUT_PULLUP);
    pinMode(PIN_DFPLAYER_BUSY, INPUT);

    IskakStorage.begin("schoolbell");
    epochStorageAddr  = IskakStorage.reserve(sizeof(uint32_t));
    configStorageAddr = IskakStorage.reserve(sizeof(BellConfig));

    if (!IskakStorage.load(configStorageAddr, bellConfig) || bellConfig.count == 0) {
        initDefaultSchedule();
    }
    if (bellConfig.count > MAX_BELLS) bellConfig.count = MAX_BELLS;
    if (bellConfig.activeProfile > PROFILE_LIBUR) bellConfig.activeProfile = PROFILE_AUTO;

    lcd.begin();
    lcd.printCenter("IskakINO Bell", 0);
    lcd.printCenter("Inisialisasi...", 1);

    // Inisialisasi RTC DS3231 (Hardware Fallback saat Offline)
    rtcAvailable = rtc.begin();
    if (rtcAvailable) {
        Serial.printf("[IskakINO] RTC Terdeteksi: %s\n", rtc.chipName());
    }

    uint32_t savedEpoch;
    if (IskakStorage.load(epochStorageAddr, savedEpoch)) {
        ntp.setUtcEpoch(savedEpoch);
    }

    voice.begin(VOICE_SERIAL, PIN_DFPLAYER_BUSY);
    if (voice.isSDCardReady(500)) {
        voice.setVolume(bellConfig.volume);
    }

    portal.setBrandName("IskakINO School Bell");
    portal.setPortalTimeout(180);
    portal.beginAsync("IskakINO-SchoolBell");

    ntp.begin(25200, 0); // GMT+7 (WIB)
    ntp.onSync(onSyncSukses);
    ntp.setSyncInterval(3600000UL);

    // Sinergi Hybrid NTP -> RTC (Otomatis sinkronkan RTC hardware dari NTP)
    if (rtcAvailable) {
        rtc.syncWithNTP(ntp, 3600000UL);
    }

    setupCustomWebRoutes();

    lcd.clear();
    lcd.printCenter("Sistem Siap!", 0);
}

void loop() {
    portal.tick();
    ntp.update();
    if (rtcAvailable) rtc.tick();
    lcd.update();

    // 1. State Machine Pengendali Relay & Audio (Non-Blocking)
    switch (bellState) {
        case BELL_PRE_AMP:
            if (millis() - stateTimer >= 2000) {
                voice.playTrack(currentPlayTrack);
                bellState = BELL_PLAYING;
                stateTimer = millis();
            }
            break;

        case BELL_PLAYING:
            if (millis() - stateTimer >= 3000) {
                if (!voice.isPlaying(PIN_DFPLAYER_BUSY)) {
                    bellState = BELL_POST_AMP;
                    stateTimer = millis();
                }
            }
            break;

        case BELL_POST_AMP:
            if (millis() - stateTimer >= 1000) {
                digitalWrite(PIN_RELAY_AMPLI, LOW);
                bellState = BELL_IDLE;
                lcd.clear();
            }
            break;

        case BELL_IDLE:
        default:
            break;
    }

    // Resolusi Waktu Hybrid (Prioritaskan NTP online, Fallback ke RTC hardware saat offline)
    bool timeValid = false;
    int currentHour = 0, currentMinute = 0, currentSecond = 0, currentDay = 0;
    String formattedTime = "";

    if (ntp.isTimeSet()) {
        currentHour   = ntp.getHours();
        currentMinute = ntp.getMinutes();
        currentSecond = ntp.getSeconds();
        currentDay    = ntp.getDayOfWeek();
        formattedTime = ntp.getFormattedTime();
        timeSourceStr = "NTP (Online)";
        timeValid = true;
    } else if (rtcAvailable && rtc.isRunning()) {
        IskakDateTime dt = rtc.now();
        currentHour   = dt.hour;
        currentMinute = dt.minute;
        currentSecond = dt.second;
        currentDay    = dt.dayOfWeek - 1; // Konversi ke 0=Minggu, 1=Senin, ...
        formattedTime = dt.getTimeString(true);
        timeSourceStr = String(rtc.chipName()) + " (Offline)";
        timeValid = true;
    }

    // 2. Evaluasi Jadwal Bel Sesuai Profil Aktif
    if (fast.every(1000, TASK_CHECK_SCHEDULE)) {
        if (timeValid) {
            uint8_t effProfile = getEffectiveProfile(currentDay);

            if (effProfile != PROFILE_LIBUR && currentSecond == 0 && currentMinute != lastTriggeredMinute) {
                uint8_t profMask = (1 << effProfile);

                for (uint8_t i = 0; i < bellConfig.count; i++) {
                    if (bellConfig.bells[i].enabled) {
                        bool profMatches = (bellConfig.bells[i].profileMask & profMask) != 0;
                        bool dayMatches  = (bellConfig.bells[i].days & (1 << currentDay)) != 0;

                        if (profMatches && dayMatches &&
                            bellConfig.bells[i].hour == currentHour &&
                            bellConfig.bells[i].minute == currentMinute) {

                            lastTriggeredMinute = currentMinute;
                            triggerBell(bellConfig.bells[i].track, bellConfig.bells[i].label);
                            break;
                        }
                    }
                }
            }

            if (currentSecond != 0) {
                lastTriggeredMinute = -1;
            }
        }
    }

    // 3. Refresh LCD Tampilan Jam & Info Jadwal Terdekat
    if (bellState == BELL_IDLE && fast.every(1000, TASK_REFRESH_LCD)) {
        int curDay = currentDay;
        uint8_t effProfile = getEffectiveProfile(curDay);

        lcd.setCursor(0, 0);
        if (!timeValid) {
            if (!portal.isConnected()) {
                lcd.print(portal.state() == IskakPortalState::PORTAL ? F("Setup: 192.168.4.1") : F("Menyambung WiFi..."));
            } else {
                lcd.print(F("Sync Waktu NTP.."));
            }
        } else {
            String tag = (timeSourceStr.indexOf("NTP") >= 0) ? "N" : "R";
            uint8_t safeProf = (effProfile <= PROFILE_LIBUR) ? effProfile : PROFILE_REGULER;
            String header = String(profileNames[safeProf]).substring(0, 3) + " " + formattedTime + " [" + tag + "]";
            lcd.print(header);
            lcd.print(F("    "));
        }

        lcd.setCursor(0, 1);
        if (timeValid && effProfile != PROFILE_LIBUR) {
            int curH = currentHour;
            int curM = currentMinute;
            int nextIdx = -1;
            int minDiff = 99999;
            uint8_t profMask = (1 << effProfile);

            for (uint8_t i = 0; i < bellConfig.count; i++) {
                if (bellConfig.bells[i].enabled &&
                   (bellConfig.bells[i].profileMask & profMask) &&
                   (bellConfig.bells[i].days & (1 << curDay))) {

                    int diff = (bellConfig.bells[i].hour * 60 + bellConfig.bells[i].minute) - (curH * 60 + curM);
                    if (diff > 0 && diff < minDiff) {
                        minDiff = diff;
                        nextIdx = i;
                    }
                }
            }

            if (nextIdx != -1) {
                char nextBuf[17];
                snprintf(nextBuf, sizeof(nextBuf), "> %02d:%02d %s",
                         bellConfig.bells[nextIdx].hour,
                         bellConfig.bells[nextIdx].minute,
                         bellConfig.bells[nextIdx].label);
                lcd.print(nextBuf);
            } else {
                lcd.print(F("Jadwal Selesai  "));
            }
        } else if (timeValid && effProfile == PROFILE_LIBUR) {
            lcd.print(F("Mode Libur / Off"));
        } else {
            lcd.print(F("IskakINO SmartBell"));
        }
    }

    // 4. Tombol Fisik Manual Bel
    static bool lastBtnState = HIGH;
    bool btnState = digitalRead(PIN_BUTTON_BELL);
    if (btnState == LOW && lastBtnState == HIGH) {
        triggerBell(1, "Tombol Manual");
    }
    lastBtnState = btnState;
}
