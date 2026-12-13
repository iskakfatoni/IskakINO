/*
 * src/crypto/IskakINO_Crypto.h
 * Modul Kriptografi Universal untuk ekosistem IskakINO.
 *
 * Fitur (Zero-Dependency, kompatibel AVR / ESP8266 / ESP32):
 *  - SHA-256 & HMAC-SHA256 (streaming maupun one-shot)
 *  - HKDF-SHA256 key derivation (Extract + Expand)
 *  - ChaCha20 stream cipher (RFC 8439, constant-time ARX, tanpa S-box RAM)
 *  - AEAD seal() / open(): ChaCha20 + HMAC-SHA256 (Encrypt-then-MAC)
 *  - AES-128 & AES-256 (mode CTR dan CBC + PKCS#7, tabel S-box di PROGMEM)
 *  - Base64 & Hex encode/decode universal
 *  - Constant-time compare, secureZero, & hardware/whitened randomBytes()
 */

#ifndef ISKAKINO_CRYPTO_H
#define ISKAKINO_CRYPTO_H

#include <Arduino.h>
#include "../core/IskakINO_Platform.h"
#include "../core/IskakINO_BitUtils.h"
#include "../core/IskakINO_Result.h"

class IskakINO_SHA256 {
  public:
    static const size_t DIGEST_SIZE = 32;
    static const size_t BLOCK_SIZE  = 64;

    IskakINO_SHA256();
    ~IskakINO_SHA256();

    void begin();
    void update(const uint8_t* data, size_t len);
    void update(const char* str);
    void finish(uint8_t outDigest[DIGEST_SIZE]);

  private:
    uint32_t _state[8];
    uint64_t _bitCount;
    uint8_t  _buffer[BLOCK_SIZE];
    size_t   _bufLen;

    void processBlock(const uint8_t block[BLOCK_SIZE]);
};

class IskakINO_Crypto {
  public:
    static const size_t SHA256_SIZE     = 32;
    static const size_t CHACHA_KEY_SIZE = 32;
    static const size_t CHACHA_NONCE_SIZE = 12;
    static const size_t AEAD_TAG_SIZE   = 16;

    // --- Keamanan Memori & Perbandingan ---
    static void secureZero(void* ptr, size_t len);
    static bool constantTimeEquals(const uint8_t* a, const uint8_t* b, size_t len);
    static bool constantTimeEquals(const String& a, const String& b);

    // --- Random Number Generator ---
    // ESP32/ESP8266: memakai HW RNG; AVR: entropy ADC + micros() + SHA-256 whitening.
    static void randomBytes(uint8_t* out, size_t len);

    // --- Hashing & Key Derivation ---
    static void sha256(const uint8_t* data, size_t len, uint8_t outDigest[SHA256_SIZE]);
    static String sha256Hex(const uint8_t* data, size_t len);
    static String sha256Hex(const String& text);

    static void hmacSha256(const uint8_t* key, size_t keyLen,
                           const uint8_t* data, size_t dataLen,
                           uint8_t outMac[SHA256_SIZE]);
    static String hmacSha256Hex(const uint8_t* key, size_t keyLen,
                              const uint8_t* data, size_t dataLen);

    static bool hkdfSha256(const uint8_t* ikm, size_t ikmLen,
                           const uint8_t* salt, size_t saltLen,
                           const uint8_t* info, size_t infoLen,
                           uint8_t* outKey, size_t outLen);

    // --- ChaCha20 Stream Cipher (256-bit key, 96-bit nonce) ---
    static void chacha20Xor(const uint8_t key[CHACHA_KEY_SIZE],
                            const uint8_t nonce[CHACHA_NONCE_SIZE],
                            uint32_t counter,
                            const uint8_t* input,
                            uint8_t* output,
                            size_t len);

    // --- Authenticated Encryption (ChaCha20 + HKDF + HMAC-SHA256) ---
    static bool seal(const uint8_t key[CHACHA_KEY_SIZE],
                     const uint8_t nonce[CHACHA_NONCE_SIZE],
                     const uint8_t* plaintext, size_t ptLen,
                     uint8_t* ciphertext,
                     uint8_t outTag[AEAD_TAG_SIZE],
                     const uint8_t* aad = nullptr, size_t aadLen = 0);

    static bool open(const uint8_t key[CHACHA_KEY_SIZE],
                     const uint8_t nonce[CHACHA_NONCE_SIZE],
                     const uint8_t* ciphertext, size_t ctLen,
                     const uint8_t tag[AEAD_TAG_SIZE],
                     uint8_t* plaintext,
                     const uint8_t* aad = nullptr, size_t aadLen = 0);

    // Helper praktis berbasis passphrase (format Base64: salt[8] + nonce[12] + cipher + tag[16])
    static String encryptText(const String& passphrase, const String& plaintext);
    static bool   decryptText(const String& passphrase, const String& tokenBase64, String& outPlaintext);

    // --- AES-128 & AES-256 (keyLen harus 16 atau 32 byte) ---
    static bool aesCtrCrypt(const uint8_t* key, size_t keyLen,
                            const uint8_t nonceCounter[16],
                            const uint8_t* input, uint8_t* output, size_t len);

    // outLenMax harus cukup menampung ((ptLen / 16) + 1) * 16 byte untuk padding PKCS#7.
    static bool aesCbcEncrypt(const uint8_t* key, size_t keyLen,
                              const uint8_t iv[16],
                              const uint8_t* plaintext, size_t ptLen,
                              uint8_t* outCipher, size_t outBufSize, size_t& outLen);

    static bool aesCbcDecrypt(const uint8_t* key, size_t keyLen,
                              const uint8_t iv[16],
                              const uint8_t* ciphertext, size_t ctLen,
                              uint8_t* outPlain, size_t outBufSize, size_t& outLen);

    // --- Encoding Helpers ---
    static String hexEncode(const uint8_t* data, size_t len, bool upperCase = false);
    static bool   hexDecode(const char* hexStr, uint8_t* out, size_t outBufSize, size_t& outLen);

    static String base64Encode(const uint8_t* data, size_t len);
    static bool   base64Decode(const char* b64, uint8_t* out, size_t outBufSize, size_t& outLen);
};

#endif // ISKAKINO_CRYPTO_H
