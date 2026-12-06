// E6: minirv NPC 仿真环境（128MB 主存 @ 0x80000000，支持命令行装载 .bin 与 ebreak 退出码）
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "Vtop.h"
#include "Vtop__Dpi.h"
#include "Vtop___024root.h"

#ifdef ENABLE_TRACE
#include "verilated_vcd_c.h"
#define STR_HELPER(x) #x
#define STR(x) STR_HELPER(x)
static VerilatedVcdC *tfp = nullptr;
static vluint64_t sim_time = 0;
#endif

static constexpr uint32_t PMEM_BASE = 0x80000000u;
static constexpr uint32_t PMEM_SIZE = 128u * 1024u * 1024u; // 128 MB

static uint8_t *pmem = nullptr;
static Vtop dut;
static bool npc_halted = false;
static uint64_t cycle_cnt = 0;

static inline bool in_pmem(uint32_t addr) {
  return (addr >= PMEM_BASE) && (addr - PMEM_BASE < PMEM_SIZE);
}

// ======================== DPI-C 接口实现 ========================
extern "C" int pmem_read(int raddr) {
  uint32_t addr = static_cast<uint32_t>(raddr) & ~0x3u;
  if (!in_pmem(addr)) {
    return 0;
  }
  uint32_t val = 0;
  std::memcpy(&val, pmem + (addr - PMEM_BASE), sizeof(uint32_t));
  return static_cast<int>(val);
}

extern "C" void pmem_write(int waddr, int wdata, char wmask) {
  uint32_t addr = static_cast<uint32_t>(waddr) & ~0x3u;
  if (!in_pmem(addr)) {
    std::fprintf(stderr, "[NPC] pmem_write out of range: addr=0x%08x pc=0x%08x\n",
                 static_cast<uint32_t>(waddr), dut.pc);
    std::exit(1);
  }
  uint8_t *base = pmem + (addr - PMEM_BASE);
  uint32_t wd = static_cast<uint32_t>(wdata);
  for (int i = 0; i < 4; i++) {
    if ((static_cast<unsigned char>(wmask) >> i) & 1u) {
      base[i] = static_cast<uint8_t>((wd >> (i * 8)) & 0xffu);
    }
  }
}

extern "C" void npc_ebreak() {
  npc_halted = true;
}

// ======================== 程序装载与时钟驱动 ========================
static size_t load_bin(const char *path) {
  FILE *fp = std::fopen(path, "rb");
  if (!fp) {
    std::fprintf(stderr, "[NPC] Cannot open image file: %s\n", path);
    std::exit(1);
  }
  std::fseek(fp, 0, SEEK_END);
  long sz = std::ftell(fp);
  assert(sz > 0 && static_cast<uint64_t>(sz) <= PMEM_SIZE);
  std::fseek(fp, 0, SEEK_SET);
  size_t nread = std::fread(pmem, 1, static_cast<size_t>(sz), fp);
  assert(nread == static_cast<size_t>(sz));
  std::fclose(fp);
  return nread;
}

static void single_cycle() {
  dut.clk = 0; dut.eval();
#ifdef ENABLE_TRACE
  if (tfp) tfp->dump(sim_time++);
#endif
  dut.clk = 1; dut.eval();
#ifdef ENABLE_TRACE
  if (tfp) tfp->dump(sim_time++);
#endif
  cycle_cnt++;
}

static void reset_cpu(int n) {
  dut.rst = 1;
  while (n-- > 0) single_cycle();
  dut.rst = 0;
  dut.eval();
  cycle_cnt = 0;
}

int main(int argc, char **argv) {
  const char *img_path = nullptr;
  uint64_t max_cycles = 0; // 0 表示不限制拍数
  bool trace_inst = false;

  for (int i = 1; i < argc; i++) {
    if (std::strncmp(argv[i], "--max-cycles=", 13) == 0) {
      max_cycles = std::strtoull(argv[i] + 13, nullptr, 10);
    } else if (std::strcmp(argv[i], "--trace-inst") == 0) {
      trace_inst = true;
    } else {
      img_path = argv[i];
    }
  }

  if (!img_path) {
    std::fprintf(stderr, "Usage: %s [--max-cycles=N] [--trace-inst] <image.bin>\n", argv[0]);
    return 1;
  }

  pmem = static_cast<uint8_t *>(std::calloc(1, PMEM_SIZE));
  assert(pmem != nullptr);

  size_t img_size = load_bin(img_path);
  std::printf("[NPC] Loaded %s (%zu bytes) at 0x%08x\n", img_path, img_size, PMEM_BASE);

#ifdef ENABLE_TRACE
  Verilated::traceEverOn(true);
  tfp = new VerilatedVcdC;
  dut.trace(tfp, 99);
  tfp->open(STR(WAVE_PATH));
#endif

  npc_halted = false;
  reset_cpu(10);

  auto &rf = dut.rootp->top__DOT__u_rf__DOT__rf;

  while (!npc_halted) {
    if (max_cycles != 0 && cycle_cnt >= max_cycles) {
      std::printf("[NPC] Reached max-cycles=%llu at PC=0x%08x inst=0x%08x (a0=%u)\n",
                  static_cast<unsigned long long>(max_cycles), dut.pc, dut.inst, rf[10]);
      break;
    }
    uint32_t cur_pc   = dut.pc;
    uint32_t cur_inst = dut.inst;
    single_cycle();
    if (trace_inst) {
      std::printf("cyc=%llu PC=0x%08x inst=0x%08x -> PC=0x%08x | sp=0x%08x ra=0x%08x a0=0x%08x\n",
                  static_cast<unsigned long long>(cycle_cnt), cur_pc, cur_inst, dut.pc,
                  rf[2], rf[1], rf[10]);
    }
  }

#ifdef ENABLE_TRACE
  tfp->close();
  delete tfp;
#endif

  int exit_code = 0;
  if (npc_halted) {
    uint32_t halt_ret = rf[10]; // a0
    if (halt_ret == 0u) {
      std::printf("\033[1;32m[NPC] HIT GOOD TRAP\033[0m at pc = 0x%08x (cycles = %llu)\n",
                  dut.pc, static_cast<unsigned long long>(cycle_cnt));
      exit_code = 0;
    } else {
      std::printf("\033[1;31m[NPC] HIT BAD TRAP\033[0m at pc = 0x%08x (a0 = %u, cycles = %llu)\n",
                  dut.pc, halt_ret, static_cast<unsigned long long>(cycle_cnt));
      exit_code = 1;
    }
  }

  std::free(pmem);
  return exit_code;
}
