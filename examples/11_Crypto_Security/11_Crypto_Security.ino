/*
 * 11_Crypto_Security.ino
 * Modul: IskakINO_Crypto & IskakINO_Storage Encrypted (Universal: AVR, ESP8266, ESP32)
 *
 * Demonstrasi modul kriptografi zero-dependency lintas arsitektur:
 *  1. SHA-256 & HMAC-SHA256     : Hashing integritas data & autentikasi pesan.
 *  2. HKDF-SHA256               : Derivasi sub-kunci kriptografis.
 *  3. ChaCha20 AEAD (seal/open) : Enkripsi terautentikasi (Encrypt-then-MAC).
 *  4. encryptText / decryptText : Enkripsi string 1 baris ke Base64.
 *  5. AES-128 CTR & AES-256 CBC : Enkripsi blok/stream standar (tabel GF(2^8) hemat RAM).
 *  6. Encrypted Storage         : Penyimpanan struct terenkripsi ChaCha20 + HMAC-SHA256.
 *
 * Kompatibel penuh: Arduino AVR (Uno/Nano/Mega), ESP8266, & ESP32.
 */

#include <IskakINO.h>

IskakINO_ArduFast fast;

struct SecretCreds {
    uint16_t devicePin;
    char     apiKey[24];
};

void setup() {
    fast.begin(115200);

    fast.log(F("========================================================="));
    fast.log(F("      IskakINO - Cryptography & Secure Storage Suite     "));
    fast.log(F("========================================================="));

    // 1. SHA-256 & HMAC-SHA256
    const char* msg = "IskakINO-Sensor-Payload";
    String hashHex = IskakINO_Crypto::sha256Hex(msg);
    fast.logf(F("[SHA-256] %s"), hashHex.c_str());

    const uint8_t hmacKey[] = "shared-hmac-secret";
    String macHex = IskakINO_Crypto::hmacSha256Hex(hmacKey, sizeof(hmacKey) - 1,
                                                    (const uint8_t*)msg, strlen(msg));
    fast.logf(F("[HMAC-SHA256] %s"), macHex.c_str());

    // 2. ChaCha20 AEAD seal() & open()
    uint8_t masterKey[IskakINO_Crypto::CHACHA_KEY_SIZE];
    uint8_t nonce[IskakINO_Crypto::CHACHA_NONCE_SIZE];
    IskakINO_Crypto::randomBytes(masterKey, sizeof(masterKey));
    IskakINO_Crypto::randomBytes(nonce, sizeof(nonce));

    const char* plainText = "Temp=26.5C;Relay=ON";
    const size_t ptLen = strlen(plainText);
    uint8_t cipherBuf[32];
    uint8_t decBuf[32];
    uint8_t tag[IskakINO_Crypto::AEAD_TAG_SIZE];
    const uint8_t aad[] = "node-01";

    if (IskakINO_Crypto::seal(masterKey, nonce,
                              (const uint8_t*)plainText, ptLen,
                              cipherBuf, tag, aad, sizeof(aad) - 1)) {
        fast.logf(F("[AEAD Seal] Cipher(B64): %s"),
                  IskakINO_Crypto::base64Encode(cipherBuf, ptLen).c_str());

        if (IskakINO_Crypto::open(masterKey, nonce,
                                  cipherBuf, ptLen, tag,
                                  decBuf, aad, sizeof(aad) - 1)) {
            decBuf[ptLen] = '\0';
            fast.logf(F("[AEAD Open] Sukses verifikasi tag -> %s"), (const char*)decBuf);
        }
    }

    // 3. Helper encryptText / decryptText berbasis passphrase
    String token = IskakINO_Crypto::encryptText("KunciRahasia2026", "Rahasia IoT Node");
    String recovered;
    if (IskakINO_Crypto::decryptText("KunciRahasia2026", token, recovered)) {
        fast.logf(F("[Text AEAD] Token: %s -> Plain: %s"), token.c_str(), recovered.c_str());
    }

    // 4. AES-128 CTR & AES-256 CBC + PKCS#7
    uint8_t aesKey[16];
    uint8_t aesIv[16];
    IskakINO_Crypto::randomBytes(aesKey, sizeof(aesKey));
    IskakINO_Crypto::randomBytes(aesIv, sizeof(aesIv));

    uint8_t aesCipher[32];
    uint8_t aesPlain[32];
    size_t cLen = 0, pLen = 0;
    if (IskakINO_Crypto::aesCbcEncrypt(aesKey, sizeof(aesKey), aesIv,
                                       (const uint8_t*)plainText, ptLen,
                                       aesCipher, sizeof(aesCipher), cLen)) {
        if (IskakINO_Crypto::aesCbcDecrypt(aesKey, sizeof(aesKey), aesIv,
                                           aesCipher, cLen,
                                           aesPlain, sizeof(aesPlain), pLen)) {
            aesPlain[pLen] = '\0';
            fast.logf(F("[AES-128 CBC] Roundtrip OK (%u bytes): %s"),
                      (unsigned int)pLen, (const char*)aesPlain);
        }
    }

    // 5. Encrypted Storage (ChaCha20 + HMAC-SHA256)
    IskakStorage.beginEncrypted("StoragePassphrase2026", "crypto_demo");
    int addr = IskakStorage.reserve(sizeof(SecretCreds));
    SecretCreds writeCreds = { 4321, "iskak_live_key_9988" };
    IskakStorage.save(addr, writeCreds);

    SecretCreds readCreds = {};
    if (IskakStorage.load(addr, readCreds)) {
        fast.logf(F("[Encrypted Storage] Loaded PIN=%u | Key=%s"),
                  readCreds.devicePin, readCreds.apiKey);
    }

    // Bersihkan kunci sensitif dari RAM setelah selesai
    IskakINO_Crypto::secureZero(masterKey, sizeof(masterKey));
    IskakINO_Crypto::secureZero(aesKey, sizeof(aesKey));
    IskakINO_Crypto::secureZero(&writeCreds, sizeof(writeCreds));
    IskakINO_Crypto::secureZero(&readCreds, sizeof(readCreds));
}

void loop() {
    if (fast.every(5000, 0)) {
        uint8_t rnd[4];
        IskakINO_Crypto::randomBytes(rnd, sizeof(rnd));
        fast.logf(F("[Crypto RNG] Sample hex: %s"),
                  IskakINO_Crypto::hexEncode(rnd, sizeof(rnd), true).c_str());
    }
}
