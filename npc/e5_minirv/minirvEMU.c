// minirvEMU: 用 PC、16 个通用寄存器和内存模拟 addi、jalr、add、lui。

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

static int halted = 0;//全局停机标志,每次运行程序前清零 halted = 0;
static uint32_t PC = 0;
static uint32_t R[16] = {0};

static uint32_t M[256] = {
  0x01400513, // 0x00 <_start>: addi a0, zero, 20
  0x010000e7, // 0x04:          jalr ra, 16(zero)
  0x00c000e7, // 0x08:          jalr ra, 12(zero)
  0x00100073, // 0x0c <halt>:   ebreak
  0x00a50513, // 0x10 <fun>:    addi a0, a0, 10
  0x00008067, // 0x14:          jalr zero, 0(ra)

  [0x40 / 4] = 0xfff00513, // 0x40: addi a0, zero, -1
  0x80000093,              // 0x44: addi ra, zero, -2048
  0xffe50513,              // 0x48: addi a0, a0, -2
  0xfff00013,              // 0x4c: addi zero, zero, -1

  [0x60 / 4] = 0x12345537, // 0x60: lui a0, 0x12345
  0xfffff0b7,              // 0x64: lui ra, 0xfffff
  0x00150533,              // 0x68: add a0, a0, ra
  0x00001037,              // 0x6c: lui zero, 1
  0x00150033,              // 0x70: add zero, a0, ra

  // E5-09: lw / sw (从 0x80 开始，共 5 条)
  [0x80 / 4] = 0x10000293, // 0x80: addi t0, zero, 0x100
  0x0002a503,              // 0x84: lw   a0, 0(t0)       -> a0 = 0x12345678
  0x00a2a223,              // 0x88: sw   a0, 4(t0)       -> M[0x104/4] = 0x12345678
  0x0042a583,              // 0x8c: lw   a1, 4(t0)       -> a1 = 0x12345678
  0x0002a003,              // 0x90: lw   zero, 0(t0)     -> x0 保持 0

  // E5-10: lbu 读 4 个字节位置 (从 0xa0 开始，共 6 条)
  [0xa0 / 4] = 0x10000293, // 0xa0: addi t0, zero, 0x100
  0x0002c503,              // 0xa4: lbu  a0, 0(t0)       -> 0x78
  0x0012c583,              // 0xa8: lbu  a1, 1(t0)       -> 0x56
  0x0022c603,              // 0xac: lbu  a2, 2(t0)       -> 0x34
  0x0032c683,              // 0xb0: lbu  a3, 3(t0)       -> 0x12
  0x0002c003,              // 0xb4: lbu  zero, 0(t0)     -> x0 保持 0

  // E5-11: sb 逐字节写入 0x90abcdef 再 lw 读回 (从 0xc0 开始，共 11 条，严格对齐讲义 Hint)
  [0xc0 / 4] = 0x10000293, // 0xc0: addi t0, zero, 0x100
  0x0002a503,              // 0xc4: lw   a0, 0(t0)       -> 0x12345678
  0x09000593,              // 0xc8: addi a1, zero, 0x90
  0x00b281a3,              // 0xcc: sb   a1, 3(t0)
  0x0ab00593,              // 0xd0: addi a1, zero, 0xab
  0x00b28123,              // 0xd4: sb   a1, 2(t0)
  0x0cd00593,              // 0xd8: addi a1, zero, 0xcd
  0x00b280a3,              // 0xdc: sb   a1, 1(t0)
  0x0ef00593,              // 0xe0: addi a1, zero, 0xef
  0x00b28023,              // 0xe4: sb   a1, 0(t0)
  0x0002a603,              // 0xe8: lw   a2, 0(t0)       -> 0x90abcdef

  // 数据区（0x100 存放初始字 0x12345678，0x104 留给 sw 写入）
  [0x100 / 4] = 0x12345678,
  [0x104 / 4] = 0x00000000,
};

// 12 位补码符号扩展到 32 位。符号位为 1 时，高 20 位补 1。
static inline uint32_t sext12(uint32_t imm) {
  return (imm & 0x800u) ? (imm | 0xfffff000u) : imm;
}

static uint32_t inst_cycle(void) {
  halted = 0;// 清零全局停机标志
  // 1. 取指。PC 是字节地址，M 按 4 字节的指令字存放。
  uint32_t inst = M[PC / 4u];

  // 2. 译码：把各字段和 I/S 两种立即数都先拆出来
  uint32_t opcode = inst & 0x7fu;
  uint32_t rd     = (inst >> 7) & 0x1fu;
  uint32_t funct3 = (inst >> 12) & 0x7u;
  uint32_t rs1    = (inst >> 15) & 0x1fu;
  uint32_t rs2    = (inst >> 20) & 0x1fu;
  uint32_t imm_i  = sext12(inst >> 20);//i型指令的立即数拼法
  uint32_t imm_s  = sext12(((inst >> 25) << 5) | ((inst >> 7) & 0x1fu));
  //s型指令的立即数拼法

  // 3. 执行：外层按 opcode，同 opcode 内部按 funct3
  switch (opcode) {
    case 0x03u: { // Load (I 型)：用 imm_i
      uint32_t addr  = R[rs1] + imm_i;
      uint32_t idx   = addr >> 2;
      uint32_t shift = (addr & 0x3u) * 8u;
      if (funct3 == 0x2u) {        // lw
        if (rd != 0u) R[rd] = M[idx];
      } else if (funct3 == 0x4u) { // lbu
        if (rd != 0u) R[rd] = (M[idx] >> shift) & 0xffu;
      } else {
        assert(0);
      }
      PC += 4u;
      break;
    }

    case 0x23u: { // Store (S 型)：用 imm_s
      uint32_t addr  = R[rs1] + imm_s;
      uint32_t idx   = addr >> 2;
      uint32_t shift = (addr & 0x3u) * 8u;
      if (funct3 == 0x2u) {        // sw
        M[idx] = R[rs2];
      } else if (funct3 == 0x0u) { // sb
        uint32_t mask = 0xffu << shift;
        M[idx] = (M[idx] & ~mask) | ((R[rs2] & 0xffu) << shift);
      } else {
        assert(0);
      }
      PC += 4u;
      break;
    }

    case 0x33u: // add
      if (rd != 0u) R[rd] = R[rs1] + R[rs2];
      PC += 4u;
      break;

    case 0x13u: // addi
      if (rd != 0u) R[rd] = R[rs1] + imm_i;
      PC += 4u;
      break;

    case 0x37u: // lui。保留指令的高 20 位，清零低 12 位。
      if (rd != 0u) R[rd] = inst & 0xfffff000u;
      PC += 4u;
      break;

    case 0x67u: { // jalr
      // 先用旧 rs1 算目标并清掉最低位，再写入链接地址。
      uint32_t target = (R[rs1] + imm_i) & 0xfffffffeu;
      if (rd != 0u) R[rd] = PC + 4u;
      PC = target;
      break;
    }
    case 0x73u: // ebreak (0x00100073)
      assert(inst == 0x00100073u);
      halted = 1;
      break;

    default:
      assert(0);
  }
  return inst;
}

static void run_program(uint32_t start, int steps) {
  // 每组样例从相同的寄存器初始状态开始。
  halted = 0;// 清零全局停机标志
  PC = start;
  for (int reg = 0; reg < 16; ++reg) R[reg] = 0;

  for (int cyc = 1; cyc <= steps; ++cyc) {
    uint32_t old_pc = PC;
    uint32_t inst = inst_cycle();
    printf("cyc=%d PC=0x%02x inst=0x%08x -> PC=0x%02x | ra=0x%08x a0=0x%08x x0=%u\n",
           cyc, (unsigned)old_pc, (unsigned)inst, (unsigned)PC,
           (unsigned)R[1], (unsigned)R[10], (unsigned)R[0]);
  }
}

static void run_until_ebreak(uint32_t start)
{
  // 每组样例从相同的寄存器初始状态开始。
  PC = start;
  for (int reg = 0; reg < 16; ++reg) R[reg] = 0;
    while(!halted) 
    {
      uint32_t old_pc = PC;
      uint32_t inst = inst_cycle();
      printf("PC=0x%02x inst=0x%08x -> PC=0x%02x | ra=0x%08x a0=0x%08x x0=%u\n",
          (unsigned)old_pc, (unsigned)inst, (unsigned)PC,
          (unsigned)R[1], (unsigned)R[10], (unsigned)R[0]);
    }

}

int main(void) {
  run_program(0, 6);
  assert(PC == 0x0cu); // 第六步执行 halt 的自环。
  assert(R[0] == 0 && R[1] == 0x0cu && R[10] == 30u);
  puts("minirvEMU PASS");

  run_program(0x40u, 4);
  assert(PC == 0x50u);
  assert(R[0] == 0 && R[1] == 0xfffff800u && R[10] == 0xfffffffdu);
  puts("negative addi PASS");

  run_program(0x60u, 5);
  assert(PC == 0x74u);
  assert(R[0] == 0 && R[1] == 0xfffff000u && R[10] == 0x12344000u);
  puts("add/lui PASS");

  run_program(0x80u, 5);
  assert(PC == 0x94u);
  assert(R[0] == 0 && R[10] == 0x12345678u && R[11] == 0x12345678u);
  puts("lw/sw PASS");

  run_program(0xa0u, 6);
  assert(PC == 0xb8u);
  assert(R[0] == 0 && R[10] == 0x78u && R[11] == 0x56u && R[12] == 0x34u && R[13] == 0x12u);
  puts("lbu PASS");

  run_program(0xc0u, 11);
  assert(PC == 0xecu && R[0] == 0 && R[10] == 0x12345678u && R[12] == 0x90abcdefu && M[0x100 / 4] == 0x90abcdefu); 
  puts("sb PASS");


  run_until_ebreak(0);
  assert(PC == 0x0c && R[10] == 30);
  puts("ebreak PASS");
  return 0;
}
