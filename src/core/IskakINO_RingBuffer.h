/*
 * src/core/IskakINO_RingBuffer.h
 * Circular FIFO Ring Buffer zero-heap (alokasi statis berbasis template).
 *
 * Sangat berguna untuk antrean stream byte UART/Serial, buffer sensor data,
 * komunikasi antar interupsi/task, dan pipeline pengolahan data tanpa malloc().
 */

#ifndef ISKAKINO_RINGBUFFER_H
#define ISKAKINO_RINGBUFFER_H

#include <Arduino.h>

template <typename T, size_t Capacity = 32>
class IskakINO_RingBuffer {
    static_assert(Capacity > 0, "IskakINO_RingBuffer Capacity must be > 0");
  public:
    IskakINO_RingBuffer() : _head(0), _tail(0), _count(0) {}

    // Memasukkan satu item ke antrean. Return false jika antrean penuh.
    bool push(const T& item) {
        _lock();
        if (_count >= Capacity) {
            _unlock();
            return false;
        }
        _buffer[_tail] = item;
        _tail = (_tail + 1) % Capacity;
        _count++;
        _unlock();
        return true;
    }

    // Mengambil satu item dari antrean ke outItem. Return false jika antrean kosong.
    bool pop(T& outItem) {
        _lock();
        if (_count == 0) {
            _unlock();
            return false;
        }
        outItem = _buffer[_head];
        _head = (_head + 1) % Capacity;
        _count--;
        _unlock();
        return true;
    }

    // Mengambil satu item tanpa menyalin ke argumen luar
    bool pop() {
        _lock();
        if (_count == 0) {
            _unlock();
            return false;
        }
        _head = (_head + 1) % Capacity;
        _count--;
        _unlock();
        return true;
    }

    // Mengintip item terdepan tanpa menghapusnya dari antrean
    bool peek(T& outItem) const {
        _lock();
        if (_count == 0) {
            _unlock();
            return false;
        }
        outItem = _buffer[_head];
        _unlock();
        return true;
    }

    // Mengintip item terdepan secara langsung (pastikan !isEmpty() sebelum memanggil)
    T peek() const {
        _lock();
        if (_count == 0) {
            _unlock();
            return T();
        }
        T item = _buffer[_head];
        _unlock();
        return item;
    }

    // Mengintip item pada indeks offset relatif dari depan antrean (0 = terdepan)
    bool peekAt(size_t index, T& outItem) const {
        _lock();
        if (index >= _count) {
            _unlock();
            return false;
        }
        size_t actualIdx = (_head + index) % Capacity;
        outItem = _buffer[actualIdx];
        _unlock();
        return true;
    }

    // Jumlah item yang saat ini ada di antrean
    inline size_t count() const {
        _lock();
        size_t c = _count;
        _unlock();
        return c;
    }
    inline size_t available() const { return count(); }

    // Kapasitas maksimum buffer
    inline constexpr size_t capacity() const { return Capacity; }

    // Sisa slot kosong yang masih dapat diisi
    inline size_t freeSpace() const { return (Capacity - count()); }

    inline bool isEmpty() const { return (count() == 0); }
    inline bool isFull() const { return (count() >= Capacity); }

    // Mengosongkan seluruh antrean seketika
    void clear() {
        _lock();
        _head = 0;
        _tail = 0;
        _count = 0;
        _unlock();
    }

  private:
    inline void _lock() const {
#if defined(ESP32)
        if (xPortInIsrContext()) {
            portENTER_CRITICAL_ISR(&_mux);
        } else {
            portENTER_CRITICAL(&_mux);
        }
#else
        noInterrupts();
#endif
    }

    inline void _unlock() const {
#if defined(ESP32)
        if (xPortInIsrContext()) {
            portEXIT_CRITICAL_ISR(&_mux);
        } else {
            portEXIT_CRITICAL(&_mux);
        }
#else
        interrupts();
#endif
    }

    T               _buffer[Capacity];
    volatile size_t _head;
    volatile size_t _tail;
    volatile size_t _count;
#if defined(ESP32)
    mutable portMUX_TYPE _mux = portMUX_INITIALIZER_UNLOCKED;
#endif
};

#endif // ISKAKINO_RINGBUFFER_H
