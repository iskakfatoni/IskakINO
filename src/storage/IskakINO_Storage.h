/*
 * src/storage/IskakINO_Storage.h
 * Hybrid & Advanced Storage Engine (EEPROM, LittleFS, Preferences)
 *
 * PILOT REFACTOR #3 — bagian dari penggabungan ekosistem IskakINO (setelah
 * ArduFast & WifiPortal). Signature semua fungsi PUBLIK di bawah TIDAK
 * BERUBAH dari v1.1.0 standalone. Yang berubah cuma internal:
 *   - Memakai ISKAKINO_HAS_PREFS (ESP32) / ISKAKINO_HAS_LITTLEFS (ESP8266) /
 *     ISKAKINO_HAS_EEPROM (AVR) dari core/IskakINO_Platform.h.
 *   - `enum class IskakStorageResult` lokal digantikan alias dari
 *     core/IskakINO_Result.h (`IskakINO_Result` + typedef IskakStorageResult).
 *     Urutan & nilai numerik tiap kode SAMA PERSIS (OK=0, NOT_FOUND=1,
 *     CRC_MISMATCH=2, OUT_OF_BOUNDS=3, WRITE_FAILED=4, VERSION_MISMATCH=5).
 *   - _printDebug() lokal digantikan IskakINO_Logger (_logger), pola sama
 *     seperti ArduFast & WifiPortal.
 *
 * v1.1.0 - Penambahan fitur besar (backward-compatible dengan v1.0.x):
 *   - reserve()            : auto-allocator alamat slot
 *   - exists() / remove()  : cek & hapus satu slot tanpa load penuh
 *   - lastError()          : status detail (IskakStorageResult) selain bool
 *   - onCorrupt() / onVersionMismatch() : callback untuk data korup & migrasi skema
 *   - saveString()/loadString() : dukungan Arduino String (panjang variabel, aman)
 *   - beginLog()/addLog()/readLog()/logCount()/clearLog() : mode ring-buffer/log
 *   - beginEncrypted()     : enkripsi ringan XOR-stream opsional
 *   - static_assert menolak tipe non trivially-copyable di save()/load()
 *
 * v1.0.1 - Bug fixes (lihat CHANGELOG.md)
 * v1.0.0 - Rilis awal
 */

#ifndef ISKAKINO_STORAGE_H
#define ISKAKINO_STORAGE_H

#include <Arduino.h>
#include <limits.h>

// PENTING: <type_traits> TIDAK tersedia di avr-gcc lama yang dipakai core
// arduino:avr (terkonfirmasi gagal compile di CI sungguhan, lihat
// CHANGELOG.md). Diganti dengan builtin compiler GCC (__has_trivial_copy /
// __has_trivial_destructor) yang TIDAK butuh header apa pun -- tersedia di
// semua toolchain berbasis GCC (avr-gcc, xtensa-esp32-elf-gcc, dst.) tanpa
// kecuali. Hasilnya semantically setara dengan std::is_trivially_copyable
// untuk kebutuhan static_assert di bawah (menolak tipe dengan
// constructor/destructor non-trivial, mis. yang mengandung String/pointer
// dgn ownership).
#define ISKAKINO_IS_TRIVIALLY_COPYABLE(T) (__has_trivial_copy(T) && __has_trivial_destructor(T))

#include "core/IskakINO_Platform.h"
#include "core/IskakINO_Result.h"
#include "core/IskakINO_Logger.h"
#include "core/IskakINO_Version.h"
#include "../crypto/IskakINO_Crypto.h"

#if defined(ISKAKINO_HAS_PREFS)
  #include <Preferences.h>
#elif defined(ISKAKINO_HAS_LITTLEFS)
  #include <LittleFS.h>
#else
  #include <EEPROM.h>
#endif

#define ISKAK_STORAGE_MAGIC 0x49
#define ISKAK_STORAGE_VERSION 0x03

class IskakINO_Storage {
  private:
    IskakINO_Logger _logger;
    const char* _namespace = "iskak_store";
    int _nextAddress = 0;
    IskakStorageResult _lastError = IskakStorageResult::OK;

    // --- Enkripsi slot opsional (ChaCha20 + HMAC-SHA256 via pointer agar zero-overhead saat nonaktif) ---
    typedef void (*CryptFn)(const uint8_t key[32], int address, uint8_t* buf, size_t len);
    typedef uint32_t (*MacFn)(const uint8_t key[32], int address, uint8_t magic, uint8_t version, const uint8_t* data, size_t len);

    uint8_t _encKey[32] = {0};
    size_t _encKeyLen = 0;
    bool _encrypted = false;
    CryptFn _cryptFn = nullptr;
    MacFn   _macFn   = nullptr;

    // --- Callback opsional ---
    void (*_onCorruptCb)(int address) = nullptr;
    bool (*_onVersionMismatchCb)(uint8_t storedVersion, uint8_t currentVersion) = nullptr;

    // --- Mode log (ring buffer) ---
    int _logMetaAddr = -1;
    int _logDataBaseAddr = -1;
    uint16_t _logMaxEntries = 0;

    #if defined(ISKAKINO_HAS_PREFS)
      Preferences _prefs;
    #endif

    struct DataWrapper {
      uint8_t magic;
      uint8_t version;
      uint32_t crc;
    };

    struct LogMeta {
      uint16_t writeIndex;
      uint16_t count;
    };

    uint32_t _calculateCRC32(const uint8_t *data, size_t length) {
      uint32_t crc = 0xFFFFFFFF;
      for (size_t i = 0; i < length; i++) {
        crc ^= data[i];
        for (uint8_t j = 0; j < 8; j++) {
          if (crc & 1) crc = (crc >> 1) ^ 0xEDB88320;
          else crc >>= 1;
        }
      }
      return ~crc;
    }

    static void _chachaSlotCrypt(const uint8_t key[32], int address, uint8_t* buffer, size_t len) {
      uint8_t nonce[IskakINO_Crypto::CHACHA_NONCE_SIZE] = { 'I','S','K','A','K','S','T','R', 0,0,0,0 };
      IskakINO_BitUtils::writeBE32(nonce + 8, (uint32_t)address);
      IskakINO_Crypto::chacha20Xor(key, nonce, 1, buffer, buffer, len);
      IskakINO_Crypto::secureZero(nonce, sizeof(nonce));
    }

    static uint32_t _hmacSlotMac(const uint8_t key[32], int address, uint8_t magic, uint8_t version, const uint8_t* data, size_t length) {
      uint8_t headerPart[6];
      IskakINO_BitUtils::writeBE32(headerPart, (uint32_t)address);
      headerPart[4] = magic;
      headerPart[5] = version;

      uint8_t normKey[IskakINO_SHA256::BLOCK_SIZE];
      memset(normKey, 0, sizeof(normKey));
      memcpy(normKey, key, 32);

      uint8_t ipad[IskakINO_SHA256::BLOCK_SIZE];
      uint8_t opad[IskakINO_SHA256::BLOCK_SIZE];
      for (size_t i = 0; i < sizeof(normKey); i++) {
        ipad[i] = normKey[i] ^ 0x36;
        opad[i] = normKey[i] ^ 0x5C;
      }

      uint8_t inner[IskakINO_SHA256::DIGEST_SIZE];
      IskakINO_SHA256 ctx;
      ctx.begin();
      ctx.update(ipad, sizeof(ipad));
      ctx.update(headerPart, sizeof(headerPart));
      if (data && length > 0) ctx.update(data, length);
      ctx.finish(inner);

      uint8_t mac[IskakINO_SHA256::DIGEST_SIZE];
      ctx.begin();
      ctx.update(opad, sizeof(opad));
      ctx.update(inner, sizeof(inner));
      ctx.finish(mac);

      uint32_t tag32 = IskakINO_BitUtils::readBE32(mac);
      IskakINO_Crypto::secureZero(normKey, sizeof(normKey));
      IskakINO_Crypto::secureZero(ipad, sizeof(ipad));
      IskakINO_Crypto::secureZero(opad, sizeof(opad));
      IskakINO_Crypto::secureZero(inner, sizeof(inner));
      IskakINO_Crypto::secureZero(mac, sizeof(mac));
      return tag32;
    }

    uint32_t _calculateKeyedMAC(int address, uint8_t magic, uint8_t version, const uint8_t* data, size_t length) {
      if (_macFn) return _macFn(_encKey, address, magic, version, data, length);
      return _calculateCRC32(data, length);
    }

    // Wrapper tipis ke _logger supaya SEMUA call site _printDebug(F(...))
    // yang sudah ada di bawah tidak perlu diubah satu-satu. Tag "[IskakStorage]"
    // dipertahankan di sini (bukan "[LOG]" generik milik Logger) supaya teks
    // yang tampil di Serial persis sama seperti v1.1.0 lama.
    void _printDebug(const __FlashStringHelper* msg) {
      if (!_logger.isDebug()) return;
      Serial.print(F("[IskakStorage] "));
      Serial.println(msg);
    }

    void _streamCrypt(int address, uint8_t* buffer, size_t len) {
      if (!_encrypted || _encKeyLen == 0 || !_cryptFn) return;
      _cryptFn(_encKey, address, buffer, len);
    }

    static bool _isStorageSlotFile(const String& rawName) {
      String name = rawName;
      if (name.startsWith("/")) name = name.substring(1);
      if (!name.startsWith("s") || !name.endsWith(".bin")) return false;
      if (name.length() <= 5) return false;
      for (unsigned int i = 1; i < name.length() - 4; i++) {
        if (name[i] < '0' || name[i] > '9') return false;
      }
      return true;
    }

    // Menulis satu slot (header + data mentah berukuran dataLen) ke storage aktif.
    bool _writeSlot(int address, const uint8_t* data, size_t dataLen) {
      if (address < 0 || !data || dataLen > (size_t)0xFFFF || dataLen > (((size_t)-1) - sizeof(DataWrapper))) {
        _lastError = IskakStorageResult::OUT_OF_BOUNDS;
        return false;
      }

      DataWrapper header;
      memset(&header, 0, sizeof(header));
      header.magic = ISKAK_STORAGE_MAGIC;
      header.version = ISKAK_STORAGE_VERSION;
      header.crc = _encrypted
        ? _calculateKeyedMAC(address, header.magic, header.version, data, dataLen)
        : _calculateCRC32(data, dataLen);

      size_t totalLen = sizeof(DataWrapper) + dataLen;
      uint8_t* buffer = new uint8_t[totalLen];
      if (!buffer) {
        _lastError = IskakStorageResult::WRITE_FAILED;
        return false;
      }
      memcpy(buffer, &header, sizeof(DataWrapper));
      memcpy(buffer + sizeof(DataWrapper), data, dataLen);
      _streamCrypt(address, buffer, totalLen);

      bool ok = false;

      #if defined(ISKAKINO_HAS_PREFS)
        char key[15]; sprintf(key, "a%d", address);
        size_t written = _prefs.putBytes(key, buffer, totalLen);
        ok = (written == totalLen);
        _lastError = ok ? IskakStorageResult::OK : IskakStorageResult::WRITE_FAILED;

      #elif defined(ISKAKINO_HAS_LITTLEFS)
        char path[20]; sprintf(path, "/s%d.bin", address);
        File f = LittleFS.open(path, "w");
        if (!f) {
          _lastError = IskakStorageResult::WRITE_FAILED;
          delete[] buffer;
          return false;
        }
        size_t written = f.write(buffer, totalLen);
        f.close();
        ok = (written == totalLen);
        _lastError = ok ? IskakStorageResult::OK : IskakStorageResult::WRITE_FAILED;

      #else
        if ((size_t)address > (size_t)EEPROM.length() || totalLen > (size_t)EEPROM.length() - (size_t)address) {
          _lastError = IskakStorageResult::OUT_OF_BOUNDS;
          _printDebug(F("AVR: Address out of EEPROM bounds."));
          IskakINO_Crypto::secureZero(buffer, totalLen);
          delete[] buffer;
          return false;
        }
        bool changed = false;
        for (size_t i = 0; i < totalLen; i++) {
          if (EEPROM.read(address + i) != buffer[i]) { changed = true; break; }
        }
        if (changed) {
          for (size_t i = 0; i < totalLen; i++) EEPROM.write(address + i, buffer[i]);
          _printDebug(F("AVR: EEPROM Updated."));
        } else {
          _printDebug(F("AVR: Skipped (No Change)."));
        }
        ok = true;
        _lastError = IskakStorageResult::OK;
      #endif

      IskakINO_Crypto::secureZero(buffer, totalLen);
      delete[] buffer;
      return ok;
    }

    // Membaca satu slot dari storage aktif ke buffer outData (harus berukuran dataLen).
    bool _readSlot(int address, uint8_t* outData, size_t dataLen) {
      if (address < 0 || !outData || dataLen > (size_t)0xFFFF || dataLen > (((size_t)-1) - sizeof(DataWrapper))) {
        _lastError = IskakStorageResult::OUT_OF_BOUNDS;
        return false;
      }

      size_t totalLen = sizeof(DataWrapper) + dataLen;
      uint8_t* buffer = new uint8_t[totalLen];
      if (!buffer) {
        _lastError = IskakStorageResult::WRITE_FAILED;
        return false;
      }
      bool readOk = true;

      #if defined(ISKAKINO_HAS_PREFS)
        char key[15]; sprintf(key, "a%d", address);
        if (_prefs.getBytes(key, buffer, totalLen) != totalLen) readOk = false;

      #elif defined(ISKAKINO_HAS_LITTLEFS)
        char path[20]; sprintf(path, "/s%d.bin", address);
        if (!LittleFS.exists(path)) {
          readOk = false;
        } else {
          File f = LittleFS.open(path, "r");
          if (!f) {
            readOk = false;
          } else {
            size_t r = f.read(buffer, totalLen);
            f.close();
            if (r != totalLen) readOk = false;
          }
        }

      #else
        if ((size_t)address > (size_t)EEPROM.length() || totalLen > (size_t)EEPROM.length() - (size_t)address) {
          _lastError = IskakStorageResult::OUT_OF_BOUNDS;
          IskakINO_Crypto::secureZero(buffer, totalLen);
          delete[] buffer;
          return false;
        }
        for (size_t i = 0; i < totalLen; i++) buffer[i] = EEPROM.read(address + i);
      #endif

      if (!readOk) {
        _lastError = IskakStorageResult::NOT_FOUND;
        IskakINO_Crypto::secureZero(buffer, totalLen);
        delete[] buffer;
        return false;
      }

      _streamCrypt(address, buffer, totalLen);

      DataWrapper header;
      memcpy(&header, buffer, sizeof(DataWrapper));
      if (header.magic != ISKAK_STORAGE_MAGIC) {
        _lastError = IskakStorageResult::NOT_FOUND;
        IskakINO_Crypto::secureZero(buffer, totalLen);
        delete[] buffer;
        return false;
      }

      if (header.version != ISKAK_STORAGE_VERSION) {
        bool accept = true;
        if (_onVersionMismatchCb) accept = _onVersionMismatchCb(header.version, ISKAK_STORAGE_VERSION);
        if (!accept) {
          _lastError = IskakStorageResult::VERSION_MISMATCH;
          IskakINO_Crypto::secureZero(buffer, totalLen);
          delete[] buffer;
          return false;
        }
        _printDebug(F("Versi data berbeda, diterima via callback migrasi."));
      }

      memcpy(outData, buffer + sizeof(DataWrapper), dataLen);
      uint32_t expectedAuth = _encrypted
        ? _calculateKeyedMAC(address, header.magic, header.version, outData, dataLen)
        : _calculateCRC32(outData, dataLen);
      IskakINO_Crypto::secureZero(buffer, totalLen);
      delete[] buffer;

      if (expectedAuth != header.crc) {
        _lastError = IskakStorageResult::CRC_MISMATCH;
        if (_onCorruptCb) _onCorruptCb(address);
        return false;
      }

      _lastError = IskakStorageResult::OK;
      return true;
    }

  public:
    ~IskakINO_Storage() {
      volatile uint8_t* p = _encKey;
      for (size_t i = 0; i < sizeof(_encKey); i++) p[i] = 0;
      _encKeyLen = 0;
      _encrypted = false;
      _cryptFn = nullptr;
      _macFn = nullptr;
    }

    void begin(const char* name = "iskak_store", bool debugMode = false) {
      _namespace = name;
      _logger.setDebug(debugMode);
      #if defined(ISKAKINO_HAS_PREFS)
        _prefs.begin(_namespace, false);
      #elif defined(ISKAKINO_HAS_LITTLEFS)
        LittleFS.begin();
      #endif
      _printDebug(F("Hybrid Engine Ready with CRC32 Protection."));
    }

    // Mengaktifkan enkripsi slot menggunakan ChaCha20 + HMAC-SHA256 (kunci diturunkan lewat SHA-256).
    void beginEncrypted(const char* key, const char* name = "iskak_store", bool debugMode = false) {
      begin(name, debugMode);
      memset(_encKey, 0, sizeof(_encKey));
      if (!key || key[0] == '\0') {
        _encKeyLen = 0;
        _encrypted = false;
        _cryptFn = nullptr;
        _macFn = nullptr;
        return;
      }
      IskakINO_Crypto::sha256((const uint8_t*)key, strlen(key), _encKey);
      _encKeyLen = sizeof(_encKey);
      _encrypted = true;
      _cryptFn = &_chachaSlotCrypt;
      _macFn = &_hmacSlotMac;
      _printDebug(F("Encryption enabled (ChaCha20 + HMAC-SHA256)."));
    }

    // Dipanggil saat load() mendeteksi CRC mismatch (data korup).
    void onCorrupt(void (*callback)(int address)) {
      _onCorruptCb = callback;
    }

    // Dipanggil saat load() menemukan header.version berbeda dari versi library saat ini.
    // Return true dari callback untuk tetap menerima & lanjut proses data (mis. setelah
    // migrasi manual di sketch), return false untuk menolak (load() akan gagal).
    // Jika callback tidak diset, data versi lama tetap diterima secara default.
    void onVersionMismatch(bool (*callback)(uint8_t storedVersion, uint8_t currentVersion)) {
      _onVersionMismatchCb = callback;
    }

    // Status detail dari operasi save()/load() terakhir.
    IskakStorageResult lastError() const {
      return _lastError;
    }

    // BARU (pilot refactor): ubah mode debug setelah begin() dipanggil,
    // tanpa perlu begin() ulang. Sebelumnya debugMode hanya bisa diset
    // sekali lewat parameter begin()/beginEncrypted().
    void setDebug(bool debugMode) { _logger.setDebug(debugMode); }

    // Auto-allocator alamat slot sederhana: berguna supaya Anda tidak perlu
    // menghitung offset manual antar beberapa save() dengan tipe berbeda.
    //   int addrConfig = IskakStorage.reserve(sizeof(Config));
    //   int addrStats  = IskakStorage.reserve(sizeof(Stats));
    int reserve(size_t dataSize) {
      if (dataSize > (size_t)INT_MAX - sizeof(DataWrapper)) {
        _lastError = IskakStorageResult::OUT_OF_BOUNDS;
        return -1;
      }
      size_t step = dataSize + sizeof(DataWrapper);
      if ((size_t)_nextAddress > (size_t)INT_MAX - step) {
        _lastError = IskakStorageResult::OUT_OF_BOUNDS;
        return -1;
      }
      int addr = _nextAddress;
      _nextAddress += (int)step;
      return addr;
    }

    // Cek apakah ada data (valid secara magic-byte) di suatu slot, tanpa load penuh.
    bool exists(int address) {
      if (address < 0) return false;
      #if defined(ISKAKINO_HAS_PREFS)
        char key[15]; sprintf(key, "a%d", address);
        return _prefs.isKey(key);
      #elif defined(ISKAKINO_HAS_LITTLEFS)
        char path[20]; sprintf(path, "/s%d.bin", address);
        return LittleFS.exists(path);
      #else
        if ((size_t)address >= (size_t)EEPROM.length()) return false;
        if (_encrypted) {
          if (sizeof(DataWrapper) > (size_t)EEPROM.length() - (size_t)address) return false;
          uint8_t hdr[sizeof(DataWrapper)];
          for (size_t i = 0; i < sizeof(DataWrapper); i++) {
            hdr[i] = EEPROM.read(address + i);
          }
          _streamCrypt(address, hdr, sizeof(DataWrapper));
          bool match = (hdr[0] == ISKAK_STORAGE_MAGIC);
          IskakINO_Crypto::secureZero(hdr, sizeof(hdr));
          return match;
        }
        return EEPROM.read(address) == ISKAK_STORAGE_MAGIC;
      #endif
    }

    // Menghapus satu slot saja (bukan seluruh storage seperti clear()).
    bool remove(int address) {
      if (address < 0) return false;
      #if defined(ISKAKINO_HAS_PREFS)
        char key[15]; sprintf(key, "a%d", address);
        return _prefs.remove(key);
      #elif defined(ISKAKINO_HAS_LITTLEFS)
        char path[20]; sprintf(path, "/s%d.bin", address);
        if (!LittleFS.exists(path)) return false;
        return LittleFS.remove(path);
      #else
        if ((size_t)address >= (size_t)EEPROM.length()) return false;
        EEPROM.write(address, 0xFF); // cukup invalidasi magic byte
        return true;
      #endif
    }

    // --- FUNGSI: CLEAR (FACTORY RESET) — menghapus slot IskakStorage ---
    void clear() {
      _printDebug(F("Clearing IskakStorage data..."));
      #if defined(ISKAKINO_HAS_PREFS)
        _prefs.clear();
      #elif defined(ISKAKINO_HAS_LITTLEFS)
        Dir dir = LittleFS.openDir("/");
        while (dir.next()) {
          String fname = dir.fileName();
          if (_isStorageSlotFile(fname)) {
            if (!fname.startsWith("/")) fname = "/" + fname;
            LittleFS.remove(fname);
          }
        }
      #else
        for (int i = 0; i < (int)EEPROM.length(); i++) {
          if (EEPROM.read(i) != 0xFF) EEPROM.write(i, 0xFF);
        }
      #endif
      _printDebug(F("Storage cleared successfully."));
    }

    template <typename T>
    bool save(int address, const T& value) {
      static_assert(ISKAKINO_IS_TRIVIALLY_COPYABLE(T),
        "IskakINO_Storage::save() hanya mendukung tipe trivially-copyable "
        "(struct/array/primitif tanpa pointer/String). Gunakan saveString() untuk teks.");
      return _writeSlot(address, (const uint8_t*)&value, sizeof(T));
    }

    template <typename T>
    bool load(int address, T& value) {
      static_assert(ISKAKINO_IS_TRIVIALLY_COPYABLE(T),
        "IskakINO_Storage::load() hanya mendukung tipe trivially-copyable "
        "(struct/array/primitif tanpa pointer/String). Gunakan loadString() untuk teks.");
      return _readSlot(address, (uint8_t*)&value, sizeof(T));
    }

    // Simpan Arduino String dengan panjang variabel (aman, tidak seperti save<String>()
    // yang salah karena hanya menyalin objek String, bukan isi teksnya).
    // 'maxLen' menentukan kapasitas slot — gunakan nilai yang SAMA persis saat
    // saveString() maupun loadString() untuk slot address yang sama.
    bool saveString(int address, const String& value, size_t maxLen = 256) {
      size_t maxAllowed = (((size_t)-1) - sizeof(uint16_t) - sizeof(DataWrapper) - 1);
      if (maxAllowed > 65533UL) maxAllowed = 65533UL;
      if (maxLen == 0 || maxLen > maxAllowed) {
        _lastError = IskakStorageResult::INVALID_ARG;
        return false;
      }
      size_t len = value.length();
      if (len > maxLen) {
        _lastError = IskakStorageResult::OUT_OF_BOUNDS;
        return false;
      }
      size_t totalDataSize = sizeof(uint16_t) + maxLen;
      uint8_t* dataBuf = new uint8_t[totalDataSize];
      if (!dataBuf) {
        _lastError = IskakStorageResult::WRITE_FAILED;
        return false;
      }
      memset(dataBuf, 0, totalDataSize);
      uint16_t len16 = (uint16_t)len;
      memcpy(dataBuf, &len16, sizeof(uint16_t));
      memcpy(dataBuf + sizeof(uint16_t), value.c_str(), len);
      bool ok = _writeSlot(address, dataBuf, totalDataSize);
      IskakINO_Crypto::secureZero(dataBuf, totalDataSize);
      delete[] dataBuf;
      return ok;
    }

    bool loadString(int address, String& value, size_t maxLen = 256) {
      size_t maxAllowed = (((size_t)-1) - sizeof(uint16_t) - sizeof(DataWrapper) - 1);
      if (maxAllowed > 65533UL) maxAllowed = 65533UL;
      if (maxLen == 0 || maxLen > maxAllowed) {
        _lastError = IskakStorageResult::INVALID_ARG;
        return false;
      }
      size_t totalDataSize = sizeof(uint16_t) + maxLen;
      uint8_t* dataBuf = new uint8_t[totalDataSize + 1];
      if (!dataBuf) {
        _lastError = IskakStorageResult::WRITE_FAILED;
        return false;
      }
      bool ok = _readSlot(address, dataBuf, totalDataSize);
      if (!ok) {
        IskakINO_Crypto::secureZero(dataBuf, totalDataSize + 1);
        delete[] dataBuf;
        return false;
      }

      uint16_t len16;
      memcpy(&len16, dataBuf, sizeof(uint16_t));
      if (len16 > maxLen) {
        _lastError = IskakStorageResult::OUT_OF_BOUNDS;
        IskakINO_Crypto::secureZero(dataBuf, totalDataSize + 1);
        delete[] dataBuf;
        return false;
      }
      dataBuf[sizeof(uint16_t) + len16] = '\0';
      value = (const char*)(dataBuf + sizeof(uint16_t));
      IskakINO_Crypto::secureZero(dataBuf, totalDataSize + 1);
      delete[] dataBuf;
      return true;
    }

    // --- Mode Log (Ring Buffer) ---
    // Cocok untuk data-logging (histori sensor, event, dll.) yang otomatis
    // menimpa entri terlama saat penuh (wrap-around).
    //   IskakStorage.beginLog(500, 510, 20); // metaAddr, dataBaseAddr, maxEntries
    void beginLog(int metaAddress, int dataBaseAddress, uint16_t maxEntries) {
      _logMetaAddr = metaAddress;
      _logDataBaseAddr = dataBaseAddress;
      _logMaxEntries = maxEntries;
    }

    template <typename T>
    bool addLog(const T& entry) {
      static_assert(ISKAKINO_IS_TRIVIALLY_COPYABLE(T),
        "IskakINO_Storage::addLog() hanya mendukung tipe trivially-copyable.");
      if (_logMetaAddr < 0 || _logDataBaseAddr < 0 || _logMaxEntries == 0) {
        _lastError = IskakStorageResult::INVALID_ARG;
        return false;
      }

      LogMeta meta;
      if (!load(_logMetaAddr, meta)) { meta.writeIndex = 0; meta.count = 0; }
      if (meta.writeIndex >= _logMaxEntries) meta.writeIndex = 0;
      if (meta.count > _logMaxEntries) meta.count = _logMaxEntries;

      size_t slotStride = sizeof(DataWrapper) + sizeof(T);
      if (slotStride == 0 || (size_t)meta.writeIndex > ((size_t)INT_MAX - (size_t)_logDataBaseAddr) / slotStride) {
        _lastError = IskakStorageResult::OUT_OF_BOUNDS;
        return false;
      }
      size_t offset = (size_t)meta.writeIndex * slotStride;
      int slotAddr = _logDataBaseAddr + (int)offset;
      bool ok = save(slotAddr, entry);
      if (ok) {
        meta.writeIndex = (meta.writeIndex + 1) % _logMaxEntries;
        if (meta.count < _logMaxEntries) meta.count++;
        save(_logMetaAddr, meta);
      }
      return ok;
    }

    // indexFromOldest: 0 = entri paling lama yang masih tersimpan, count()-1 = entri terbaru.
    template <typename T>
    bool readLog(uint16_t indexFromOldest, T& entry) {
      static_assert(ISKAKINO_IS_TRIVIALLY_COPYABLE(T),
        "IskakINO_Storage::readLog() hanya mendukung tipe trivially-copyable.");
      if (_logMetaAddr < 0 || _logDataBaseAddr < 0 || _logMaxEntries == 0) {
        _lastError = IskakStorageResult::INVALID_ARG;
        return false;
      }

      LogMeta meta;
      if (!load(_logMetaAddr, meta)) return false;
      if (meta.writeIndex >= _logMaxEntries) meta.writeIndex = 0;
      if (meta.count > _logMaxEntries) meta.count = _logMaxEntries;
      if (indexFromOldest >= meta.count) {
        _lastError = IskakStorageResult::OUT_OF_BOUNDS;
        return false;
      }

      uint16_t startIdx = (meta.count < _logMaxEntries) ? 0 : meta.writeIndex;
      uint16_t actualIdx = (startIdx + indexFromOldest) % _logMaxEntries;
      size_t slotStride = sizeof(DataWrapper) + sizeof(T);
      if (slotStride == 0 || (size_t)actualIdx > ((size_t)INT_MAX - (size_t)_logDataBaseAddr) / slotStride) {
        _lastError = IskakStorageResult::OUT_OF_BOUNDS;
        return false;
      }
      size_t offset = (size_t)actualIdx * slotStride;
      int slotAddr = _logDataBaseAddr + (int)offset;
      return load(slotAddr, entry);
    }

    uint16_t logCount() {
      if (_logMetaAddr < 0) return 0;
      LogMeta meta;
      if (!load(_logMetaAddr, meta)) return 0;
      return meta.count;
    }

    void clearLog() {
      if (_logMetaAddr < 0) return;
      LogMeta meta; meta.writeIndex = 0; meta.count = 0;
      save(_logMetaAddr, meta);
    }
};

extern IskakINO_Storage IskakStorage;
#endif
