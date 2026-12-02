// sEMU (REF): 作为 sCPU DiffTest 的参考指令集模拟器（无 main 函数，链接进 Verilator 仿真）
#include "sEMU.h"

static uint8_t PC = 0;
static uint8_t R[4] = {0, 0, 0, 0};

// 与 npc/e4_exps/scpu/vsrc/rom.v 完全一致的 1+2+...+10 程序
static const uint8_t M[256] = {
    0x86, // 0:  li    r0, 2<<2   ; r0 = 8
    0x92, // 1:  li    r1, 2<<0   ; r1 = 2
    0x01, // 2:  add   r0, r0, r1 ; r0 = 10
    0x90, // 3:  li    r1, 0      ; r1 = 0
    0xA1, // 4:  li    r2, 1      ; r2 = 1
    0xB0, // 5:  li    r3, 0      ; r3 = 0
    0x16, // 6:  add   r1, r1, r2 ; i = i + 1
    0x3D, // 7:  add   r3, r3, r1 ; sum = sum + i
    0xF9, // 8:  bner0 -2, r1     ; if (r0 != r1) PC = PC - 2
    0x78, // 9:  io    r3, out, 0 ; LED = r3 (55 = 0x37)
    0x79, // 10: io    r3, out, 1 ; SEG = r3 (0x37)
    0xC3, // 11: bner0 0, r3      ; halt loop
};

static inline int8_t sext4(uint8_t val) {
  val &= 0x0F;
  return (val & 0x08) ? static_cast<int8_t>(val | 0xF0) : static_cast<int8_t>(val);
}

void ref_reset() {
  PC = 0;
  for (int i = 0; i < 4; i++) R[i] = 0;
}

void ref_inst_cycle() {
  uint8_t inst   = M[PC];
  uint8_t opcode = (inst >> 6) & 0x3;
  uint8_t rd     = (inst >> 4) & 0x3;
  uint8_t rs1    = (inst >> 2) & 0x3;
  uint8_t rs2    = inst & 0x3;

  switch (opcode) {
    case 0: // add
      R[rd] = static_cast<uint8_t>(R[rs1] + R[rs2]);
      PC    = static_cast<uint8_t>(PC + 1);
      break;
    case 1: // io (REF 无外设模型，直接更新 PC)
      PC = static_cast<uint8_t>(PC + 1);
      break;
    case 2: { // li
      uint8_t s   = (inst >> 2) & 0x3;
      uint8_t imm = inst & 0x3;
      R[rd] = static_cast<uint8_t>(imm << (s << 1));
      PC    = static_cast<uint8_t>(PC + 1);
      break;
    }
    case 3: { // bner0
      int8_t offset = sext4((inst >> 2) & 0xF);
      if (R[0] != R[rs2]) {
        PC = static_cast<uint8_t>(PC + offset);
      } else {
        PC = static_cast<uint8_t>(PC + 1);
      }
      break;
    }
  }
}

const uint8_t *ref_get_regs() { return R; }
uint8_t ref_get_pc() { return PC; }
uint8_t ref_get_inst(uint8_t pc) { return M[pc]; }
