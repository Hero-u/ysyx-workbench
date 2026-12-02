# E4 处理器的仿真和验证 — 实验与复习记录

本文档记录 `ysyx-workbench/npc` 在 **E4 处理器的仿真和验证** 阶段的完成过程、架构笔记、复现命令与踩坑总结，方便后续随时复习与复现。

---

## 一、实验目录与不覆盖运行方式

为了避免每个实验相互覆盖 RTL / 约束 / C++ / Makefile，本项目约定：
- **公共模板库**（`npc/vsrc/`）：`Reg.v`、`MuxKeyInternal.v`、`MuxKey.v`、`MuxKeyWithDefault.v`，所有实验自动引入复用。
- **独立实验目录**（`npc/e4_exps/<实验名>/`）：每个实验各自保存 `vsrc/`、`constr/`、`csrc/`，构建产物独立隔离在 `npc/build/<实验名>/`。
- **一键切换命令**（无需修改 `Makefile`）：
  ```bash
  # 静态代码检查
  make -C npc EXP=<实验名> lint

  # 编译并启动 NVBoard（自动记录 tracer-ysyx 追踪）
  make -C npc EXP=<实验名> run

  # 仅清理该实验的构建产物
  make -C npc EXP=<实验名> clean
  ```

---

## 二、前置任务归档（已完成）

### 1. Verilator 环境与基础仿真
- **完成内容**：
  - 安装 Verilator `5.054` 与 GTKWave，配置 `NPC_HOME`、`NVBOARD_HOME`。
  - 实现 Hello 示例（`vsrc/example.v` + `csrc/main_hello.cpp`）、双控开关组合逻辑（`vsrc/top.v` + `csrc/main_switch.cpp`）及 VCD 波形导出（`csrc/main_wave.cpp` → `wave.vcd`）。
- **核心知识点**：
  - 组合逻辑仿真只需驱动输入并调用 `top.eval()`；波形记录需开启 `context.traceEverOn(true)`、调用 `top.trace(&wave, 99)`、每次推进时间后 `wave.dump(context.time())`。

### 2. 修复 git 开发追踪（`tracer-ysyx`）
- **踩坑与根因**：
  - 根目录 `Makefile` 定义了 `YSYX_HOME = $(NEMU_HOME)/..`（不可修改追踪代码）。在尚未初始化 `nemu` 时 `NEMU_HOME` 为空，导致 `YSYX_HOME` 变成 `/..`、`flock //.git/` 静默失败，`tracer-ysyx` 分支未生成。
- **解决办法**：
  - 在 `npc/Makefile` 的 `include ../Makefile` 前增加兜底：当 `NEMU_HOME` 为空时 `export NEMU_HOME := $(abspath .)`（指向真实存在的 `npc/`），使 `$(NEMU_HOME)/..` 指向 `ysyx-workbench/`。
  - 在 `npc/.gitignore` 中放行 `!*.nxdc` 和 `!*.md`。
- **验证方法**：`git branch -a` 与 `git log tracer-ysyx -n 3` 可见 `> sim RTL` 提交记录。

### 3. NVBoard 接入与双控开关（排错记录）
- **完成内容**：
  - 运行 `make -C nvboard/example run` 理解 `auto_pin_bind.py`、`nvboard.mk`、`.nxdc` 约束与 C++ 驱动整条链路。
  - 在 `npc/` 下完成双控开关接入 NVBoard（`vsrc/top.v` + `constr/switch.nxdc` + `csrc/main_nvboard.cpp`）。
- **踩坑与根因（XWayland 静态画面滞后）**：
  - 现象：Ubuntu 22.04 GNOME Wayland 下，SDL2 默认走 `drv=x11`（XWayland），双控开关点击 `SW0` 后画布像素已变绿（`0xff48b348`），但静态电路不再继续调用 `SDL_RenderPresent()`，导致最后一帧滞留在 XWayland 提交队列中，看起来开关没变色，点其他按钮才刷新。
  - 解决：修改 `nvboard/src/nvboard.cpp`，把 `bool need_redraw` 改为 `int redraw_cnt = 3`，每次组件变化后连续提交 3 帧冲刷缓冲队列，问题彻底解决。
- **复现命令**：
  ```bash
  make -C npc TOPNAME=top NXDC_FILES=constr/switch.nxdc CSRCS=$(pwd)/npc/csrc/main_nvboard.cpp run
  ```

### 4. 流水灯（时序逻辑）+ 结构化模板 + Verilator Lint
- **完成内容**：
  - 先用 `always @(posedge clk)` 跑通 16 位流水灯（`vsrc/light.v` + `constr/light.nxdc` + `csrc/main_light.cpp`），观察 `LD0 -> LD15` 从右向左循环点亮。
  - 改用官方结构化模板 `Reg`、`MuxKey` 重写 `vsrc/light.v`（无 `always` 块），并将模板拆分为单模块单文件（`Reg.v`、`MuxKeyInternal.v`、`MuxKey.v`、`MuxKeyWithDefault.v`），`-Wall` 零警告通过。
- **核心知识点与踩坑**：
  - **时序逻辑仿真驱动**：需要 `single_cycle()`（翻转 `clk` 0→1 并 `eval()`）和上电 `reset(10)`；`clk`/`rst` 由 C++ 驱动，不写进 `.nxdc`。
  - **端口类型**：用 `Reg` 子模块驱动顶层输出时，`output reg [15:0] led` 必须改为 `output [15:0] led`（子模块输出只能连到 `wire`）。
  - **Lint 检查**：`VERILATOR_CFLAGS` 中常驻 `-Wall` 即可每次编译自动静态检查；`--lint-only` 与 `--cc --build` 互斥，应独立做成 `make lint` 快速查错。
  - **Makefile 细节**：变量赋值行末尾不要写行内 `# 注释`，否则 Make 会保留注释前的空格进变量值。
- **复现命令**：
  ```bash
  make -C npc lint && make -C npc clean && make -C npc run
  ```

---

## 三、数字电路与计算机组成必做实验进度

| 实验 | 目录 (`npc/e4_exps/...`) | 状态 | 核心内容 |
| :--- | :--- | :---: | :--- |
| 实验二：译码器和编码器 | `exp2_encode83` | 已完成 | 8-3 优先编码器 + 输入有效指示位 + 七段数码管显示 |
| 实验三：加法器与 ALU | `exp3_alu` | 已完成 | 4 位带符号补码加减法、溢出/进位/零标志、ALU |
| 实验六：移位寄存器及桶形移位器 | `exp6_shift` | 已完成 | LFSR 伪随机数生成器、8 位桶形移位器 |
| 实验七：状态机及键盘输入 | `exp7_keyboard` | 已完成 | PS/2 键盘接收、通码/断码状态机、按键计数与 ASCII 显示 |
| 实验八：VGA 接口控制器实现 | `exp8_vga` | 已完成 | 640x480@60Hz 行场同步时序、显存读图输出 |

---

## 四、各数字电路实验归档

### 实验二：译码器和编码器（`exp2_encode83`）
- **实验目标**：实现带使能端和有效指示位的 8-3 高位优先编码器，并将编码结果同步输出到 LED 与七段数码管。
- **核心模块**（`npc/e4_exps/exp2_encode83/vsrc/`）：
  - `encode83.v`：纯数据流实现高位优先编码（`valid = en & (|x)`，从 `x[7]` 向下逐级优先级选择 `y[2:0]`）。
  - `bcd7seg.v`：使用 `MuxKeyWithDefault #(16, 4, 8)` 实现 4 位十六进制（`0 ~ F`）到 NVBoard 共阳极七段数码管（低电平有效，`{A,B,C,D,E,F,G,DP}`）的译码，可直接在后续实验中复用。
  - `top.v`：顶层实例化连接 `encode83` 与 `bcd7seg`，无有效输入（`valid == 0`）时熄灭数码管（`8'b1111_1111`）。
- **引脚映射**（`constr/top.nxdc`）：`x -> SW7..SW0`、`en -> SW8`、`y -> LD2..LD0`、`valid -> LD4`、`seg0 -> SEG0A..SEG0G, DEC0P`。
- **核心知识点与踩坑**：
  - 8-3 编码器的输入 `x[7:0]` 是 8 根独立请求位线（找最高位 `1` 的编号），而不是把 `x` 当成十进制整数 `0~7`。
  - 增加 `valid` 指示位用于区分“第 0 位有效（`x=8'b0000_0001`）”和“全 0 无输入（`x=8'b0000_0000`）”。
  - NVBoard 七段数码管为共阳极（`0` 亮、`1` 灭），位序高位到低位为 `A..G, DP`。
- **复现命令**：
  ```bash
  make -C npc EXP=exp2_encode83 lint && make -C npc EXP=exp2_encode83 run
  ```

### 实验三：加法器与 ALU（`exp3_alu`）
- **实验目标**：实现 4 位带符号补码 ALU，支持加、减、取反、与、或、异或、有符号比较（`A < B`）与判等（`A == B`）共 8 种运算，并输出 `carry`、`overflow`、`zero` 标志位。
- **核心模块**（`npc/e4_exps/exp3_alu/vsrc/`）：
  - `alu.v`：统一加减法器（减法、比较、判等复用 `A + (~B) + 1`）+ 4 种逻辑运算 + `MuxKeyWithDefault #(8, 3, 4)` 汇总输出；无 `always` 块、零警告通过 `-Wall`。
  - `bcd7seg.v`：复用实验二的七段数码管译码模块。
  - `top.v`：顶层实例化连接 `alu` 与 `bcd7seg`，将 `result` 以十六进制显示在 `seg0`。
- **引脚映射**（`constr/top.nxdc`）：`a -> SW3..SW0`、`b -> SW7..SW4`、`op -> SW10..SW8`、`result -> LD3..LD0`、`carry -> LD5`、`overflow -> LD6`、`zero -> LD7`、`seg0 -> SEG0A..SEG0G, DEC0P`。
- **核心知识点与踩坑**：
  - **减最小负数（`-8`）溢出判断**：必须用取反未加 1 的 `b_xor[3]` 与 `a[3]` 比较同号性（`(a[3] == b_xor[3]) & (add_res[3] != a[3])`），才能正确检测 `0 - (-8)` 溢出；先算 `(~b)+1` 再判符号会漏判 `-8`。
  - **有符号比较**：利用减法结果与溢出位 `less_signed = add_res[3] ^ add_of`，即使减法溢出（如 `-8 - 1`）也能正确得出 `A < B`。
  - **零标志**：使用一元约简 `~(|result)` 替代比较器。
- **复现命令**：
  ```bash
  make -C npc EXP=exp3_alu lint && make -C npc EXP=exp3_alu run
  ```

### 实验六：移位寄存器及桶形移位器（`exp6_shift`）
- **实验目标**：实现 8 位 LFSR 伪随机数发生器（周期 255），用按钮步进触发，并将 8 位结果同时显示在 LED 与两位十六进制七段数码管上；同时掌握移位寄存器与 3 级组合逻辑桶形移位器原理。
- **核心模块**（`npc/e4_exps/exp6_shift/vsrc/`）：
  - `lfsr.v`：使用 `Reg #(8, 8'b0000_0001)` 模板实现 8 位右移 LFSR，反馈位 `x8 = x4 ^ x3 ^ x2 ^ x0`，并加入全 0 自恢复保护（`00 -> 01`）。
  - `bcd7seg.v`：复用七段数码管译码模块。
  - `top.v`：使用 1 位 `Reg` 对 `BTNC` 做上升沿检测产生单周期写使能 `btn_posedge = btn & (~btn_prev)`，并将 `led[7:4]` 与 `led[3:0]` 分别译码到 `seg1` 和 `seg0`。
- **引脚映射**（`constr/top.nxdc`）：`btn -> BTNC`、`led -> LD7..LD0`、`seg0 -> SEG0*`、`seg1 -> SEG1*`（`clk`/`rst` 由 C++ 驱动）。
- **核心知识点与踩坑**：
  - **禁止把按钮直接当 `clk`**：保持单一系统时钟 `clk`，用 1 拍延迟寄存器提取按钮上升沿 `btn & (~btn_prev)` 去驱动 `.wen`，既满足同步电路规范，又能精确每按一次步进 1 拍。
  - **时序逻辑 C++ 驱动**：有 `clk`/`rst` 的实验必须用带 `single_cycle()` 与 `reset(10)` 的 `main.cpp`（不能沿用组合逻辑版仅调 `dut.eval()`）。
  - **位宽对齐**：NVBoard 数码管带小数点共 8 位（`[7:0]`），且 8 位数据拆成高 4 位 `led[7:4]` 与低 4 位 `led[3:0]` 分别显示。
- **复现命令**：
  ```bash
  make -C npc EXP=exp6_shift lint && make -C npc EXP=exp6_shift run
  ```

### 实验七：状态机及键盘输入（`exp7_keyboard`）
- **实验目标**：实现 PS/2 键盘单按键扫描码、ASCII 码显示与累计按键次数统计（按住不放只计 1 次，松开按键低四位数码管全灭）。
- **核心模块**（`npc/e4_exps/exp7_keyboard/vsrc/`）：
  - `ps2_keyboard.v`：3 拍同步链检测 `ps2_clk` 下降沿，接收 11 bit 帧（起始位 0 + 8 位数据 + 奇校验 + 停止位 1），校验通过后输出单周期脉冲 `data_valid` 与 `data[7:0]`。
  - `kbd_fsm.v`：用 `Reg` + `MuxKeyWithDefault` 实现三状态机（`S_IDLE` / `S_PRESSED` / `S_BREAK`），仅在 `S_IDLE -> S_PRESSED` 边累加 `key_cnt` 并锁存 `cur_key`，忽略 `0xE0` 扩展前缀，遇到 `0xF0` 进入 `S_BREAK` 吸收松开键码。
  - `scancode2ascii.v`：用 `MuxKeyWithDefault #(36, 8, 8)` 实现 `a~z`、`0~9` 的 AT Set-2 扫描码到 ASCII 查找表。
  - `top.v`：顶层连接 3 个核心模块与 6 个 `bcd7seg`，布局为 `[seg7 seg6] 次数 | [seg5 seg4] 熄灭分隔 | [seg3 seg2] ASCII | [seg1 seg0] 扫描码`。
- **引脚映射**（`constr/top.nxdc`）：`ps2_clk -> PS2_CLK`、`ps2_data -> PS2_DAT`、`seg0~seg7 -> SEG0*~SEG7*`。
- **核心知识点与踩坑**：
  - **同步链复位假边沿 bug**：NVBoard 虚拟 PS/2 键盘空闲时 `ps2_clk` 初始电平为 `0`（真实键盘为 `1`）。若复位时将 `ps2_clk_sync` 硬赋为 `3'b111`，复位释放后会凭空触发 1 次假下降沿，导致接收帧计数器 `count` 永久错位 1 位、所有按键校验失败。解决：复位期间也让 `ps2_clk_sync` 持续采样真实引脚电平 `ps2_clk_sync <= {ps2_clk_sync[1:0], ps2_clk}`。
  - **NVBoard 使用提醒**：不要鼠标点中右侧 UART 终端（保持黑色光标），否则键盘事件会被 UART 截获。
- **复现命令**：
  ```bash
  make -C npc EXP=exp7_keyboard lint && make -C npc EXP=exp7_keyboard run
  ```

### 实验八：VGA 接口控制器实现（`exp8_vga`）
- **实验目标**：实现 640×480@60Hz VGA 时序控制器与 24-bit 静态显存，在 NVBoard 上显示静态图片，并提供自定义图片转 `.hex` 工具。
- **核心模块**（`npc/e4_exps/exp8_vga/vsrc/`）：
  - `vga_ctrl.v`：使用两个 `Reg #(10, 10'd1)` 实现 800×525 扫描计数（`x_cnt`/`y_cnt`），产生 `hsync`、`vsync`、`valid` 及有效坐标 `h_addr (0~639)`、`v_addr (0~479)`，无 `always` 块。
  - `vmem.v`：按列对齐的 24-bit 真彩色显存（`{h_addr[9:0], v_addr[8:0]}`，640×512 = 327680 字），启动时 `$readmemh` 读取 `e4_exps/exp8_vga/resource/picture.hex`，并用 `in_screen` 边界判断确保 10 位 `v_addr` 全位宽有效、零 `UNUSEDSIGNAL` 警告。
  - `top.v`：顶层实例化连接 `vga_ctrl` 与 `vmem`。
  - `scripts/img2hex.py`：使用 Pillow 将任意 PNG/JPG/BMP 等比缩放或拉伸为 640×512 24-bit `.hex` 显存文件（替换图片无需重编 RTL）。
- **引脚映射**（`constr/top.nxdc`）：`VGA_VSYNC`、`VGA_HSYNC`、`VGA_BLANK_N`、`VGA_R/G/B`（`VGA_CLK` 在 NVBoard 中无需绑定）。
- **核心知识点与踩坑**：
  - `$readmemh` 的相对路径以进程启动目录为基准。`make -C npc ...` 从 `npc/` 启动仿真，因此使用 `e4_exps/exp8_vga/resource/picture.hex`。
  - 480 行对齐到 512 行后可直接用位拼接 `{h_addr, v_addr[8:0]}` 寻址，省去硬件乘法器。
- **复现命令**：
  如果新检出的工作区缺少生成的 `picture.hex`，先在仓库根目录执行 `python3 npc/e4_exps/exp8_vga/scripts/img2hex.py <图片路径>`。
  ```bash
  make -C npc EXP=exp8_vga lint && make -C npc EXP=exp8_vga run
  ```

---

## 五、sCPU / sEMU / DiffTest 归档

### 1. 用 RTL 实现简单处理器 sCPU（`npc/e4_exps/scpu/`）
- **指令集规范**：遵循 v26.07 F6 的 **sISA v2.0**（8 位 `PC`、4×8 位 `GPR`、`add` / `io` / 增强 `li` / 相对跳转 `bner0` 4 条定长 8 位指令，支持 LED / 数码管 / 开关 / 按钮 4 类外设）。
- **核心模块**（全程 `Reg` + `MuxKey` 模板，零 `always`、`-Wall` 零警告）：
  - `rom.v`：256×8 只读指令存储器，存放 `1+2+...+10 = 55 (0x37)` 的 12 条机器码。
  - `gpr.v`：4×8 通用寄存器堆（2 读 1 写），使用 `/* verilator public_flat_rd */` 暴露 `r0~r3` 供 DiffTest 访问。
  - `scpu.v`：单周期数据通路与译码控制（读口 1 复用、PC 加法器复用、`offset` 4→8 位符号扩展、LED/数码管输出保持寄存器）。
  - `top.v` + `main.cpp`：接入 NVBoard，并支持终端逐拍打印 `PC`、`R0~R3`、`LED` 轨迹，停机后自动停止打印。
- **复现命令**：
  ```bash
  make -C npc EXP=scpu lint && make -C npc EXP=scpu run
  ```

### 2. 指令集模拟器 sEMU（`npc/e4_exps/semu/sEMU.c`）
- **核心思路**：用 C 语言状态机直接实现 sISA v2.0 状态机（`PC`、`R[4]`、`M[256]` + `inst_cycle()`），无需关心电路结构、端口复用、时序与面积功耗，仅用 ~80 行 C 代码即可精确模拟指令语义。
- **对比 `sEMU` 和 `sCPU`（E4 思考题）**：
  - `sEMU`（软件模拟器）顺序执行，只需关心 **ISA 指令语义对不对**，开发调试成本极低，适合做功能验证的黄金参考模型（REF）。
  - `sCPU`（RTL 处理器）并行硬件执行，必须关心 **数据通路冲突**（读口复用、PC 加法器复用）、**端口/位宽对齐**、**时序、面积、功耗与频率**。
- **复现命令**：
  ```bash
  mkdir -p npc/build/semu
  gcc -Wall -Wextra -Werror npc/e4_exps/semu/sEMU.c -o npc/build/semu/sEMU && ./npc/build/semu/sEMU
  ```

### 3. sCPU 与 sEMU 接入 DiffTest（`npc/e4_exps/scpu/csrc/`）
- **让 sCPU 和 sEMU 进行 DiffTest**：
  - 将 sEMU 去掉 `main()` 改为库文件 `sEMU.h` + `sEMU.cpp`，放到 `npc/e4_exps/scpu/csrc/` 下由 `Makefile` 自动链接进 Verilator 仿真。
  - 在 `main.cpp` 中每执行 1 拍 `single_cycle()`（DUT）同步执行 1 步 `ref_inst_cycle()`（REF），通过 `dut.rootp` 读取 `pc_reg` 与 `r0~r3`。
- **完善报错信息 & 让 DiffTest 检查 PC 值**：
  - `difftest_check()` 同时比对 **Next PC** 与全部 **4 个 GPR（`R0~R3`）**。
  - 一旦出现差异，立即输出出错周期 `Cycle`、触发错误的 `Exec PC` 与指令机器码 `inst`、DUT 与 REF 的 `Next PC` 和逐个 `R[0..3]` 对照并用 `<-- DIFF!` 标注出差异项，随即中止仿真。
- **故障注入验证方法**：
  - **测试 GPR 检测**：在 `scpu.v` 中临时把 `add_res = rdata1 + rdata2` 改成 `rdata1 + rdata2 + 8'd1`，DiffTest 会在 `cyc=3`（`Exec PC=2, inst=0x01`）第一时间抓出 `GPR R[0]` 不一致。
  - **测试 PC 检测**：在 `scpu.v` 中临时把 `offset_sext` 改错（如零扩展 `{4'b0, offset}` 替代符号扩展），DiffTest 会在 `cyc=9`（`Exec PC=8, inst=0xf9`）当拍抓出 `Next PC` 不一致（即使 GPR 没变）。
- **复现命令**：
  ```bash
  make -C npc EXP=scpu run
  ```
