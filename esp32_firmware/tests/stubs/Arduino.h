#ifndef TEST_STUB_ARDUINO_H
#define TEST_STUB_ARDUINO_H

#include <stdint.h>

class TestSerial {
public:
    template <typename... Args>
    void printf(const char*, Args...) {}

    void println(const char* = "") {}
};

extern TestSerial Serial;

#endif
