// E6 uses E5's minirv instruction semantics with a separate program image and RAM.
#include "minirv_ref.h"

#include <algorithm>

MinirvRef::MinirvRef(const uint8_t *image, std::size_t image_size, uint32_t base,
                     std::size_t memory_size)
    : pc(base), base(base), memory(memory_size) {
    std::copy_n(image, image_size, memory.begin());
}

bool MinirvRef::contains(uint32_t addr) const {
    return addr >= base && addr - base < memory.size();
}

uint32_t MinirvRef::read_word(uint32_t addr) const {
    uint32_t word = 0;
    for (unsigned byte = 0; byte < 4; ++byte) {
        word |= uint32_t(memory[addr - base + byte]) << (8 * byte);
    }
    return word;
}

static uint32_t sext12(uint32_t imm) {
    return (imm & 0x800u) ? (imm | 0xfffff000u) : imm;
}

const char *MinirvRef::step(uint32_t &inst, const mmio::Read &device_read) {
    store = {};
    if ((pc & 3u) || !contains(pc) || !contains(pc + 3)) {
        return "invalid reference instruction address";
    }

    inst = read_word(pc);
    const unsigned opcode = inst & 0x7fu;
    const unsigned rd = (inst >> 7) & 31u;
    const unsigned funct3 = (inst >> 12) & 7u;
    const unsigned rs1 = (inst >> 15) & 31u;
    const unsigned rs2 = (inst >> 20) & 31u;
    const uint32_t imm_i = sext12(inst >> 20);
    const uint32_t imm_s = sext12(((inst >> 25) << 5) | rd);

    if ((opcode != 0x23 && opcode != 0x73 && rd >= regs.size()) ||
        (opcode != 0x37 && opcode != 0x73 && rs1 >= regs.size()) ||
        ((opcode == 0x23 || opcode == 0x33) && rs2 >= regs.size())) {
        return "reference register outside x0-x15";
    }

    uint32_t next_pc = pc + 4;
    uint32_t result = 0;
    switch (opcode) {
    case 0x03: { // lw, lbu
        const uint32_t addr = regs[rs1] + imm_i;
        if (mmio::is_read_register(addr) && (funct3 == 2 || funct3 == 4)) {
            if (device_read.addr != addr) return "MMIO read address differs";
            result = funct3 == 2 ? device_read.value : uint8_t(device_read.value);
        } else if (funct3 == 2 && !(addr & 3u) && contains(addr) && contains(addr + 3)) {
            result = read_word(addr);
        } else if (funct3 == 4 && contains(addr)) {
            result = memory[addr - base];
        } else {
            return "invalid reference load";
        }
        break;
    }
    case 0x23: { // sw, sb
        const uint32_t addr = regs[rs1] + imm_s;
        const uint32_t data = regs[rs2];
        if (funct3 == 0 && addr == mmio::uart_data) {
            store = {addr, 1, uint8_t(data)};
        } else if (funct3 == 2 && !(addr & 3u) && contains(addr) && contains(addr + 3)) {
            for (unsigned byte = 0; byte < 4; ++byte) {
                memory[addr - base + byte] = uint8_t(data >> (8 * byte));
            }
            store = {addr, 0x0f};
        } else if (funct3 == 0 && contains(addr)) {
            memory[addr - base] = uint8_t(data);
            store = {addr & ~3u, uint8_t(1u << (addr & 3u))};
        } else {
            return "invalid reference store";
        }
        pc = next_pc;
        return nullptr;
    }
    case 0x33: // add
        if (funct3 != 0 || (inst >> 25) != 0) return "unsupported register operation";
        result = regs[rs1] + regs[rs2];
        break;
    case 0x13: // addi
        if (funct3 != 0) return "unsupported immediate operation";
        result = regs[rs1] + imm_i;
        break;
    case 0x37: // lui
        result = inst & 0xfffff000u;
        break;
    case 0x67: // jalr
        if (funct3 != 0) return "invalid jalr";
        result = next_pc;
        next_pc = (regs[rs1] + imm_i) & ~1u;
        break;
    case 0x73: // ebreak
        if (inst != 0x00100073u) return "unsupported system instruction";
        halted = true;
        return nullptr;
    default:
        return "unsupported minirv instruction";
    }

    if (rd != 0) regs[rd] = result;
    pc = next_pc;
    return nullptr;
}
