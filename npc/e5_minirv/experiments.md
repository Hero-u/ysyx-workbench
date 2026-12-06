# E5 功能完备的迷你 RISC-V 处理器 — 实验与复习记录

[E5 讲义](https://ysyx.oscc.cc/docs/2607/e/5.html) · [E4 实验记录](../e4_exps/EXPERIMENTS.md)

---

## 一、黄框任务进度

- [x] **E5-01** 初读 RISC-V 手册，[七道文字题](#e5-01-初读-risc-v-手册)。
- [x] **E5-02** [RTFM (2)，`addi` 的编码和语义](#e5-02-rtfm-2)（§2.4.1、第 34 章）。
- [x] **E5-03** [RTFM (3)，字节地址与 C 数组下标的关系](#e5-03-rtfm-3)（§1.4）。
- [x] **E5-04** [RTFM (4)，`jalr` 的编码、跳转目标和链接值](#e5-04-rtfm-4)（§2.5.1、第 34 章）。
- [x] **E5-05** [两条指令的 minirvEMU](#e5-05-两条指令的-minirvemu)，记录调用、返回和停机点的 `PC`、`ra`、`a0`。
- [x] **E5-06** [测试 `addi` 指令](#e5-06-测试-addi-指令)，对照手算与写回值。
- [x] **E5-07** [实现 `add` 和 `lui`](#e5-07-实现-add-和-lui)，核对寄存器写回。
- [x] **E5-08** [RTFM (5)，`lw`、`lbu`、`sw`、`sb` 的编码、地址和字节数](#e5-08-rtfm-5)（§2.6、第 34 章）。
- [x] **E5-09** [EMU 的 `lw`、`sw`](#e5-09-emu-的-lw-sw)，核对对齐地址的写入与读回。
- [x] **E5-10** [EMU 的 `lbu`](#e5-10-emu-的-lbu)，核对四个字节位置和零扩展。
- [x] **E5-11** [EMU 的 `sb`](#e5-11-emu-的-sb)，核对目标字节和整字读回。
- [x] **E5-12** [EMU 的 `ebreak`](#e5-12-emu-的-ebreak)，核对停机地址和退出结果（§2.8、第 34 章）。
- [x] **E5-13** [NPC 的 `addi`](#e5-13-npc-的-addi)，核对取指、程序装载、执行拍数和写回。
- [x] **E5-14** [NPC 的 `jalr`](#e5-14-npc-的-jalr)，复跑 E5-05，比较状态轨迹。
- [x] **E5-15** [跑通 Verilator DPI-C 示例](#e5-15-verilator-dpi-c-示例)，保存命令和输出。
- [x] **E5-16** [NPC 的 `ebreak`](#e5-16-npc-的-ebreak)，核对 RTL 触发和 C++ 退出。
- [x] **E5-17** [完整 NPC](#e5-17-完整-minirv-npc)，记录模块接口与访存掩码，复跑 EMU 用例。

---

## 二、文字题归档

### E5-01 初读 RISC-V 手册

RV32I 见 `unpriv-isa-asciidoc.pdf`（20240411）第 2 章。

- **1. PC 寄存器有多宽？**

  **32 位。** §2.1 的表 2 标出 `pc` 的位宽为 `XLEN`，而 RV32I 的 `XLEN = 32`。`pc` 保存当前指令的地址。

- **2. GPR 有多少个？每个有多宽？**

  整数寄存器组有 **32 个寄存器编号**，从 `x0` 到 `x31`，每个都是 **32 位**。其中 `x0` 是专用零寄存器，`x1` 到 `x31` 是可读写的通用寄存器。见 §2.1。

- **3. 两种 ISA 的 `R[0]` 有什么区别？**

  RV32I 的 `R[0]` 对应 `x0`，**读出恒为 0，写入不会改变它**。sISA 的 `R[0]` 是**普通可读写寄存器**，例如 `li` 可以把非零值写进去，`bner0` 会用它当前存的值做比较。 [一生一芯 sISA 课程讲义](https://ysyx.oscc.cc/docs/2407/f/4.html)

- **4. 指令有多宽？有几种基本格式？**

  RV32I 的指令固定为 **32 位**。§2.2 列出 **4 种核心格式** `R`、`I`、`S`、`U`，§2.3 再引入 **2 种立即数编码变体** `B`、`J`。因此，按手册的术语回答是 **4 种核心格式**，把变体也列出时共有 **6 种编码布局**。

- **5. 指令里用几位表示一个 GPR？为什么？**

  **5 位。** 指令的 `rd`、`rs1`、`rs2` 字段存的是寄存器**编号**，`2⁵ = 32`，正好能表示 `x0` 到 `x31`。第 2 题的 **32 位**说的是每个寄存器能存多少数据。

- **6. `add` 的具体格式是什么？**

  `add rd, rs1, rs2` 使用 **R 型**编码，把两个源寄存器的值相加，取结果的低 32 位写入 `rd`。§2.4.2 解释指令行为，第 34 章的编码表（PDF 第 **573** 页）给出具体位字段。

  | 指令位      | `[31:25]` | `[24:20]` | `[19:15]` | `[14:12]` | `[11:7]` | `[6:0]`   |
  | -------- | --------- | --------- | --------- | --------- | -------- | --------- |
  | 字段       | `funct7`  | `rs2`     | `rs1`     | `funct3`  | `rd`     | `opcode`  |
  | `add` 编码 | `0000000` | 源寄存器 2    | 源寄存器 1    | `000`     | 目的寄存器    | `0110011` |

  例如 `add x5, x6, x7` 把 `x6 + x7` 写入 `x5`，机器码是 `0x007302B3`。核对编码时留意，汇编先写 `rd`，编码图从高位读起却先遇到 `rs2`。

- **7. RV32E 和 RV32I 有什么不同？**

  RV32E 把整数寄存器数量从 **32 个减到 16 个**，只提供 `x0` 到 `x15`。每个仍是 32 位，`x0` 仍恒为零。RV32E 沿用 RV32I 的指令编码，寄存器字段仍占 **5 位**，指定 `x16` 到 `x31` 的编码被保留。见第 3 章 §3.1–3.2（正文第 **38** 页，PDF 第 **57** 页）。

### E5-02 RTFM (2)

- **编码。`ADDI` 的 `opcode` 和 `funct3` 分别是多少？与 `ANDI` 相比，哪个字段变了？**

  `addi` 使用 I 型编码，`opcode = 0010011`，`funct3 = 000`。`andi` 的 `opcode` 相同，`funct3 = 111`。见第 34 章编码表（PDF 第 573 页）。

- **语义。`imm[11:0]` 是负数时，如何扩展到 32 位？它与哪个寄存器相加，结果写到哪里？**

  `imm[11:0]` 是负数时，符号位 `imm[11]` 为 `1`。**保留低 12 位，把高 20 位全部补 `1`**，得到相同数值的 32 位补码。例如，`-2` 从 `0xFFE` 扩展成 `0xFFFFFFFE`。

  扩展后的立即数与**源寄存器 `rs1`** 的值相加，取结果的低 32 位，写到**目的寄存器 `rd`**。如果 `rd` 是 `x0`，结果会被丢弃。见 §2.4.1。

### E5-03 RTFM (3)

> 为了了解RISC-V对存储器的若干约定, 你需要阅读RISC-V手册第1.4节的第一段, 从ISA的层面了解存储器的规格, 尤其是宽度的定义.

手册 §1.4 正文第 15 页 / PDF 第 34 页。

- **`byte-addressable` 指什么？手册中的一个 `word` 有多少位？**

  按字节寻址。每个地址对应 **1 字节（8 位）**，地址加 1 就到下一个字节。手册定义的一个 `word` 是 **32 位（4 字节）**，占用四个连续的字节地址。RV32 的地址本身宽 32 位，共有 `2³²` 个字节地址。

- **若 `PC = 0x08`，使用 `uint8_t M[]` 和 `uint32_t M[]` 时，分别从哪个下标开始取指？为什么？**

  假设 `M[0]` 对应字节地址 `0x00`，E5 的一条指令占 4 字节。

  - `uint8_t M[]` 的每个元素占 1 字节，下标是 `PC = 8`。从 `M[8]` 到 `M[11]` 读取四个字节，按小端顺序拼成指令，`M[8]` 对应最低 8 位。
  - `uint32_t M[]` 的每个元素占 4 字节，下标是 `PC / 4 = 2`。若每个元素已按 32 位指令字存好，直接取 `M[2]`，它对应字节地址 `0x08` 到 `0x0B`。

### E5-04 RTFM (4)

> 查阅RISC-V手册, 找到`jalr`指令的编码和相应的功能描述.

语义见 §2.5.1 正文第 28–29 页 / PDF 第 47–48 页，编码见第 34 章 PDF 第 573 页。

- **编码。`jalr` 属于哪种指令格式？`opcode` 和 `funct3` 分别是多少？**

  `jalr rd, imm(rs1)` 使用 **I 型**编码，`opcode[6:0] = 1100111`，`funct3[14:12] = 000`。

- **语义。跳转目标和写入 `rd` 的链接地址分别怎么算？`rd = x0` 时会发生什么？**

  跳转目标用执行前的 `rs1` 加上符号扩展后的 12 位立即数，再把和的最低位清零。链接地址是执行前的 `PC + 4`，写入 `rd`。`rd = x0` 时丢弃链接地址，跳转照常执行。

- **手算。执行前 `PC = 0x08`、`x1 = 0x15`，执行 `jalr x1, -4(x1)` 后，`PC` 和 `x1` 各是多少？**

  旧 `x1` 是 `0x15`，加 `-4` 得 `0x11`，清掉最低位后，新 `PC = 0x10`。链接值是旧 `PC + 4 = 0x0C`，写入 `x1`。因此执行后 **`PC = 0x10`、`x1 = 0x0C`**。

### E5-08 RTFM (5)

> 查阅RISC-V手册, 找到`lw`, `lbu`, `sw`和`sb`这4条指令的编码和相应的功能描述.

语义见 §2.6，编码见第 34 章。有效字节地址均为 `addr = R[rs1] + sext12(imm)`，执行完顺序 `PC += 4`；采用**小端序**（低字节在低地址），本阶段假设 `lw`/`sw` 地址 4 字节对齐。

| 指令 | 格式 | `opcode[6:0]` | `funct3[14:12]` | 立即数拼接 | 字节数 | 语义 |
| :--- | :---: | :---: | :---: | :--- | :---: | :--- |
| `lw` | I 型 | `0000011` (`0x03`) | `010` (`0x2`) | `sext12(inst[31:20])` | 4 | 读 32 位写入 `R[rd]`（`rd != x0`） |
| `lbu` | I 型 | `0000011` (`0x03`) | `100` (`0x4`) | `sext12(inst[31:20])` | 1 | 读 1 字节，**高 24 位零扩展**写入 `R[rd]` |
| `sw` | S 型 | `0100011` (`0x23`) | `010` (`0x2`) | `sext12({inst[31:25], inst[11:7]})` | 4 | 将 `R[rs2]` 的 32 位写入 `addr` |
| `sb` | S 型 | `0100011` (`0x23`) | `000` (`0x0`) | `sext12({inst[31:25], inst[11:7]})` | 1 | 将 `R[rs2][7:0]` 写入 `addr`，同字内其余 3 字节不变 |

在 `uint32_t M[]` 中按小端序寻址：`idx = addr >> 2`，`shift = (addr & 0x3u) * 8u`。例如地址 `a` 存 `0x12345678` 时，`a+0..a+3` 依次对应 `0x78`、`0x56`、`0x34`、`0x12`。

---

## 三、实测记录

每完成一项，按编号记录改动文件、测试输入、复现命令和实测结果。关键代码注明位宽、地址单位或时序约定。命令以仓库根目录为起点。

### E5-05 两条指令的 minirvEMU

**题目。** 理解`addi`和`jalr`指令的功能后, 根据你之前设计sEMU的经验, 尝试设计一个支持这两条RISC-V指令的minirvEMU.

为了帮助你进行简单的测试, 我们准备了如下测试程序. 在下面的汇编指令中, GPR采用了ABI助记符(mnemonic), 名称更能反映其功能, 例如, 用`zero`表示编号为`0`的GPR. 汇编指令中还有`a0`和`ra`, 你可以通过解析相应的指令编码得知对应的GPR编号.

```text
00000000 <_start>:
   0:	01400513          	addi	a0,zero,20
   4:	010000e7          	jalr	ra,16(zero) # 10 <fun>
   8:	00c000e7          	jalr	ra,12(zero) # c <halt>

0000000c <halt>:
   c:	00c00067          	jalr	zero,12(zero) # c <halt>

00000010 <fun>:
  10:	00a50513          	addi	a0,a0,10
  14:	00008067          	jalr	zero,0(ra)
```

尝试通过指令集的状态机理解这个程序的功能. 理解后, 将程序其放置在`M`中, 并尝试运行你的处理器, 然后检查处理器的运行结果是否符合预期. [E5 讲义](https://ysyx.oscc.cc/docs/2607/e/5.html)

- **第一步。装载与取指。** 在 `npc/e5_minirv/minirvEMU.c` 初始化机器状态和程序内存。单独取指两次，检查字节地址 `0x00` 和 `0x10` 读出的机器码是否分别为 `0x01400513` 和 `0x00A50513`。记录用的数组元素类型、对应下标和两次输出。

- **第二步。执行 `addi`。** 取指自检结束后，从 `PC = 0` 重新取指。确认译码的是 `0x01400513`，再接上 `addi` 的寄存器写回和 PC 更新。执行一条后的预期是 `PC = 0x04`、`a0 = 20`、`x0 = 0`。

- **第三步。执行 `jalr`。** 从 `PC = 0` 连续执行两步，每步按当前 PC 重新取指。第二步执行地址 `0x04` 的 `jalr` 后，预期 `PC = 0x10`、`ra = 0x08`、`a0 = 20`、`x0 = 0`。用 E5-04 的 `rd = rs1` 手算题检查旧值和目标最低位，再用 `fun` 末尾的 `jalr x0, 0(ra)` 检查 `x0`。

- **完整实现。** 沿用 E4 `sEMU.c` 的结构。`sext12()` 做符号扩展，`inst_cycle()` 用 `switch` 执行一条指令。`jalr` 先用旧 `rs1` 算目标，再写链接和更新 PC。两条指令都跳过对 `x0` 的写回。

- **预期轨迹。** 第一组从 `PC = 0` 执行六步。第六步在 `halt` 自环，终态符合预期时打印 `minirvEMU PASS`。

  | 执行前 PC | 执行后 PC | `ra` | `a0` | `x0` |
  | :--- | :--- | :--- | ---: | ---: |
  | `0x00` | `0x04` | `0x00` | `0x14` | 0 |
  | `0x04` | `0x10` | `0x08` | `0x14` | 0 |
  | `0x10` | `0x14` | `0x08` | `0x1E` | 0 |
  | `0x14` | `0x08` | `0x08` | `0x1E` | 0 |
  | `0x08` | `0x0C` | `0x0C` | `0x1E` | 0 |
  | `0x0C` | `0x0C` | `0x0C` | `0x1E` | 0 |

- **实测。** 已通过 `gcc -Wall -Wextra -Werror` 编译并运行。数组采用 `uint32_t M[256]`，按字节地址 `PC / 4u` 取指（`0x00 -> M[0] = 0x01400513`，`0x10 -> M[4] = 0x00a50513`）。实际输出与预期轨迹逐拍一致：

  ```text
  cyc=1 PC=0x00 inst=0x01400513 -> PC=0x04 | ra=0x00000000 a0=0x00000014 x0=0
  cyc=2 PC=0x04 inst=0x010000e7 -> PC=0x10 | ra=0x00000008 a0=0x00000014 x0=0
  cyc=3 PC=0x10 inst=0x00a50513 -> PC=0x14 | ra=0x00000008 a0=0x0000001e x0=0
  cyc=4 PC=0x14 inst=0x00008067 -> PC=0x08 | ra=0x00000008 a0=0x0000001e x0=0
  cyc=5 PC=0x08 inst=0x00c000e7 -> PC=0x0c | ra=0x0000000c a0=0x0000001e x0=0
  cyc=6 PC=0x0c inst=0x00c00067 -> PC=0x0c | ra=0x0000000c a0=0x0000001e x0=0
  minirvEMU PASS
  ```

  关键点核对：调用 `fun` 时 `PC = 0x10`、`ra = 0x08`；从 `fun` 返回后 `PC = 0x08`、`a0 = 0x1e (30)`；进入 `halt` 自环后 `PC = 0x0c`、`ra = 0x0c`、`a0 = 30`、`x0 = 0`。

- **复现。** 源码见 [minirvEMU.c](minirvEMU.c)。从仓库根目录执行一次，依次运行 E5-05、E5-06、E5-07。

  ```bash
  mkdir -p npc/build/e5_minirv && gcc -Wall -Wextra -Werror npc/e5_minirv/minirvEMU.c -o npc/build/e5_minirv/minirvEMU && ./npc/build/e5_minirv/minirvEMU
  ```

### E5-06 测试 addi 指令

**题目。** 在上述测试程序中, `addi`指令的立即数比较小. 为了测试符号扩展的实现是否正确, 你需要让miniEMU执行一些立即数为负数的`addi`指令. 尝试编写若干条这种类型的`addi`指令, 并放置到`M`中, 检查你的实现是否正确.

- **测试输入。** 第二组从字节地址 `0x40` 执行四条指令。程序存于 `M[16]` 到 `M[19]`。

  | PC | 机器码 | 汇编 | 预期结果 |
  | --- | --- | --- | --- |
  | `0x40` | `0xFFF00513` | `addi a0, zero, -1` | `a0 = 0xFFFFFFFF` |
  | `0x44` | `0x80000093` | `addi ra, zero, -2048` | `ra = 0xFFFFF800` |
  | `0x48` | `0xFFE50513` | `addi a0, a0, -2` | `a0 = 0xFFFFFFFD` |
  | `0x4C` | `0xFFF00013` | `addi zero, zero, -1` | `x0 = 0` |

- **复现。** 见 [E5-05 的运行命令](#e5-05-两条指令的-minirvemu)。

- **实测。** 已运行通过，终态 `PC = 0x50`、`ra = 0xfffff800 (-2048)`、`a0 = 0xfffffffd (-3)`、`x0 = 0`，12 位负立即数符号扩展与 `x0` 写保护均符合预期：

  ```text
  cyc=1 PC=0x40 inst=0xfff00513 -> PC=0x44 | ra=0x00000000 a0=0xffffffff x0=0
  cyc=2 PC=0x44 inst=0x80000093 -> PC=0x48 | ra=0xfffff800 a0=0xffffffff x0=0
  cyc=3 PC=0x48 inst=0xffe50513 -> PC=0x4c | ra=0xfffff800 a0=0xfffffffd x0=0
  cyc=4 PC=0x4c inst=0xfff00013 -> PC=0x50 | ra=0xfffff800 a0=0xfffffffd x0=0
  negative addi PASS
  ```

### E5-07 实现 add 和 lui

**题目。** 实现`add`和`lui`指令. 实现后, 尝试编写一些简单的指令序列放置到`M`中, 来初步检查你的实现是否正确.

- **实现。** `add` 读取 `rs1` 和 `rs2`，写回 32 位加法结果。`lui` 将指令的高 20 位写入 `rd` 的高 20 位，低 12 位清零。两条指令都令 `PC` 加 4，且跳过对 `x0` 的写回。

- **测试输入。** 第三组从 `0x60` 取指，使用 `M[24]` 到 `M[28]`。每组运行前清零寄存器。

  | PC | 机器码 | 汇编 | 预期结果 |
  | --- | --- | --- | --- |
  | `0x60` | `0x12345537` | `lui a0, 0x12345` | `a0 = 0x12345000` |
  | `0x64` | `0xFFFFF0B7` | `lui ra, 0xFFFFF` | `ra = 0xFFFFF000` |
  | `0x68` | `0x00150533` | `add a0, a0, ra` | `a0 = 0x12344000`，取加法结果的低 32 位 |
  | `0x6C` | `0x00001037` | `lui zero, 1` | `x0 = 0` |
  | `0x70` | `0x00150033` | `add zero, a0, ra` | `x0 = 0` |

- **复现。** 见 [E5-05 的运行命令](#e5-05-两条指令的-minirvemu)。

- **实测。** 已运行通过，终态 `PC = 0x74`、`ra = 0xfffff000`、`a0 = 0x12344000`（32 位加法回绕取低 32 位）、`x0 = 0`：

  ```text
  cyc=1 PC=0x60 inst=0x12345537 -> PC=0x64 | ra=0x00000000 a0=0x12345000 x0=0
  cyc=2 PC=0x64 inst=0xfffff0b7 -> PC=0x68 | ra=0xfffff000 a0=0x12345000 x0=0
  cyc=3 PC=0x68 inst=0x00150533 -> PC=0x6c | ra=0xfffff000 a0=0x12344000 x0=0
  cyc=4 PC=0x6c inst=0x00001037 -> PC=0x70 | ra=0xfffff000 a0=0x12344000 x0=0
  cyc=5 PC=0x70 inst=0x00150033 -> PC=0x74 | ra=0xfffff000 a0=0x12344000 x0=0
  add/lui PASS
  ```

### E5-09 EMU 的 lw、sw

**题目。** 实现 `lw` 和 `sw` 指令，在 `M` 中放置数据并测试 4 字节对齐读写。

- **实现。** 在 [minirvEMU.c](minirvEMU.c) 中增加 `funct3 = (inst >> 12) & 0x7u` 与 S 型立即数 `imm_s = sext12(((inst >> 25) << 5) | ((inst >> 7) & 0x1fu))`。`opcode == 0x03 && funct3 == 0x2` 执行 `lw`（`R[rd] = M[addr >> 2]`，跳过 `x0`）；`opcode == 0x23 && funct3 == 0x2` 执行 `sw`（`M[addr >> 2] = R[rs2]`）。
- **测试输入。** 从 `0x80` 执行 5 条指令，数据区 `M[0x100 / 4] = 0x12345678`、`M[0x104 / 4] = 0`。先 `lw a0, 0(t0)` 读出 `0x12345678`，再 `sw a0, 4(t0)` 写入 `0x104`，再 `lw a1, 4(t0)` 读回，最后 `lw zero, 0(t0)` 验证 `x0` 保护。
- **实测。** 通过编译与断言，终态 `PC = 0x94`、`a0 = 0x12345678`、`a1 = 0x12345678`、`x0 = 0`，打印 `lw/sw PASS`。

### E5-10 EMU 的 lbu

**题目。** 实现 `lbu` 指令，按小端序从 `0x12345678` 所在地址 `a, a+1, a+2, a+3` 分别读出单个字节并零扩展。

- **实现。** `opcode == 0x03 && funct3 == 0x4`：按 `shift = (addr & 0x3u) * 8u` 计算字内移位量，读出 `(M[addr >> 2] >> shift) & 0xffu` 写入 `R[rd]`（高 24 位自然为 0，即零扩展）。
- **测试输入。** 从 `0xa0` 执行 6 条指令，对 `0x100 ~ 0x103` 依次执行 `lbu` 到 `a0 ~ a3`，并测试 `lbu zero, 0(t0)`。
- **实测。** 通过断言，终态 `PC = 0xb8`、`a0 = 0x78`、`a1 = 0x56`、`a2 = 0x34`、`a3 = 0x12`、`x0 = 0`，打印 `lbu PASS`。

### E5-11 EMU 的 sb

**题目。** 实现 `sb` 指令，将 `0x12345678` 按字节依次改写为 `0x90`（`a+3`）、`0xab`（`a+2`）、`0xcd`（`a+1`）、`0xef`（`a+0`），再用 `lw` 整字读回 `0x90abcdef`。

- **实现。** `opcode == 0x23 && funct3 == 0x0`：`mask = 0xffu << shift`，`M[idx] = (M[idx] & ~mask) | ((R[rs2] & 0xffu) << shift)`，只覆盖目标字节，保留同字内其余 3 字节。
- **测试输入。** 从 `0xc0` 执行 11 条指令：先 `lw` 确认 `a0 = 0x12345678`，再用 4 组 `addi + sb` 依次写入 `3(t0) ~ 0(t0)`，最后 `lw a2, 0(t0)` 读回。
- **实测。** 通过断言，终态 `PC = 0xec`、`a0 = 0x12345678`、`a2 = 0x90abcdef`、`M[0x100 / 4] = 0x90abcdef`、`x0 = 0`，打印 `sb PASS`。

### E5-12 EMU 的 ebreak

**题目。** 实现 `ebreak` 指令（§2.8、第 34 章），让程序自己决定模拟器何时结束，不再依赖固定步数或死循环。

- **编码与实现。** `ebreak` 为 I 型系统指令，完整机器码 `0x00100073`（`opcode = 0x73`, `funct3 = 0`, `imm = 1`）。新增停机标志 `halted`，命中 `case 0x73u` 时 `assert(inst == 0x00100073u)` 并置 `halted = 1`，由 `run_until_ebreak()` 按 `while (!halted)` 自动运行至停机。
- **实测。** 将 `0x0c <halt>` 处替换为 `0x00100073`，执行 `run_until_ebreak(0)` 在第 6 条指令处自动停机，终态 `PC = 0x0c`、`ra = 0x0c`、`a0 = 30`、`x0 = 0`：

  ```text
  PC=0x00 inst=0x01400513 -> PC=0x04 | ra=0x00000000 a0=0x00000014 x0=0
  PC=0x04 inst=0x010000e7 -> PC=0x10 | ra=0x00000008 a0=0x00000014 x0=0
  PC=0x10 inst=0x00a50513 -> PC=0x14 | ra=0x00000008 a0=0x0000001e x0=0
  PC=0x14 inst=0x00008067 -> PC=0x08 | ra=0x00000008 a0=0x0000001e x0=0
  PC=0x08 inst=0x00c000e7 -> PC=0x0c | ra=0x0000000c a0=0x0000001e x0=0
  PC=0x0c inst=0x00100073 -> PC=0x0c | ra=0x0000000c a0=0x0000001e x0=0
  ebreak PASS
  ```

### E5-13 NPC 的 addi

**题目。** 按模块化思路搭建 `minirv NPC`（[npc/e5_minirv/npc/](npc/)），先将 `pc`/`inst` 拉到顶层由 C++ 侧提供指令存储器，在 RTL 中实现 `addi` 指令并验证取指、程序装载、执行拍数和寄存器写回。

- **模块化搭建过程。**
  1. **构建系统**：编写 [npc/Makefile](npc/Makefile)，纯 Verilator 命令行仿真，复用 `npc/vsrc/` 下的 `Reg.v` 与 `MuxKey*.v`，构建产物统一放至 `npc/build/e5_minirv_npc/`（已由 `.gitignore` 忽略），保留 `$(call git_commit, "sim RTL")` 与 `NEMU_HOME` 兜底，支持 `make lint`、`make run`、`make TRACE=1 run`。
  2. **逐模块实现**：
     - [ifu.v](npc/vsrc/ifu.v)：例化 `Reg #(32, 32'd0)` 维护 `pc`，每拍同步更新 `next_pc`。
     - [idu.v](npc/vsrc/idu.v)：按 RV32E 拆分 `opcode`/`funct3`/`rd`/`rs1`/`rs2`（寄存器编号取低 4 位），用 `{{20{inst[31]}}, inst[31:20]}` 符号扩展生成 `imm_i`，识别 `is_addi` 并输出 `rf_wen`。
     - [RegisterFile.v](npc/vsrc/RegisterFile.v)：16×32 位寄存器堆，加 `/* verilator public_flat_rd */` 供 C++ 通过 `dut.rootp->top__DOT__u_rf__DOT__rf[i]` 读取；采用**读写双保护**（`waddr != 0` 才写，读 `0` 号寄存器组合返回 `0`）。
     - [exu.v](npc/vsrc/exu.v)：32 位加法 `exu_res = rdata1 + imm`。
     - [lsu.v](npc/vsrc/lsu.v)：本阶段无访存指令，先直通 `lsu_res = exu_res` 占位。
     - [wbu.v](npc/vsrc/wbu.v)：`wdata = lsu_res`，`next_pc = pc + 32'd4`。
     - [top.v](npc/vsrc/top.v)：例化并连接上述 6 个子模块；E5-13 阶段针对尚未接入的 `rdata2` 与 RV32E 高位 `inst[19,11]` 用局部 `/* verilator lint_off UNUSEDSIGNAL */` 通过 `-Wall` 零警告检查。
  3. **仿真时序**：`reset(10)` 复位 `pc = 0`；每拍先 `dut.inst = pmem_read(cur_pc)`，再 `single_cycle()`（`clk=0; eval()` 稳定组合逻辑，`clk=1; eval()` 同步写 `rf[rd]` 并更新 `pc`）。

- **测试输入与实测。** 装入 5 条 `addi` 覆盖正数、累加、负立即数符号扩展（`-5`、`-1`）及 `x0` 写保护（`addi zero, zero, 100`），`make -C npc/e5_minirv/npc lint` 零警告，仿真 5 拍全部通过断言：

  ```text
  cyc=1 PC=0x00 inst=0x01400513 -> PC=0x04 | x0=0 ra=0x00000000 a0=20 a1=0
  cyc=2 PC=0x04 inst=0x00a50513 -> PC=0x08 | x0=0 ra=0x00000000 a0=30 a1=0
  cyc=3 PC=0x08 inst=0xffb50593 -> PC=0x0c | x0=0 ra=0x00000000 a0=30 a1=25
  cyc=4 PC=0x0c inst=0xfff00093 -> PC=0x10 | x0=0 ra=0xffffffff a0=30 a1=25
  cyc=5 PC=0x10 inst=0x06400013 -> PC=0x14 | x0=0 ra=0xffffffff a0=30 a1=25
  E5-13 addi NPC PASS
  ```

### E5-14 NPC 的 jalr

**题目。** 在 NPC 中加入 `jalr` 指令，复跑 E5-05 的 `_start -> fun -> halt` 程序，核对每拍状态轨迹是否与 `minirvEMU` 一致。

- **改动点。**
  - `idu.v`：增加 `is_jalr = (opcode == 7'b1100111) && (funct3 == 3'b000)`，并将 `rf_wen = is_addi || is_jalr`。
  - `exu.v`：直接复用 `rdata1 + imm` 计算跳转基地址。
  - `wbu.v`：新增 `is_jalr` 输入，`snpc = pc + 32'd4`，`jalr_target = {lsu_res[31:1], 1'b0}`（按手册清零最低位）；`is_jalr` 为真时 `wdata` 选 `snpc`、`next_pc` 选 `jalr_target`。
  - 同步时序天然保证 `rd == rs1` 时先用组合逻辑读出的旧 `rdata1` 算目标地址，时钟上升沿再同时更新 `rf[rd]` 和 `pc`。

- **实测。** 装入 E5-05 原程序（`0x0c` 为自环 `0x00c00067`），运行 6 拍与 [E5-05](#e5-05-两条指令的-minirvemu) 的 `minirvEMU` 轨迹逐拍完全一致：

  ```text
  cyc=1 PC=0x00 inst=0x01400513 -> PC=0x04 | ra=0x00000000 a0=0x00000014 x0=0
  cyc=2 PC=0x04 inst=0x010000e7 -> PC=0x10 | ra=0x00000008 a0=0x00000014 x0=0
  cyc=3 PC=0x10 inst=0x00a50513 -> PC=0x14 | ra=0x00000008 a0=0x0000001e x0=0
  cyc=4 PC=0x14 inst=0x00008067 -> PC=0x08 | ra=0x00000008 a0=0x0000001e x0=0
  cyc=5 PC=0x08 inst=0x00c000e7 -> PC=0x0c | ra=0x0000000c a0=0x0000001e x0=0
  cyc=6 PC=0x0c inst=0x00c00067 -> PC=0x0c | ra=0x0000000c a0=0x0000001e x0=0
  E5-14 jalr NPC PASS
  ```

### E5-15 Verilator DPI-C 示例

**题目。** 阅读 Verilator 手册中的 DPI-C 章节，独立跑通官方 `add(1, 2)` 示例并保存命令与输出。

- **源码。** 保存在 [dpi_example/our.v](dpi_example/our.v)（通过 `import "DPI-C" function int add (input int a, input int b);` 调用 C 函数并在 `$display` 后 `$finish`）和 [dpi_example/sim_main.cpp](dpi_example/sim_main.cpp)（包含 `Vour__Dpi.h` 与 `svdpi.h`，实现 `int add(int a, int b)`）。
- **复现命令。**

  ```bash
  verilator -Wall --cc --exe --build --Mdir npc/build/e5_dpi_example -o Vour \
    npc/e5_minirv/dpi_example/our.v npc/e5_minirv/dpi_example/sim_main.cpp \
    && ./npc/build/e5_dpi_example/Vour
  ```

- **实测输出。**

  ```text
  00000001 + 00000002 = 00000003
  - npc/e5_minirv/dpi_example/our.v:5: Verilog $finish
  ```

### E5-16 NPC 的 ebreak

**题目。** 通过 DPI-C 机制在 RTL 中实现 `ebreak` 指令，使程序执行到 `0x0c <halt>` 时自动通知 C++ 仿真环境结束循环。

- **实现。**
  - `idu.v`：识别 `is_ebreak = (inst == 32'h00100073)`（全 32 位比对，同时自然消除了 `inst[19,11]` 的未用位告警）。
  - `wbu.v`：导入 `import "DPI-C" function void npc_ebreak();`，在 `always @(posedge clk)` 中仅当 `!rst && is_ebreak` 时调用 `npc_ebreak()`（避免复位态或组合毛刺误触发）；同时 `next_pc` 在 `is_ebreak` 有效时保持 `pc` 不变，与 `minirvEMU` 终态一致。
  - `main.cpp`：实现 `extern "C" void npc_ebreak() { npc_halted = true; }`，主循环改为 `while (!npc_halted)`。

- **实测。** 将 `0x0c <halt>` 替换为 `0x00100073`，在第 6 拍命中 `ebreak` 后自动退出循环，终态 `PC = 0x0c`、`ra = 0x0c`、`a0 = 30`、`x0 = 0`：

  ```text
  cyc=1 PC=0x00 inst=0x01400513 -> PC=0x04 | ra=0x00000000 a0=0x00000014 x0=0
  cyc=2 PC=0x04 inst=0x010000e7 -> PC=0x10 | ra=0x00000008 a0=0x00000014 x0=0
  cyc=3 PC=0x10 inst=0x00a50513 -> PC=0x14 | ra=0x00000008 a0=0x0000001e x0=0
  cyc=4 PC=0x14 inst=0x00008067 -> PC=0x08 | ra=0x00000008 a0=0x0000001e x0=0
  cyc=5 PC=0x08 inst=0x00c000e7 -> PC=0x0c | ra=0x0000000c a0=0x0000001e x0=0
  cyc=6 PC=0x0c inst=0x00100073 -> PC=0x0c | ra=0x0000000c a0=0x0000001e x0=0
  E5-16 ebreak NPC PASS (halted at PC=0x0c after 6 cycles)
  ```

### E5-17 完整 minirv NPC

**题目。** 通过 DPI-C `pmem_read` / `pmem_write` 实现取指与访存，补全 `add`、`lui`、`lw`、`lbu`、`sw`、`sb` 全部 8 条 `minirv` 指令 + `ebreak`，并在 NPC 上复跑 `minirvEMU` 的全部测试用例。

#### 1. 模块接口总览

顶层 [top.v](npc/vsrc/top.v) 仅保留 `clk`、`rst` 输入以及观测输出 `pc`、`inst`（取指已完全下沉到 `ifu.v` 的 DPI-C `pmem_read`）：

| 模块 | 文件 | 输入端口 | 输出端口 | 核心职责 |
| :--- | :--- | :--- | :--- | :--- |
| `ifu` | [ifu.v](npc/vsrc/ifu.v) | `clk`, `rst`, `next_pc[31:0]` | `pc[31:0]`, `inst[31:0]` | `Reg #(32,0)` 存 `pc`；非复位态调用 `pmem_read(pc)` 取指，复位态输出 NOP (`0x00000013`) |
| `idu` | [idu.v](npc/vsrc/idu.v) | `inst[31:0]` | `rd[3:0]`, `rs1[3:0]`, `rs2[3:0]`, `imm[31:0]`, `rf_wen`, `is_add`, `is_lui`, `is_jalr`, `mem_ren`, `is_lbu`, `mem_wen`, `is_sb`, `is_ebreak` | 译码 8 条指令 + `ebreak`；用 `MuxKeyWithDefault` 选择 I/S/U 三种立即数 |
| `RegisterFile` | [RegisterFile.v](npc/vsrc/RegisterFile.v) | `clk`, `raddr1[3:0]`, `raddr2[3:0]`, `wdata[31:0]`, `waddr[3:0]`, `wen` | `rdata1[31:0]`, `rdata2[31:0]` | RV32E 16×32 位寄存器堆，`x0` 读写双保护 |
| `exu` | [exu.v](npc/vsrc/exu.v) | `rdata1[31:0]`, `rdata2[31:0]`, `imm[31:0]`, `is_add`, `is_lui` | `exu_res[31:0]` | 统一单加法器：`op1 = is_lui ? 0 : rdata1`，`op2 = is_add ? rdata2 : imm`，`exu_res = op1 + op2` |
| `lsu` | [lsu.v](npc/vsrc/lsu.v) | `clk`, `rst`, `exu_res[31:0]`, `rdata2[31:0]`, `mem_ren`, `is_lbu`, `mem_wen`, `is_sb` | `lsu_res[31:0]` | 组合读 `pmem_read`（仅 `mem_ren` 有效）+ `MuxKey` 字节提取；上升沿 `!rst && mem_wen` 调用 `pmem_write` |
| `wbu` | [wbu.v](npc/vsrc/wbu.v) | `clk`, `rst`, `pc[31:0]`, `lsu_res[31:0]`, `is_jalr`, `is_ebreak` | `wdata[31:0]`, `next_pc[31:0]` | 生成写回数据与下一拍 `pc`；上升沿 `!rst && is_ebreak` 触发 DPI-C `npc_ebreak()` |

#### 2. DPI-C 访存约定与写掩码（`wmask`）

C++ 侧（[main.cpp](npc/csrc/main.cpp)）统一按 4 字节对齐字操作 `addr = raddr/waddr & ~0x3u`：
- **`pmem_read(int raddr)`**：返回 `M[(raddr & ~0x3u) >> 2]`。RTL 的 `lsu.v` 仅在 `mem_ren` 有效时调用，避免算术指令产生越界读。
- **`pmem_write(int waddr, int wdata, char wmask)`**：按 `wmask[3:0]` 逐字节更新 `M[(waddr & ~0x3u) >> 2]`，仅在 `posedge clk` 且 `!rst && mem_wen` 时调用，避免组合毛刺误写。

| 指令 | `exu_res[1:0]` | RTL 侧读/写处理 | `wmask`（8 位） | `wdata` 传参 |
| :--- | :---: | :--- | :---: | :--- |
| `lw` | `2'b00` | 直接返回 32 位 `rdata_word` | — | — |
| `lbu` | `2'b00` / `01` / `10` / `11` | `MuxKey` 按小端选 `rdata_word[7:0]` ~ `[31:24]`，高 24 位补 0 | — | — |
| `sw` | `2'b00` | 4 字节全写 | `8'h0f` (`0000_1111`) | `rdata2` |
| `sb` | `2'b00` | 写第 0 字节（`[7:0]`） | `8'h01` (`0000_0001`) | `{4{rdata2[7:0]}}` |
| `sb` | `2'b01` | 写第 1 字节（`[15:8]`） | `8'h02` (`0000_0010`) | `{4{rdata2[7:0]}}` |
| `sb` | `2'b10` | 写第 2 字节（`[23:16]`） | `8'h04` (`0000_0100`) | `{4{rdata2[7:0]}}` |
| `sb` | `2'b11` | 写第 3 字节（`[31:24]`） | `8'h08` (`0000_1000`) | `{4{rdata2[7:0]}}` |

> `sb` 将 `rdata2[7:0]` 复制 4 份广播到 4 个字节槽位，再配合 `sb_wmask = 8'b0000_0001 << exu_res[1:0]`，无需移位 32 位数据即可精准写入目标字节。

#### 3. 复现命令与全量实测

```bash
# 静态检查（0 警告）
make -C npc/e5_minirv/npc lint

# 编译并运行全量 7 组测试（复跑 E5-05 ~ E5-12 全部用例 + jalr 边界）
make -C npc/e5_minirv/npc run

# 如需导出 VCD 波形（生成至 npc/build/e5_minirv_npc/wave.vcd）
make -C npc/e5_minirv/npc TRACE=1 run
```

实测结果（全部 7 组用例自动运行至 `ebreak` 停机并通过断言，含 `TRACE=1` 波形导出验证）：

```text
=== E5-05/12 _start->fun->halt (entry=0x00) ===
cyc=1 PC=0x00 inst=0x01400513 -> PC=0x04 | ra=0x00000000 a0=0x00000014 x0=0
cyc=2 PC=0x04 inst=0x010000e7 -> PC=0x10 | ra=0x00000008 a0=0x00000014 x0=0
cyc=3 PC=0x10 inst=0x00a50513 -> PC=0x14 | ra=0x00000008 a0=0x0000001e x0=0
cyc=4 PC=0x14 inst=0x00008067 -> PC=0x08 | ra=0x00000008 a0=0x0000001e x0=0
cyc=5 PC=0x08 inst=0x00c000e7 -> PC=0x0c | ra=0x0000000c a0=0x0000001e x0=0
cyc=6 PC=0x0c inst=0x00100073 -> PC=0x0c | ra=0x0000000c a0=0x0000001e x0=0
minirv NPC [addi/jalr/ebreak] PASS
minirv NPC [negative addi]    PASS
minirv NPC [add/lui]          PASS
minirv NPC [lw/sw]            PASS
minirv NPC [lbu]              PASS
minirv NPC [sb]               PASS
minirv NPC [jalr edge]        PASS
ALL E5-17 minirv NPC TESTS PASS!
```
