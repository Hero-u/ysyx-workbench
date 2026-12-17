#pragma once

#include "mmio.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

struct MinirvStore {
    uint32_t addr = 0;
    uint8_t mask = 0;
    uint8_t uart_byte = 0;
};

class MinirvRef {
public:
    MinirvRef(const uint8_t *image, std::size_t image_size, uint32_t base, std::size_t memory_size);

    uint32_t read_word(uint32_t addr) const;
    const char *step(uint32_t &inst, const mmio::Read &device_read);

    uint32_t pc;
    std::array<uint32_t, 16> regs{};
    bool halted = false;
    MinirvStore store;

private:
    bool contains(uint32_t addr) const;

    uint32_t base;
    std::vector<uint8_t> memory;
};
