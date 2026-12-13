/*
 * src/websockets/IskakINO_WS_Frame.h
 *
 * Struktur data, enum event, opcode, dan helper pengkodean frame
 * protokol WebSocket standar (RFC 6455).
 *
 * Hanya aktif pada platform yang memiliki konektivitas WiFi (ESP32 / ESP8266).
 */

#ifndef ISKAKINO_WS_FRAME_H
#define ISKAKINO_WS_FRAME_H

#include "../core/IskakINO_Platform.h"

#if defined(ISKAKINO_HAS_WIFI)

#include <Arduino.h>

enum class IskakWSEvent : uint8_t {
    DISCONNECTED = 0,
    CONNECTED    = 1,
    TEXT         = 2,
    BINARY       = 3,
    PING         = 4,
    PONG         = 5,
    ERROR        = 6
};
using IskakWSEventType = IskakWSEvent;

enum class IskakWSClientState : uint8_t {
    DISCONNECTED   = 0,
    HANDSHAKE_WAIT = 1,
    CONNECTED      = 2
};

enum class IskakWSOpcode : uint8_t {
    CONTINUATION = 0x0,
    TEXT         = 0x1,
    BINARY       = 0x2,
    CLOSE        = 0x8,
    PING         = 0x9,
    PONG         = 0xA
};

enum class IskakWSFrameStage : uint8_t {
    HEADER_BASE  = 0,
    HEADER_EXT16 = 1,
    HEADER_EXT64 = 2,
    HEADER_MASK  = 3,
    PAYLOAD      = 4,
    DISCARD      = 5
};

struct IskakWSParserState {
    IskakWSFrameStage stage = IskakWSFrameStage::HEADER_BASE;
    uint8_t  hdrBuf[8] = {0};
    uint8_t  hdrPos = 0;
    bool     fin = true;
    bool     masked = false;
    IskakWSOpcode opcode = IskakWSOpcode::TEXT;
    IskakWSOpcode msgOpcode = IskakWSOpcode::TEXT;
    bool     inFragment = false;
    uint8_t  maskKey[4] = {0};
    uint64_t payloadRemaining = 0;
    size_t   frameStartOffset = 0;
    size_t   frameBytesRead = 0;
    uint8_t  ctrlBuf[126] = {0};
    size_t   ctrlLen = 0;

    void resetFrame() {
        stage = IskakWSFrameStage::HEADER_BASE;
        hdrPos = 0;
        payloadRemaining = 0;
        frameBytesRead = 0;
        ctrlLen = 0;
    }

    void resetAll() {
        resetFrame();
        inFragment = false;
        msgOpcode = IskakWSOpcode::TEXT;
        frameStartOffset = 0;
    }
};

// Callback type untuk penanganan event WebSocket
// signature: (uint8_t clientId, IskakWSEvent type, uint8_t* payload, size_t len)
typedef void (*IskakWSEventCallback)(uint8_t clientId, IskakWSEvent type, uint8_t* payload, size_t len);

class IskakINO_WS_Frame {
public:
    static size_t createHeader(uint8_t* headerBuf, IskakWSOpcode opcode, size_t payloadLen, bool mask = false, const uint8_t* maskKey = nullptr) {
        size_t hIdx = 0;
        // FIN bit (0x80) | Opcode
        headerBuf[hIdx++] = 0x80 | ((uint8_t)opcode & 0x0F);

        uint8_t maskBit = mask ? 0x80 : 0x00;

        if (payloadLen <= 125) {
            headerBuf[hIdx++] = maskBit | (uint8_t)payloadLen;
        } else if (payloadLen <= 65535) {
            headerBuf[hIdx++] = maskBit | 126;
            headerBuf[hIdx++] = (uint8_t)(payloadLen >> 8);
            headerBuf[hIdx++] = (uint8_t)(payloadLen & 0xFF);
        } else {
            headerBuf[hIdx++] = maskBit | 127;
            for (int i = 7; i >= 0; --i) {
                headerBuf[hIdx++] = (uint8_t)((uint64_t)payloadLen >> (i * 8));
            }
        }

        if (mask && maskKey) {
            for (int i = 0; i < 4; ++i) {
                headerBuf[hIdx++] = maskKey[i];
            }
        }

        return hIdx;
    }

    static void unmask(uint8_t* payload, size_t len, const uint8_t maskKey[4]) {
        for (size_t i = 0; i < len; ++i) {
            payload[i] ^= maskKey[i % 4];
        }
    }

    static bool isControlOpcode(IskakWSOpcode op) {
        return ((uint8_t)op & 0x08) != 0;
    }

    template <typename SendPongFn>
    static bool processIncoming(Stream& stream,
                                IskakWSParserState& st,
                                uint8_t* rxBuf,
                                size_t bufCap,
                                size_t& rxLen,
                                bool requireMasked,
                                uint8_t clientId,
                                IskakWSEventCallback cb,
                                SendPongFn sendPongFn) {
        while (stream.available() > 0) {
            if (st.stage == IskakWSFrameStage::HEADER_BASE) {
                while (st.hdrPos < 2 && stream.available() > 0) {
                    int b = stream.read();
                    if (b < 0) return true;
                    st.hdrBuf[st.hdrPos++] = (uint8_t)b;
                }
                if (st.hdrPos < 2) return true;

                uint8_t b1 = st.hdrBuf[0];
                uint8_t b2 = st.hdrBuf[1];
                st.fin = (b1 & 0x80) != 0;
                st.opcode = (IskakWSOpcode)(b1 & 0x0F);
                st.masked = (b2 & 0x80) != 0;
                uint64_t len7 = b2 & 0x7F;

                if (requireMasked && !st.masked) {
                    return false; // RFC 6455: client->server wajib masked
                }
                if (isControlOpcode(st.opcode) && (!st.fin || len7 > 125)) {
                    return false; // Control frame tidak boleh terfragmentasi / > 125B
                }

                st.hdrPos = 0;
                if (len7 == 126) {
                    st.stage = IskakWSFrameStage::HEADER_EXT16;
                } else if (len7 == 127) {
                    st.stage = IskakWSFrameStage::HEADER_EXT64;
                } else {
                    st.payloadRemaining = len7;
                    st.stage = st.masked ? IskakWSFrameStage::HEADER_MASK : IskakWSFrameStage::PAYLOAD;
                }
            } else if (st.stage == IskakWSFrameStage::HEADER_EXT16) {
                while (st.hdrPos < 2 && stream.available() > 0) {
                    int b = stream.read();
                    if (b < 0) return true;
                    st.hdrBuf[st.hdrPos++] = (uint8_t)b;
                }
                if (st.hdrPos < 2) return true;
                st.payloadRemaining = ((uint64_t)st.hdrBuf[0] << 8) | st.hdrBuf[1];
                st.hdrPos = 0;
                st.stage = st.masked ? IskakWSFrameStage::HEADER_MASK : IskakWSFrameStage::PAYLOAD;
            } else if (st.stage == IskakWSFrameStage::HEADER_EXT64) {
                while (st.hdrPos < 8 && stream.available() > 0) {
                    int b = stream.read();
                    if (b < 0) return true;
                    st.hdrBuf[st.hdrPos++] = (uint8_t)b;
                }
                if (st.hdrPos < 8) return true;
                uint64_t pLen = 0;
                for (int i = 0; i < 8; i++) pLen = (pLen << 8) | st.hdrBuf[i];
                st.payloadRemaining = pLen;
                st.hdrPos = 0;
                st.stage = st.masked ? IskakWSFrameStage::HEADER_MASK : IskakWSFrameStage::PAYLOAD;
            } else if (st.stage == IskakWSFrameStage::HEADER_MASK) {
                while (st.hdrPos < 4 && stream.available() > 0) {
                    int b = stream.read();
                    if (b < 0) return true;
                    st.maskKey[st.hdrPos++] = (uint8_t)b;
                }
                if (st.hdrPos < 4) return true;
                st.hdrPos = 0;
                st.stage = IskakWSFrameStage::PAYLOAD;
            }

            if (st.stage == IskakWSFrameStage::PAYLOAD) {
                bool ctrl = isControlOpcode(st.opcode);
                if (!ctrl) {
                    if (st.frameBytesRead == 0) {
                        if (st.opcode == IskakWSOpcode::CONTINUATION) {
                            if (!st.inFragment) return false;
                        } else if (st.opcode == IskakWSOpcode::TEXT || st.opcode == IskakWSOpcode::BINARY) {
                            if (st.inFragment) return false;
                            rxLen = 0;
                            st.msgOpcode = st.opcode;
                        } else {
                            return false; // opcode tidak dikenal
                        }
                        st.frameStartOffset = rxLen;
                    }
                    if (bufCap <= 1 || rxLen >= bufCap - 1 || st.payloadRemaining > (uint64_t)(bufCap - 1 - rxLen)) {
                        // Payload melebihi kapasitas buffer -> buang seluruh frame, jangan kirim parsial
                        rxLen = 0;
                        st.inFragment = false;
                        st.stage = IskakWSFrameStage::DISCARD;
                        continue;
                    }
                    while (st.payloadRemaining > 0 && stream.available() > 0) {
                        int b = stream.read();
                        if (b < 0) return true;
                        uint8_t val = (uint8_t)b;
                        if (st.masked) val ^= st.maskKey[st.frameBytesRead % 4];
                        rxBuf[rxLen++] = val;
                        st.frameBytesRead++;
                        st.payloadRemaining--;
                    }
                    if (st.payloadRemaining > 0) return true;

                    if (!st.fin) {
                        st.inFragment = true;
                        st.resetFrame();
                        continue;
                    }
                    st.inFragment = false;
                    rxBuf[rxLen] = '\0';
                    IskakWSOpcode finalOp = st.msgOpcode;
                    size_t finalLen = rxLen;
                    rxLen = 0;
                    st.resetFrame();
                    if (cb) {
                        if (finalOp == IskakWSOpcode::TEXT) cb(clientId, IskakWSEvent::TEXT, rxBuf, finalLen);
                        else if (finalOp == IskakWSOpcode::BINARY) cb(clientId, IskakWSEvent::BINARY, rxBuf, finalLen);
                    }
                } else {
                    if (st.payloadRemaining > 125) return false;
                    while (st.payloadRemaining > 0 && stream.available() > 0) {
                        int b = stream.read();
                        if (b < 0) return true;
                        uint8_t val = (uint8_t)b;
                        if (st.masked) val ^= st.maskKey[st.frameBytesRead % 4];
                        st.ctrlBuf[st.ctrlLen++] = val;
                        st.frameBytesRead++;
                        st.payloadRemaining--;
                    }
                    if (st.payloadRemaining > 0) return true;

                    st.ctrlBuf[st.ctrlLen] = '\0';
                    IskakWSOpcode op = st.opcode;
                    size_t cLen = st.ctrlLen;
                    if (op == IskakWSOpcode::PING) {
                        sendPongFn(st.ctrlBuf, cLen);
                        if (cb) cb(clientId, IskakWSEvent::PING, st.ctrlBuf, cLen);
                    } else if (op == IskakWSOpcode::PONG) {
                        if (cb) cb(clientId, IskakWSEvent::PONG, st.ctrlBuf, cLen);
                    } else if (op == IskakWSOpcode::CLOSE) {
                        st.resetAll();
                        return false;
                    }
                    st.resetFrame();
                }
            } else if (st.stage == IskakWSFrameStage::DISCARD) {
                while (st.payloadRemaining > 0 && stream.available() > 0) {
                    if (stream.read() < 0) return true;
                    st.payloadRemaining--;
                }
                if (st.payloadRemaining > 0) return true;
                st.resetFrame();
                if (cb) cb(clientId, IskakWSEvent::ERROR, nullptr, 0);
            }
        }
        return true;
    }
};

#endif // defined(ISKAKINO_HAS_WIFI)
#endif // ISKAKINO_WS_FRAME_H
