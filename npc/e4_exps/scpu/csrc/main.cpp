#include <cstdio>
#include <cstdint>
#include <nvboard.h>
#include <Vtop.h>
#include <Vtop___024root.h>
#include "sEMU.h"

static TOP_NAME dut;

void nvboard_bind_all_pins(TOP_NAME* top);

static void single_cycle() {
  dut.clk = 0; dut.eval();
  dut.clk = 1; dut.eval();
}

static void reset(int n) {
  dut.rst = 1;
  while (n -- > 0) single_cycle();
  dut.rst = 0;
  ref_reset();
}

static void dut_get_regs(uint8_t regs[4]) {
  auto *r = dut.rootp;
  regs[0] = r->top__DOT__u_scpu__DOT__u_gpr__DOT__r0;
  regs[1] = r->top__DOT__u_scpu__DOT__u_gpr__DOT__r1;
  regs[2] = r->top__DOT__u_scpu__DOT__u_gpr__DOT__r2;
  regs[3] = r->top__DOT__u_scpu__DOT__u_gpr__DOT__r3;
}

static uint8_t dut_get_pc() {
  return dut.rootp->top__DOT__u_scpu__DOT__pc_reg;
}

static void print_state(int cyc) {
  uint8_t regs[4];
  dut_get_regs(regs);
  uint8_t pc = dut_get_pc();
  std::printf("cyc=%2d PC=%2u (0x%02x) | R0=%2u R1=%2u R2=%2u R3=%2u | LED=0x%02x (%u)\n",
              cyc, pc, pc, regs[0], regs[1], regs[2], regs[3],
              static_cast<unsigned>(dut.led), static_cast<unsigned>(dut.led));
  std::fflush(stdout);
}

// DiffTest 比对：同时检查 PC 和 4 个通用寄存器 R[0..3]，发现差异立即打印详尽诊断信息
static bool difftest_check(int cyc, uint8_t exec_pc) {
  uint8_t dut_regs[4];
  dut_get_regs(dut_regs);
  uint8_t dut_pc = dut_get_pc();

  const uint8_t *ref_regs = ref_get_regs();
  uint8_t ref_pc = ref_get_pc();

  bool pc_diff  = (dut_pc != ref_pc);
  bool gpr_diff = false;
  for (int i = 0; i < 4; i++) {
    if (dut_regs[i] != ref_regs[i]) gpr_diff = true;
  }

  if (pc_diff || gpr_diff) {
    uint8_t inst = ref_get_inst(exec_pc);
    std::printf("\n==================== DiffTest FAILED! ====================\n");
    std::printf("Cycle      : %d\n", cyc);
    std::printf("Exec PC    : %u (0x%02x), inst = 0x%02x\n", exec_pc, exec_pc, inst);
    std::printf("Next PC    : DUT = %u (0x%02x) | REF = %u (0x%02x)%s\n",
                dut_pc, dut_pc, ref_pc, ref_pc, pc_diff ? "  <-- DIFF!" : "");
    for (int i = 0; i < 4; i++) {
      bool d = (dut_regs[i] != ref_regs[i]);
      std::printf("GPR R[%d]   : DUT = %3u (0x%02x) | REF = %3u (0x%02x)%s\n",
                  i, dut_regs[i], dut_regs[i], ref_regs[i], ref_regs[i],
                  d ? "  <-- DIFF!" : "");
    }
    std::printf("Simulation stopped.\n");
    std::printf("==========================================================\n");
    std::fflush(stdout);
    return false;
  }
  return true;
}

int main() {
  nvboard_bind_all_pins(&dut);
  nvboard_init();

  reset(10);
  print_state(0);

  int cyc = 0;
  uint8_t last_pc = 0xff;
  bool halted_printed = false;

  while (1) {
    nvboard_update();

    uint8_t exec_pc = dut_get_pc(); // 记录即将执行的这条指令的 PC
    single_cycle();                 // DUT (sCPU) 执行 1 条指令
    ref_inst_cycle();               // REF (sEMU) 同步执行 1 条指令
    cyc++;

    if (!difftest_check(cyc, exec_pc)) {
      nvboard_quit();
      return 1;
    }

    uint8_t cur_pc = dut_get_pc();
    if (cur_pc != last_pc) {
      print_state(cyc);
      last_pc = cur_pc;
    } else if (!halted_printed) {
      print_state(cyc);
      std::printf("--- DiffTest PASS! sCPU halted at PC=%u (0x%02x), sum=%u (0x%02x) ---\n",
                  cur_pc, cur_pc,
                  static_cast<unsigned>(dut.led),
                  static_cast<unsigned>(dut.led));
      std::fflush(stdout);
      halted_printed = true;
    }
  }
}
