#ifndef ISKAKINO_BLE_H
#define ISKAKINO_BLE_H

#include <Arduino.h>
#include <stdarg.h>
#include "core/IskakINO_Platform.h"
#include "core/IskakINO_Logger.h"
#include "core/IskakINO_Result.h"

#if defined(ISKAKINO_PLATFORM_ESP32)

#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 4)
  #include <BLE.h>
  #define ISKAKINO_BLE_V4 1
  #if defined(BLE_ENABLED) && BLE_ENABLED
    #define ISKAKINO_BLE_SUPPORTED 1
  #else
    #define ISKAKINO_BLE_SUPPORTED 0
  #endif
#else
  #include <BLEDevice.h>
  #include <BLEServer.h>
  #include <BLEUtils.h>
  #include <BLE2902.h>
  #define ISKAKINO_BLE_V4 0
  #define ISKAKINO_BLE_SUPPORTED 1
#endif

#include <functional>

#define ISKAKINO_BLE_MAX_CMDS      8
#define ISKAKINO_BLE_MAX_WRITE_LEN 256

// Standar Nordic UART Service (NUS) UUIDs
#ifndef ISKAKINO_BLE_SERVICE_UUID
  #define ISKAKINO_BLE_SERVICE_UUID "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
#endif
#ifndef ISKAKINO_BLE_CHAR_UUID_RX
  #define ISKAKINO_BLE_CHAR_UUID_RX "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"
#endif
#ifndef ISKAKINO_BLE_CHAR_UUID_TX
  #define ISKAKINO_BLE_CHAR_UUID_TX "6E400003-B5A3-F393-E0A9-E50E24DCCA9E"
#endif

typedef std::function<void(const String& data)> BLEDataCallback;
typedef std::function<void(const String& cmd, const String& args)> BLECmdCallback;

struct IskakBLECommand {
    char command[32];
    BLECmdCallback callback;
};

#if ISKAKINO_BLE_V4
class IskakINO_BLE {
#else
class IskakINO_BLE : public BLEServerCallbacks, public BLECharacteristicCallbacks {
#endif
  public:
    IskakINO_BLE() {
        _logger.setDebug(false);
    }

    virtual ~IskakINO_BLE() {
        for (size_t i = 0; i < _cmdToken.length(); i++) {
            _cmdToken.setCharAt(i, '\0');
        }
        _cmdToken = "";
        _sessionAuthorized = false;
        _dataCallback = nullptr;
        for (uint8_t i = 0; i < ISKAKINO_BLE_MAX_CMDS; i++) {
            _commands[i].callback = nullptr;
        }
#if ISKAKINO_BLE_V4 && ISKAKINO_BLE_SUPPORTED
        if (_initialized) {
            BLE.end(false);
            _initialized = false;
        }
#elif !ISKAKINO_BLE_V4
        if (_initialized) {
            if (_pServer) _pServer->setCallbacks(nullptr);
            if (_pRxCharacteristic) _pRxCharacteristic->setCallbacks(nullptr);
            BLEDevice::deinit();
            _pServer = nullptr;
            _pTxCharacteristic = nullptr;
            _pRxCharacteristic = nullptr;
            _initialized = false;
        }
#endif
        _deviceConnected = false;
    }

    // Keamanan BLE (Pairing, Bonding, Enkripsi, & Passkey)
    void setSecurity(bool enableEncryption, uint32_t passkey = 0) {
        _securityEnabled = enableEncryption;
        _usePasskey = (passkey > 0 && passkey <= 999999UL);
        _passkey = _usePasskey ? passkey : 0;
    }
    void setPasskey(uint32_t passkey) {
        setSecurity(true, passkey);
    }
    void setCommandToken(const char* token) {
        _cmdToken = token ? String(token) : String("");
        _sessionAuthorized = (_cmdToken.length() == 0);
    }

    // Inisialisasi BLE Device & Nordic UART Service
    bool begin(const char* deviceName = "IskakINO-BLE") {
        if (deviceName && strlen(deviceName) > 0) {
            _deviceName = String(deviceName);
        }

#if !ISKAKINO_BLE_SUPPORTED
        _logger.log(F("[IskakINO BLE] Hardware/stack BLE tidak tersedia pada target ini."));
        _lastError = IskakINO_Result::INVALID_ARG;
        return false;
#else
        _logger.logf(F("[IskakINO BLE] Menginisialisasi BLE Device: '%s'"), _deviceName.c_str());

  #if ISKAKINO_BLE_V4
        // 1. Inisialisasi BLE Stack (Arduino-ESP32 Core 4.0+)
        BTStatus initStatus = BLE.begin(_deviceName.c_str());
        if (!initStatus) {
            _logger.logf(F("[IskakINO BLE] Gagal init BLE: %s"), initStatus.toString());
            _lastError = IskakINO_Result::WRITE_FAILED;
            return false;
        }

        if (_securityEnabled) {
            BLESecurity sec = BLE.getSecurity();
            if (_usePasskey) {
                sec.setAuthenticationMode(true, true, true);
                sec.setIOCapability(BLEIOCapability::DisplayOnly);
                sec.setStaticPassKey(_passkey);
            } else {
                sec.setAuthenticationMode(true, false, true);
                sec.setIOCapability(BLEIOCapability::NoInputNoOutput);
            }
        }

        // 2. Buat BLE Server & Callback Koneksi
        _pServer = BLE.createServer();
        if (!_pServer) {
            _lastError = IskakINO_Result::WRITE_FAILED;
            return false;
        }

        _pServer.onConnect([this](BLEServer&, const BLEConnInfo&) {
            _deviceConnected = true;
            _sessionAuthorized = (_cmdToken.length() == 0);
            _logger.log(F("[IskakINO BLE] Smartphone terhubung!"));
        });

        _pServer.onDisconnect([this](BLEServer&, const BLEConnInfo&, uint8_t) {
            _deviceConnected = false;
            _sessionAuthorized = (_cmdToken.length() == 0);
            _logger.log(F("[IskakINO BLE] Smartphone terputus."));
        });

        // 3. Buat BLE Service (Nordic UART Service)
        BLEService service = _pServer.createService(BLEUUID(ISKAKINO_BLE_SERVICE_UUID));
        if (!service) {
            _lastError = IskakINO_Result::WRITE_FAILED;
            return false;
        }

        // 4. Buat TX Characteristic (Notify dari ESP32 ke Smartphone)
        _pTxCharacteristic = service.createCharacteristic(
            BLEUUID(ISKAKINO_BLE_CHAR_UUID_TX),
            BLEProperty::Notify,
            _securityEnabled ? BLEPermission::ReadEncrypted : BLEPermission::None
        );

        // 5. Buat RX Characteristic (Write dari Smartphone ke ESP32)
        BLEPermission rxPerm = BLEPermission::WriteOpen;
        if (_securityEnabled) {
            rxPerm = _usePasskey ? BLEPermission::WriteAuthenticated : BLEPermission::WriteEncrypted;
        }
        _pRxCharacteristic = service.createCharacteristic(
            BLEUUID(ISKAKINO_BLE_CHAR_UUID_RX),
            BLEProperty::Write | BLEProperty::WriteNR,
            rxPerm
        );

        if (!_pTxCharacteristic || !_pRxCharacteristic) {
            _lastError = IskakINO_Result::WRITE_FAILED;
            return false;
        }

        _pRxCharacteristic.onWrite([this](BLECharacteristic& chr, const BLEConnInfo&) {
            handleIncomingData(chr.getStringValue());
        });

        // 6. Mulai Server & Advertising
        BTStatus startStatus = _pServer.start();
        if (!startStatus) {
            _logger.logf(F("[IskakINO BLE] Gagal start BLE server: %s"), startStatus.toString());
            _lastError = IskakINO_Result::WRITE_FAILED;
            return false;
        }

        BLEAdvertising adv = BLE.getAdvertising();
        adv.addServiceUUID(BLEUUID(ISKAKINO_BLE_SERVICE_UUID));
        adv.setScanResponse(true);
        adv.setMinPreferred(0x06);
        adv.setMinPreferred(0x12);
        BTStatus advStatus = adv.start();
        if (!advStatus) {
            _logger.logf(F("[IskakINO BLE] Gagal start advertising: %s"), advStatus.toString());
            _lastError = IskakINO_Result::WRITE_FAILED;
            return false;
        }
  #else
        // 1. Inisialisasi BLE Device (Arduino-ESP32 Core 2.x / 3.x)
        BLEDevice::init(_deviceName.c_str());

        if (_securityEnabled) {
            BLESecurity* pSecurity = new BLESecurity();
            if (_usePasskey) {
                pSecurity->setAuthenticationMode(ESP_LE_AUTH_REQ_SC_MITM_BOND);
                pSecurity->setCapability(ESP_IO_CAP_OUT);
                pSecurity->setStaticPIN(_passkey);
            } else {
                pSecurity->setAuthenticationMode(ESP_LE_AUTH_REQ_SC_BOND);
                pSecurity->setCapability(ESP_IO_CAP_NONE);
            }
            pSecurity->setInitEncryptionKey(ESP_BLE_ENC_KEY_MASK | ESP_BLE_ID_KEY_MASK);
        }

        // 2. Buat BLE Server
        _pServer = BLEDevice::createServer();
        _pServer->setCallbacks(this);

        // 3. Buat BLE Service (Nordic UART Service)
        BLEService* pService = _pServer->createService(ISKAKINO_BLE_SERVICE_UUID);

        // 4. Buat TX Characteristic (Notify dari ESP32 ke Smartphone)
        _pTxCharacteristic = pService->createCharacteristic(
            ISKAKINO_BLE_CHAR_UUID_TX,
            BLECharacteristic::PROPERTY_NOTIFY
        );
        _pTxCharacteristic->addDescriptor(new BLE2902());

        // 5. Buat RX Characteristic (Write dari Smartphone ke ESP32)
        _pRxCharacteristic = pService->createCharacteristic(
            ISKAKINO_BLE_CHAR_UUID_RX,
            BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_WRITE_NR
        );
        if (_securityEnabled) {
            _pRxCharacteristic->setAccessPermissions(
                _usePasskey ? ESP_GATT_PERM_WRITE_ENC_MITM : ESP_GATT_PERM_WRITE_ENCRYPTED
            );
        }
        _pRxCharacteristic->setCallbacks(this);

        // 6. Mulai Service & Advertising
        pService->start();

        BLEAdvertising* pAdvertising = BLEDevice::getAdvertising();
        pAdvertising->addServiceUUID(ISKAKINO_BLE_SERVICE_UUID);
        pAdvertising->setScanResponse(true);
        pAdvertising->setMinPreferred(0x06); // functions that help with iPhone connections issue
        pAdvertising->setMinPreferred(0x12);
        BLEDevice::startAdvertising();
  #endif

        _initialized = true;
        _logger.log(F("[IskakINO BLE] Advertising aktif. Menunggu koneksi smartphone..."));
        _lastError = IskakINO_Result::OK;
        return true;
#endif // ISKAKINO_BLE_SUPPORTED
    }

    // Status Koneksi
    bool isConnected() const { return _deviceConnected; }

    // Kirim Data / Telemetri ke Smartphone
    void send(const char* text) {
#if ISKAKINO_BLE_SUPPORTED
        if (!_deviceConnected || !_pTxCharacteristic || !text) return;
  #if ISKAKINO_BLE_V4
        _pTxCharacteristic.setValue(reinterpret_cast<const uint8_t*>(text), strlen(text));
        _pTxCharacteristic.notify();
  #else
        _pTxCharacteristic->setValue(text);
        _pTxCharacteristic->notify();
  #endif
#else
        (void)text;
#endif
    }

    void send(const String& text) {
        send(text.c_str());
    }

    void sendf(const char* format, ...) {
#if ISKAKINO_BLE_SUPPORTED
        if (!_deviceConnected || !_pTxCharacteristic || !format) return;
        char buffer[256];
        va_list args;
        va_start(args, format);
        vsnprintf(buffer, sizeof(buffer), format, args);
        va_end(args);
        send(buffer);
#else
        (void)format;
#endif
    }

    // Registrasi Handler Pesan & Perintah
    void onData(BLEDataCallback callback) { _dataCallback = callback; }

    void onCommand(const char* cmd, BLECmdCallback callback) {
        if (!cmd || _cmdCount >= ISKAKINO_BLE_MAX_CMDS) return;
        strncpy(_commands[_cmdCount].command, cmd, sizeof(_commands[_cmdCount].command) - 1);
        _commands[_cmdCount].command[sizeof(_commands[_cmdCount].command) - 1] = '\0';
        _commands[_cmdCount].callback = callback;
        _cmdCount++;
    }

    // Loop & Scheduler
    void tick() {
#if ISKAKINO_BLE_SUPPORTED
        // Auto-restart advertising saat perangkat terputus tanpa blocking delay
        if (!_deviceConnected && _oldDeviceConnected) {
            _oldDeviceConnected = false;
            _restartAdvPending = true;
            _disconnectTime = millis();
        }

        if (_restartAdvPending) {
            if (_deviceConnected) {
                _restartAdvPending = false;
            } else if (millis() - _disconnectTime >= 500) {
                _restartAdvPending = false;
                if (_pServer) {
  #if ISKAKINO_BLE_V4
                    _pServer.startAdvertising();
  #else
                    _pServer->startAdvertising();
  #endif
                    _logger.log(F("[IskakINO BLE] Advertising ulang dimulai..."));
                }
            }
        }

        if (_deviceConnected && !_oldDeviceConnected) {
            _oldDeviceConnected = _deviceConnected;
            _restartAdvPending = false;
        }
#endif
    }

    void setDebug(bool debug) { _logger.setDebug(debug); }
    IskakINO_Result lastError() const { return _lastError; }

  private:
    String _deviceName = "IskakINO-BLE";
    bool _initialized = false;
    volatile bool _deviceConnected = false;
    bool _oldDeviceConnected = false;
    bool _restartAdvPending = false;
    uint32_t _disconnectTime = 0;
    bool _securityEnabled = true;
    bool _usePasskey = false;
    uint32_t _passkey = 0;
    String _cmdToken = "";
    volatile bool _sessionAuthorized = true;

#if ISKAKINO_BLE_V4 && ISKAKINO_BLE_SUPPORTED
    BLEServer         _pServer;
    BLECharacteristic _pTxCharacteristic;
    BLECharacteristic _pRxCharacteristic;
#elif !ISKAKINO_BLE_V4
    BLEServer*         _pServer = nullptr;
    BLECharacteristic* _pTxCharacteristic = nullptr;
    BLECharacteristic* _pRxCharacteristic = nullptr;
#endif

    IskakINO_Logger _logger;
    IskakINO_Result _lastError = IskakINO_Result::OK;

    BLEDataCallback _dataCallback = nullptr;
    IskakBLECommand _commands[ISKAKINO_BLE_MAX_CMDS];
    uint8_t _cmdCount = 0;

#if !ISKAKINO_BLE_V4
    // BLE Callbacks (Arduino-ESP32 v2.x / v3.x)
    void onConnect(BLEServer*) override {
        _deviceConnected = true;
        _sessionAuthorized = (_cmdToken.length() == 0);
        _logger.log(F("[IskakINO BLE] Smartphone terhubung!"));
    }

    void onDisconnect(BLEServer*) override {
        _deviceConnected = false;
        _sessionAuthorized = (_cmdToken.length() == 0);
        _logger.log(F("[IskakINO BLE] Smartphone terputus."));
    }

    void onWrite(BLECharacteristic* pCharacteristic) override {
        String rxValue = pCharacteristic->getValue().c_str();
        handleIncomingData(rxValue);
    }
#endif

    void handleIncomingData(String rxValue) {
        if (rxValue.length() == 0) return;
        if (rxValue.length() > ISKAKINO_BLE_MAX_WRITE_LEN) {
            _logger.log(F("[IskakINO BLE] Write ditolak: panjang data melebihi batas."));
            return;
        }
        rxValue.trim();
        if (rxValue.length() == 0) return;

        if (_cmdToken.length() > 0 && !_sessionAuthorized) {
            if (rxValue.startsWith("/auth ")) {
                String supplied = rxValue.substring(6);
                supplied.trim();
                if (supplied == _cmdToken) {
                    _sessionAuthorized = true;
                    send("OK: Authenticated\n");
                } else {
                    send("ERR: Invalid token\n");
                }
            } else {
                send("ERR: Unauthorized\n");
            }
            return;
        }

        if (_dataCallback) {
            _dataCallback(rxValue);
        }
        dispatchCommand(rxValue);
    }

    void dispatchCommand(const String& incoming) {
        int spaceIdx = incoming.indexOf(' ');
        String cmd = (spaceIdx != -1) ? incoming.substring(0, spaceIdx) : incoming;
        String args = (spaceIdx != -1) ? incoming.substring(spaceIdx + 1) : "";

        for (int i = 0; i < _cmdCount; i++) {
            if (cmd.equalsIgnoreCase(_commands[i].command) && _commands[i].callback) {
                _commands[i].callback(cmd, args);
                break;
            }
        }
    }
};

#endif // defined(ISKAKINO_PLATFORM_ESP32)

#endif // ISKAKINO_BLE_H
