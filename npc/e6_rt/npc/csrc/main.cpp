#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef TOP_NAME
#if __has_include("Vtop.h")
#define E6_FULL_NPC
#include "Vtop.h"
#include "Vtop__Dpi.h"
#include "Vtop___024root.h"
#include "minirv_ref.h"
#include "mmio.h"
#include <chrono>
#include <cmath>
#include <memory>
#else
#include "Vifu.h"
#include "Vifu__Dpi.h"
#endif
#endif

static const uint32_t pmem_base = 0x80000000u;
static unsigned char pmem[128u * 1024u * 1024u];

static uint32_t read_word(const unsigned char *bytes) {
    // Little-endian instructions put the least significant byte first.
    return (uint32_t)bytes[0] | ((uint32_t)bytes[1] << 8) |
           ((uint32_t)bytes[2] << 16) | ((uint32_t)bytes[3] << 24);
}

#ifdef TOP_NAME
extern "C" int pmem_read(int raddr) {
    const uint32_t addr = (uint32_t)raddr & ~3u;
    const uint32_t offset = addr - pmem_base;
    if (addr < pmem_base || offset > sizeof pmem - sizeof(uint32_t)) {
        return 0;
    }
    return (int)read_word(pmem + offset);
}

#ifdef E6_FULL_NPC
static bool npc_halted = false;
static bool record_stores = false;
static MinirvStore npc_store;
static unsigned npc_store_count;
static mmio::Read npc_mmio_read;
static std::chrono::steady_clock::time_point simulation_start;
static uint64_t npc_cycles;
static uint64_t timer_frequency_hz;

static uint64_t get_time() {
    if (timer_frequency_hz != 0) {
        return (uint64_t)((__uint128_t)npc_cycles * 1000000u / timer_frequency_hz);
    }
    const auto elapsed = std::chrono::steady_clock::now() - simulation_start;
    return (uint64_t)std::chrono::duration_cast<std::chrono::microseconds>(elapsed).count();
}

static uint32_t sample_mmio(uint32_t addr) {
    if (addr == mmio::uart_status) {
        return (rand() & 7) == 0 ? 1u : 0u;
    }
    const uint64_t us = get_time();
    return addr == mmio::timer_hi ? (uint32_t)(us >> 32) : (uint32_t)us;
}

extern "C" int pmem_read_data(int raddr, svBit read_clk) {
    const uint32_t addr = (uint32_t)raddr;
    if (!mmio::is_read_register(addr)) {
        return pmem_read(raddr);
    }
    if (!read_clk && npc_mmio_read.addr != addr) {
        npc_mmio_read = {addr, sample_mmio(addr)};
    }
    return npc_mmio_read.addr == addr ? (int)npc_mmio_read.value : 0;
}

extern "C" void pmem_write(int waddr, int wdata, char wmask) {
    const uint32_t addr = (uint32_t)waddr & ~3u;
    const uint32_t data = (uint32_t)wdata;
    const unsigned char mask = (unsigned char)wmask;
    if (record_stores) {
        npc_store = {addr, mask, (uint8_t)data};
        ++npc_store_count;
    }
    if ((uint32_t)waddr == mmio::uart_data && mask == 1) {
        fputc((uint8_t)data, stderr);
        return;
    }

    const uint32_t offset = addr - pmem_base;
    if (addr < pmem_base || offset > sizeof pmem - sizeof(uint32_t)) {
        fprintf(stderr, "[NPC] Unmapped write at 0x%08" PRIx32 "\n", (uint32_t)waddr);
        exit(EXIT_FAILURE);
    }

    for (unsigned byte = 0; byte < 4; ++byte) {
        if (mask & (1u << byte)) {
            pmem[offset + byte] = (unsigned char)(data >> (8 * byte));
        }
    }
}

extern "C" void npc_ebreak(void) {
    npc_halted = true;
}

static bool check_step(const Vtop &dut, MinirvRef &ref, uint32_t npc_pc, uint32_t npc_inst,
                       const mmio::Read &device_read) {
    if (npc_pc != ref.pc) {
        fprintf(stderr, "[DiffTest] current PC NPC=0x%08" PRIx32 " REF=0x%08" PRIx32 "\n",
                npc_pc, ref.pc);
        return false;
    }
    uint32_t ref_inst = 0;
    const char *error = ref.step(ref_inst, device_read);
    if (error) {
        fprintf(stderr, "[DiffTest] %s\n", error);
        return false;
    }
    if (npc_inst != ref_inst) {
        fprintf(stderr, "[DiffTest] instruction NPC=0x%08" PRIx32 " REF=0x%08" PRIx32 "\n",
                npc_inst, ref_inst);
        return false;
    }
    if (dut.pc != ref.pc || npc_halted != ref.halted) {
        fprintf(stderr, "[DiffTest] next PC NPC=0x%08" PRIx32 " REF=0x%08" PRIx32
                        ", halted NPC=%d REF=%d\n", dut.pc, ref.pc, npc_halted, ref.halted);
        return false;
    }

    const auto &rf = dut.rootp->top__DOT__u_npc__DOT__u_rf__DOT__rf;
    // x0 is hardwired to zero in the register file's read ports.
    for (unsigned reg = 1; reg < ref.regs.size(); ++reg) {
        if (rf[reg] != ref.regs[reg]) {
            fprintf(stderr, "[DiffTest] x%u NPC=0x%08" PRIx32 " REF=0x%08" PRIx32 "\n",
                    reg, rf[reg], ref.regs[reg]);
            return false;
        }
    }

    const unsigned expected_writes = ref.store.mask == 0 ? 0u : 1u;
    if (npc_store_count != expected_writes ||
        npc_store.addr != ref.store.addr || npc_store.mask != ref.store.mask) {
        fprintf(stderr, "[DiffTest] store address/mask NPC=0x%08" PRIx32 "/0x%02x"
                        " REF=0x%08" PRIx32 "/0x%02x (NPC writes=%u)\n",
                npc_store.addr, unsigned(npc_store.mask), ref.store.addr,
                unsigned(ref.store.mask), npc_store_count);
        return false;
    }
    if (ref.store.addr == mmio::uart_data) {
        if (npc_store.uart_byte != ref.store.uart_byte) {
            fprintf(stderr, "[DiffTest] UART byte NPC=0x%02x REF=0x%02x\n",
                    unsigned(npc_store.uart_byte), unsigned(ref.store.uart_byte));
            return false;
        }
    } else if (ref.store.mask != 0) {
        const uint32_t npc_word = read_word(pmem + (ref.store.addr - pmem_base));
        const uint32_t ref_word = ref.read_word(ref.store.addr);
        if (npc_word != ref_word) {
            fprintf(stderr, "[DiffTest] memory at 0x%08" PRIx32 " NPC=0x%08" PRIx32
                            " REF=0x%08" PRIx32 "\n", ref.store.addr, npc_word, ref_word);
            return false;
        }
    }
    return true;
}

static int run_npc(bool trace_inst, bool difftest, size_t image_size) {
    std::unique_ptr<MinirvRef> ref;
    if (difftest) {
        ref = std::make_unique<MinirvRef>(pmem, image_size, pmem_base, sizeof pmem);
    }
    record_stores = difftest;

    Vtop dut;
    npc_cycles = 0;
    if (timer_frequency_hz != 0) {
        printf("[NPC] Timer frequency: %" PRIu64 " Hz\n", timer_frequency_hz);
    }
    simulation_start = std::chrono::steady_clock::now();
    dut.rst = 1;
    dut.clk = 0;
    dut.eval();
    dut.clk = 1;
    dut.eval();
    dut.clk = 0;
    dut.rst = 0;
    dut.eval();

    while (!npc_halted) {
        const uint32_t pc = dut.pc;
        const uint32_t inst = dut.inst;
        if (trace_inst) {
            printf("cycle=%" PRIu64 " PC=0x%08" PRIx32 " inst=0x%08" PRIx32 "\n",
                   npc_cycles + 1, pc, inst);
        }
        if (ref) {
            npc_store = {};
            npc_store_count = 0;
        }
        const mmio::Read device_read = npc_mmio_read;
        dut.clk = 1;
        dut.eval();
        ++npc_cycles;
        // Retain this instruction's sample for DiffTest and allow the next low phase to sample again.
        npc_mmio_read = {};
        dut.clk = 0;
        dut.eval();
        if (ref && !check_step(dut, *ref, pc, inst, device_read)) {
            fprintf(stderr, "[DiffTest] mismatch at cycle=%" PRIu64 " PC=0x%08" PRIx32
                            " inst=0x%08" PRIx32 "\n", npc_cycles, pc, inst);
            dut.final();
            return EXIT_FAILURE;
        }
    }

    if (ref) printf("[DiffTest] matched %" PRIu64 " instructions\n", npc_cycles);
    const uint32_t a0 = dut.rootp->top__DOT__u_npc__DOT__u_rf__DOT__rf[10];
    printf("[NPC] %s at PC=0x%08" PRIx32 " (a0=%" PRIu32 ", cycles=%" PRIu64 ")\n",
           a0 == 0 ? "HIT GOOD TRAP" : "HIT BAD TRAP", dut.pc, a0, npc_cycles);
    dut.final();
    return a0 == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
#else
static int check_ifu(void) {
    Vifu dut;
    dut.rst = 1;
    dut.clk = 0;
    dut.next_pc = pmem_base + 4;
    dut.eval();
    dut.clk = 1;
    dut.eval();
    printf("Reset edge: PC=0x%08" PRIx32 "\n", dut.pc);

    dut.clk = 0;
    dut.rst = 0;
    dut.eval();
    printf("First fetch: PC=0x%08" PRIx32 " inst=0x%08" PRIx32 "\n", dut.pc, dut.inst);

    const uint32_t expected_inst = read_word(pmem);
    if (dut.pc != pmem_base || dut.inst != expected_inst) {
        fprintf(stderr, "Expected PC=0x%08" PRIx32 " inst=0x%08" PRIx32 "\n",
                pmem_base, expected_inst);
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
#endif
#endif

int main(int argc, char *argv[]) {
    const char *program = argv[0];
    int image_arg = 1;
#ifdef E6_FULL_NPC
    bool trace_inst = false;
    bool difftest = false;
    for (; image_arg < argc; ++image_arg) {
        if (strcmp(argv[image_arg], "--trace-inst") == 0) {
            trace_inst = true;
        } else if (strcmp(argv[image_arg], "--difftest") == 0) {
            difftest = true;
        } else if (strncmp(argv[image_arg], "--freq-mhz=", 11) == 0) {
            const char *arg = argv[image_arg] + 11;
            char *end;
            const double hz = strtod(arg, &end) * 1000000.0;
            if (end == arg || *end != '\0' || !std::isfinite(hz) || hz < 1.0 || hz > 1.0e12) {
                fprintf(stderr, "%s: invalid clock frequency in MHz\n", argv[image_arg]);
                return EXIT_FAILURE;
            }
            timer_frequency_hz = (uint64_t)(hz + 0.5);
        } else {
            break;
        }
    }
#endif
    const int image_arg_count = argc - image_arg;
    if (image_arg_count != 1 && (image_arg_count != 2 || image_arg != 1)) {
        fprintf(stderr, "Usage: %s IMAGE.bin [PC]\n", program);
#ifdef E6_FULL_NPC
        fprintf(stderr, "       %s [--trace-inst] [--difftest] [--freq-mhz=MHz] IMAGE.bin\n", program);
#endif
        return EXIT_FAILURE;
    }

    uint32_t pc = pmem_base;
    if (image_arg_count == 2) {
        const char *pc_arg = argv[image_arg + 1];
        char *end;
        long long address = strtoll(pc_arg, &end, 0);
        if (end == pc_arg || *end != '\0' ||
            address < pmem_base || address > UINT32_MAX || (address & 3) != 0) {
            fprintf(stderr, "%s: expected an aligned PC at or above 0x%08" PRIx32 "\n",
                    pc_arg, pmem_base);
            return EXIT_FAILURE;
        }
        pc = (uint32_t)address;
    }

    const char *path = argv[image_arg];
    FILE *image = fopen(path, "rb");
    if (image == NULL) {
        perror(path);
        return EXIT_FAILURE;
    }

    // Each element is one byte, so fread returns the number of bytes read.
    size_t image_size = fread(pmem, 1, sizeof pmem, image);
    int too_large = image_size == sizeof pmem && fgetc(image) != EOF;
    int read_error = ferror(image);
    fclose(image);

    if (read_error || too_large) {
        fprintf(stderr, "%s: %s\n", path,
                read_error ? "could not read image" : "image exceeds simulated memory");
        return EXIT_FAILURE;
    }

    const uint32_t offset = pc - pmem_base;
    if (image_size < sizeof(uint32_t) || offset > image_size - sizeof(uint32_t)) {
        fprintf(stderr, "%s: no complete instruction at PC 0x%08" PRIx32 "\n", path, pc);
        return EXIT_FAILURE;
    }

#ifdef TOP_NAME
    if (image_arg_count == 1) {
#ifdef E6_FULL_NPC
        printf("[NPC] Loaded %zu bytes at 0x%08" PRIx32 "\n", image_size, pmem_base);
        return run_npc(trace_inst, difftest, image_size);
#else
        return check_ifu();
#endif
    }
#endif

    const unsigned char *bytes = pmem + offset;
    if (image_arg_count == 1) {
        printf("%02x %02x %02x %02x\n", (unsigned int)bytes[0],
               (unsigned int)bytes[1], (unsigned int)bytes[2], (unsigned int)bytes[3]);
    } else {
        printf("PC=0x%08" PRIx32 " offset=%" PRIu32 " inst=0x%08" PRIx32 "\n",
               pc, offset, read_word(bytes));
    }
    return EXIT_SUCCESS;
}
