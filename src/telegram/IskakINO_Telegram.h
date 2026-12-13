#ifndef ISKAKINO_TELEGRAM_H
#define ISKAKINO_TELEGRAM_H

#include <Arduino.h>

#include "core/IskakINO_Platform.h"
#include "core/IskakINO_Scheduler.h"
#include "core/IskakINO_Logger.h"
#include "core/IskakINO_Result.h"
#include "json/IskakINO_JSON.h"

#if defined(ISKAKINO_HAS_WIFI)

#if defined(ISKAKINO_PLATFORM_ESP32)
  #include <WiFi.h>
  #include <WiFiClientSecure.h>
#elif defined(ISKAKINO_PLATFORM_ESP8266)
  #include <ESP8266WiFi.h>
  #include <WiFiClientSecure.h>
#endif

#include <functional>

#define ISKAKINO_TELEGRAM_MAX_CMDS    8
#define ISKAKINO_TELEGRAM_MAX_ALLOWED 8

typedef std::function<void(const char* chatId, const char* fromUser, const char* text)> TelegramMsgCallback;

struct IskakTelegramCommand {
    char command[32];
    TelegramMsgCallback callback;
};

class IskakINO_Telegram {
  public:
    IskakINO_Telegram();
    virtual ~IskakINO_Telegram();

    // Inisialisasi bot token & default Chat ID
    void begin(const char* botToken, const char* defaultChatId = nullptr);

    // Pengiriman Pesan
    bool sendMessage(const char* chatId, const char* text, const char* parseMode = "Markdown");
    bool sendMessage(const char* text);
    bool sendAlert(const char* title, const char* message, const char* emoji = "⚠️");

    // Penerimaan / Bot Command Handler
    void onCommand(const char* cmd, TelegramMsgCallback callback);
    void onMessage(TelegramMsgCallback callback) { _globalCallback = callback; }
    void enablePolling(bool enable, uint32_t intervalMs = 3000);

    // Keamanan TLS & Kontrol Akses
    void setCACert(const char* rootCA);
    void setInsecure(bool insecure = true);
    bool addAllowedChat(const char* chatId);
    void clearAllowedChats();
    void setAllowAnyChat(bool allow) { _allowAnyChat = allow; }

    // Loop & scheduler (wajib di loop())
    void tick();

    void setDebug(bool debug) { _logger.setDebug(debug); }
    IskakINO_Result lastError() const { return _lastError; }

  private:
    WiFiClientSecure _client;
    #if defined(ISKAKINO_PLATFORM_ESP8266)
    BearSSL::X509List* _trustAnchors = nullptr;
    #endif
    IskakINO_Logger _logger;
    IskakINO_Scheduler _scheduler{1}; // id 0 = polling updates
    IskakINO_Result _lastError = IskakINO_Result::OK;

    String _token;
    String _defaultChatId;
    bool   _insecureTLS = false;

    String  _allowedChats[ISKAKINO_TELEGRAM_MAX_ALLOWED];
    uint8_t _allowedCount = 0;
    bool    _allowAnyChat = false;

    bool     _pollingEnabled = false;
    uint32_t _pollIntervalMs = 3000;
    long     _lastUpdateId = 0;

    IskakTelegramCommand _commands[ISKAKINO_TELEGRAM_MAX_CMDS];
    uint8_t  _cmdCount = 0;
    TelegramMsgCallback _globalCallback = nullptr;

    void applyTLSConfig(const char* customCA = nullptr);
    bool isChatAllowed(const String& chatId) const;
    bool sendPostRequest(const char* endpoint, const String& jsonPayload, String* outBody = nullptr);
    void fetchUpdates();
};

#endif // defined(ISKAKINO_HAS_WIFI)

#endif // ISKAKINO_TELEGRAM_H
