// E5-17: 完整 minirv NPC 仿真驱动（DPI-C pmem_read / pmem_write / npc_ebreak）
// 复跑 minirvEMU 全部测试用例（E5-05 ~ E5-12）并验证 jalr 边界条件
#include <cassert>
#include <cstdint>
#include <cstdio>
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

static constexpr uint32_t MEM_WORDS = 256;
static uint32_t M[MEM_WORDS];
static Vtop dut;
static bool npc_halted = false;

// 装载与 minirvEMU.c 一致的测试程序镜像（每组用例末尾补一条 ebreak 实现自动停机）
static void load_section(uint32_t base_addr, const uint32_t *words, size_t count) {
  assert((base_addr & 0x3u) == 0u);
  uint32_t base_idx = base_addr >> 2;
  assert(base_idx + count <= MEM_WORDS);
  std::memcpy(&M[base_idx], words, count * sizeof(uint32_t));
}

static void load_image() {
  std::memset(M, 0, sizeof(M));

  // E5-05 & E5-12: addi + jalr + ebreak (从 0x00 开始，6 拍在 0x0c 停机)
  static const uint32_t prog_e505[] = {
    0x01400513, // 0x00 <_start>: addi a0, zero, 20
    0x010000e7, // 0x04:          jalr ra, 16(zero) # 10 <fun>
    0x00c000e7, // 0x08:          jalr ra, 12(zero) # c <halt>
    0x00100073, // 0x0c <halt>:   ebreak
    0x00a50513, // 0x10 <fun>:    addi a0, a0, 10
    0x00008067, // 0x14:          jalr zero, 0(ra)
  };
  load_section(0x00u, prog_e505, sizeof(prog_e505) / sizeof(uint32_t));

  // E5-06: 负数立即数 addi (从 0x40 开始)
  static const uint32_t prog_e506[] = {
    0xfff00513, // 0x40: addi a0, zero, -1
    0x80000093, // 0x44: addi ra, zero, -2048
    0xffe50513, // 0x48: addi a0, a0, -2
    0xfff00013, // 0x4c: addi zero, zero, -1
    0x00100073, // 0x50: ebreak
  };
  load_section(0x40u, prog_e506, sizeof(prog_e506) / sizeof(uint32_t));

  // E5-07: add & lui (从 0x60 开始)
  static const uint32_t prog_e507[] = {
    0x12345537, // 0x60: lui  a0, 0x12345
    0xfffff0b7, // 0x64: lui  ra, 0xfffff
    0x00150533, // 0x68: add  a0, a0, ra
    0x00001037, // 0x6c: lui  zero, 1
    0x00150033, // 0x70: add  zero, a0, ra
    0x00100073, // 0x74: ebreak
  };
  load_section(0x60u, prog_e507, sizeof(prog_e507) / sizeof(uint32_t));

  // E5-09: lw & sw (从 0x80 开始)
  static const uint32_t prog_e509[] = {
    0x10000293, // 0x80: addi t0, zero, 0x100
    0x0002a503, // 0x84: lw   a0, 0(t0)       -> 0x12345678
    0x00a2a223, // 0x88: sw   a0, 4(t0)       -> M[0x104/4] = 0x12345678
    0x0042a583, // 0x8c: lw   a1, 4(t0)       -> 0x12345678
    0x0002a003, // 0x90: lw   zero, 0(t0)     -> x0 保持 0
    0x00100073, // 0x94: ebreak
  };
  load_section(0x80u, prog_e509, sizeof(prog_e509) / sizeof(uint32_t));

  // E5-10: lbu 四字节零扩展 (从 0xa0 开始)
  static const uint32_t prog_e510[] = {
    0x10000293, // 0xa0: addi t0, zero, 0x100
    0x0002c503, // 0xa4: lbu  a0, 0(t0)       -> 0x78
    0x0012c583, // 0xa8: lbu  a1, 1(t0)       -> 0x56
    0x0022c603, // 0xac: lbu  a2, 2(t0)       -> 0x34
    0x0032c683, // 0xb0: lbu  a3, 3(t0)       -> 0x12
    0x0002c003, // 0xb4: lbu  zero, 0(t0)     -> x0 保持 0
    0x00100073, // 0xb8: ebreak
  };
  load_section(0xa0u, prog_e510, sizeof(prog_e510) / sizeof(uint32_t));

  // E5-11: sb 逐字节改写 0x12345678 -> 0x90abcdef 再 lw 读回 (从 0xc0 开始)
  static const uint32_t prog_e511[] = {
    0x10000293, // 0xc0: addi t0, zero, 0x100
    0x0002a503, // 0xc4: lw   a0, 0(t0)       -> 0x12345678
    0x09000593, // 0xc8: addi a1, zero, 0x90
    0x00b281a3, // 0xcc: sb   a1, 3(t0)
    0x0ab00593, // 0xd0: addi a1, zero, 0xab
    0x00b28123, // 0xd4: sb   a1, 2(t0)
    0x0cd00593, // 0xd8: addi a1, zero, 0xcd
    0x00b280a3, // 0xdc: sb   a1, 1(t0)
    0x0ef00593, // 0xe0: addi a1, zero, 0xef
    0x00b28023, // 0xe4: sb   a1, 0(t0)
    0x0002a603, // 0xe8: lw   a2, 0(t0)       -> 0x90abcdef
    0x00100073, // 0xec: ebreak
  };
  load_section(0xc0u, prog_e511, sizeof(prog_e511) / sizeof(uint32_t));

  // 数据区（0x100 初始字 0x12345678，0x104 留给 sw 写入）
  static const uint32_t data_init[] = {
    0x12345678, // 0x100
    0x00000000, // 0x104
  };
  load_section(0x100u, data_init, sizeof(data_init) / sizeof(uint32_t));

  // E5-04 边界补充：jalr rd == rs1 且目标地址为奇数（0x124: x1=0x131, jalr x1, -4(x1) -> PC=0x12c, x1=0x128）
  static const uint32_t prog_jalr_edge[] = {
    0x13100093, // 0x120: addi ra, zero, 0x131
    0xffc080e7, // 0x124: jalr ra, -4(ra)     -> target=(0x131-4)&~1=0x12c, ra=0x128
    0x00000013, // 0x128: nop (被跳过)
    0x00100073, // 0x12c: ebreak
  };
  load_section(0x120u, prog_jalr_edge, sizeof(prog_jalr_edge) / sizeof(uint32_t));
}

// ======================== DPI-C 接口实现 ========================
extern "C" int pmem_read(int raddr) {
  uint32_t addr = static_cast<uint32_t>(raddr) & ~0x3u;
  uint32_t idx  = addr >> 2;
  if (idx >= MEM_WORDS) return 0;
  return static_cast<int>(M[idx]);
}

extern "C" void pmem_write(int waddr, int wdata, char wmask) {
  uint32_t addr = static_cast<uint32_t>(waddr) & ~0x3u;
  uint32_t idx  = addr >> 2;
  assert(idx < MEM_WORDS);
  uint32_t val = M[idx];
  uint32_t wd  = static_cast<uint32_t>(wdata);
  for (int i = 0; i < 4; i++) {
    if ((static_cast<unsigned char>(wmask) >> i) & 1u) {
      uint32_t byte_mask = 0xffu << (i * 8);
      val = (val & ~byte_mask) | (wd & byte_mask);
    }
  }
  M[idx] = val;
}

extern "C" void npc_ebreak() {
  npc_halted = true;
}

// ======================== 仿真驱动辅助函数 ========================
static void single_cycle() {
  dut.clk = 0; dut.eval();
#ifdef ENABLE_TRACE
  if (tfp) tfp->dump(sim_time++);
#endif
  dut.clk = 1; dut.eval();
#ifdef ENABLE_TRACE
  if (tfp) tfp->dump(sim_time++);
#endif
}

static void reset_cpu(int n) {
  dut.rst = 1;
  while (n-- > 0) single_cycle();
  dut.rst = 0;
  dut.eval();
}

// 运行位于 entry 的测试程序直至 ebreak 停机；entry != 0 时在 0x00 放一条 jalr zero, entry(zero) 跳入
static int run_case(const char *name, uint32_t entry, bool verbose = false) {
  load_image();
  if (entry != 0u) {
    assert(entry < 0x800u && (entry & 0x3u) == 0u);
    M[0] = (entry << 20) | 0x00000067u; // jalr zero, entry(zero)
  }

  npc_halted = false;
  reset_cpu(5);

  auto &rf = dut.rootp->top__DOT__u_rf__DOT__rf;
  int cyc = 0;
  if (verbose) printf("=== %s (entry=0x%02x) ===\n", name, entry);

  while (!npc_halted) {
    assert(cyc < 200);
    uint32_t cur_pc   = dut.pc;
    uint32_t cur_inst = dut.inst;
    single_cycle();
    cyc++;
    if (verbose) {
      printf("cyc=%d PC=0x%02x inst=0x%08x -> PC=0x%02x | ra=0x%08x a0=0x%08x x0=%u\n",
             cyc, cur_pc, cur_inst, dut.pc, rf[1], rf[10], rf[0]);
    }
  }
  return cyc;
}

int main() {
#ifdef ENABLE_TRACE
  Verilated::traceEverOn(true);
  tfp = new VerilatedVcdC;
  dut.trace(tfp, 99);
  tfp->open(STR(WAVE_PATH));
#endif

  auto &rf = dut.rootp->top__DOT__u_rf__DOT__rf;

  // 1. E5-05 & E5-12: addi + jalr + ebreak（从 0x00 直接启动，无需跳板）
  int cyc = run_case("E5-05/12 _start->fun->halt", 0x00u, true);
  assert(cyc == 6);
  assert(dut.pc == 0x0cu && rf[0] == 0u && rf[1] == 0x0cu && rf[10] == 30u);
  puts("minirv NPC [addi/jalr/ebreak] PASS");

  // 2. E5-06: 负数立即数 addi
  run_case("E5-06 negative addi", 0x40u);
  assert(dut.pc == 0x50u && rf[0] == 0u && rf[1] == 0xfffff800u && rf[10] == 0xfffffffdu);
  puts("minirv NPC [negative addi]    PASS");

  // 3. E5-07: add & lui
  run_case("E5-07 add/lui", 0x60u);
  assert(dut.pc == 0x74u && rf[0] == 0u && rf[1] == 0xfffff000u && rf[10] == 0x12344000u);
  puts("minirv NPC [add/lui]          PASS");

  // 4. E5-09: lw & sw
  run_case("E5-09 lw/sw", 0x80u);
  assert(dut.pc == 0x94u && rf[0] == 0u && rf[10] == 0x12345678u &&
         rf[11] == 0x12345678u && M[0x104 / 4] == 0x12345678u);
  puts("minirv NPC [lw/sw]            PASS");

  // 5. E5-10: lbu 四字节位置与零扩展
  run_case("E5-10 lbu", 0xa0u);
  assert(dut.pc == 0xb8u && rf[0] == 0u &&
         rf[10] == 0x78u && rf[11] == 0x56u && rf[12] == 0x34u && rf[13] == 0x12u);
  puts("minirv NPC [lbu]              PASS");

  // 6. E5-11: sb 逐字节写入 + lw 整字读回
  run_case("E5-11 sb", 0xc0u);
  assert(dut.pc == 0xecu && rf[0] == 0u && rf[10] == 0x12345678u &&
         rf[12] == 0x90abcdefu && M[0x100 / 4] == 0x90abcdefu);
  puts("minirv NPC [sb]               PASS");

  // 7. E5-04 边界补充: jalr rd==rs1 且奇数目标清零最低位
  run_case("E5-04 jalr rd==rs1 odd target", 0x120u);
  assert(dut.pc == 0x12cu && rf[0] == 0u && rf[1] == 0x128u);
  puts("minirv NPC [jalr edge]        PASS");

  puts("ALL E5-17 minirv NPC TESTS PASS!");

#ifdef ENABLE_TRACE
  tfp->close();
  delete tfp;
#endif
  return 0;
}
