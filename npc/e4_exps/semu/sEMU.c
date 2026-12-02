// sEMU: sISA v2.0 指令集模拟器（Instruction Set Simulator）
// 用 C 程序的状态机实现 sISA 的状态机：
//   状态         : PC (8-bit), R[4] (4 x 8-bit), M[256] (指令存储器)
//   状态转移规则 : inst_cycle() 按取指 -> 译码 -> 执行 -> 更新 PC 执行一条指令

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static uint8_t PC = 0;
static uint8_t R[4] = {0, 0, 0, 0};

// 与 npc/e4_exps/scpu/vsrc/rom.v 完全一致的 1+2+...+10 程序
static uint8_t M[256] = {
    0x86, // 0:  li    r0, 2<<2   ; r0 = 8
    0x92, // 1:  li    r1, 2<<0   ; r1 = 2
    0x01, // 2:  add   r0, r0, r1 ; r0 = 10 (循环上限)
    0x90, // 3:  li    r1, 0      ; r1 = 0  (当前项 i)
    0xA1, // 4:  li    r2, 1      ; r2 = 1  (步长 1)
    0xB0, // 5:  li    r3, 0      ; r3 = 0  (累加和 sum)
    0x16, // 6:  add   r1, r1, r2 ; i = i + 1
    0x3D, // 7:  add   r3, r3, r1 ; sum = sum + i
    0xF9, // 8:  bner0 -2, r1     ; if (r0 != r1) PC = PC - 2 (跳回 6)
    0x78, // 9:  io    r3, out, 0 ; LED = r3 (55 = 0x37)
    0x79, // 10: io    r3, out, 1 ; SEG = r3 (0x37)
    0xC3, // 11: bner0 0, r3      ; 原地停机循环
};

// 4 位补码符号扩展到 8 位有符号整数（范围 -8 ~ +7）
static inline int8_t sext4(uint8_t val) {
  val &= 0x0F;
  return (val & 0x08) ? (int8_t)(val | 0xF0) : (int8_t)val;
}

static void inst_cycle(void) {
  // 1. 取指 (Fetch)
  uint8_t inst = M[PC];

  // 2. 译码 (Decode)
  uint8_t opcode = (inst >> 6) & 0x3;
  uint8_t rd     = (inst >> 4) & 0x3;
  uint8_t rs1    = (inst >> 2) & 0x3;
  uint8_t rs2    = inst & 0x3;

  // 3. 执行 (Execute) + 4. 更新 PC
  switch (opcode) {
    case 0: // add: R[rd] = R[rs1] + R[rs2]
      R[rd] = (uint8_t)(R[rs1] + R[rs2]);
      PC = (uint8_t)(PC + 1);
      break;

    case 1: // io: sEMU 中无设备模型，仅跳过并更新 PC
      PC = (uint8_t)(PC + 1);
      break;

    case 2: { // li: R[rd] = imm << (s << 1)
      uint8_t s   = (inst >> 2) & 0x3;
      uint8_t imm = inst & 0x3;
      R[rd] = (uint8_t)(imm << (s << 1));
      PC = (uint8_t)(PC + 1);
      break;
    }

    case 3: { // bner0: if (R[0] != R[rs2]) PC = PC + sign_ext(offset)
      int8_t offset = sext4((inst >> 2) & 0xF);
      if (R[0] != R[rs2]) {
        PC = (uint8_t)(PC + offset);
      } else {
        PC = (uint8_t)(PC + 1);
      }
      break;
    }
  }
}

int main(void) {
  printf("cyc= 0 PC=%2u (0x%02x) | R0=%2u R1=%2u R2=%2u R3=%2u\n",
         PC, PC, R[0], R[1], R[2], R[3]);

  for (int cyc = 1; cyc <= 40; cyc++) {
    inst_cycle();
    printf("cyc=%2d PC=%2u (0x%02x) | R0=%2u R1=%2u R2=%2u R3=%2u\n",
           cyc, PC, PC, R[0], R[1], R[2], R[3]);
  }

  assert(PC == 11);
  assert(R[0] == 10 && R[1] == 10 && R[2] == 1 && R[3] == 55);
  printf("sEMU PASS: 1+2+...+10 = %u (0x%02x), halted at PC=%u (0x%02x)\n",
         R[3], R[3], PC, PC);
  return 0;
}
