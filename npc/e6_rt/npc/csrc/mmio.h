#pragma once

#include <cstdint>

namespace mmio {
inline constexpr uint32_t uart_data = 0x10000000u;
inline constexpr uint32_t uart_status = 0x10000004u;
inline constexpr uint32_t timer_lo = 0x20000000u;
inline constexpr uint32_t timer_hi = 0x20000004u;

inline constexpr bool is_read_register(uint32_t addr) {
    return addr == uart_status || addr == timer_lo || addr == timer_hi;
}

struct Read {
    uint32_t addr = 0;
    uint32_t value = 0;
};
}
