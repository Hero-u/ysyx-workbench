# E4 处理器的仿真和验证 — 实验与复习记录

本文档记录 `ysyx-workbench/npc` 在 **E4 处理器的仿真和验证** 阶段的完成过程、架构笔记、复现命令与踩坑总结，方便后续随时复习与复现。

---

## 一、实验目录与不覆盖运行方式

为了避免每个实验相互覆盖 RTL / 约束 / C++ / Makefile，本项目约定：
- **公共模板库**（`npc/vsrc/`）：`Reg.v`、`MuxKeyInternal.v`、`MuxKey.v`、`MuxKeyWithDefault.v`，所有实验自动引入复用。
- **独立实验目录**（`npc/exps/<实验名>/`）：每个实验各自保存 `vsrc/`、`constr/`、`csrc/`，构建产物独立隔离在 `npc/build/<实验名>/`。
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

| 实验 | 目录 (`npc/exps/...`) | 状态 | 核心内容 |
| :--- | :--- | :---: | :--- |
| 实验二：译码器和编码器 | `exp2_encode83` | 已完成 | 8-3 优先编码器 + 输入有效指示位 + 七段数码管显示 |
| 实验三：加法器与 ALU | `exp3_alu` | 已完成 | 4 位带符号补码加减法、溢出/进位/零标志、ALU |
| 实验六：移位寄存器及桶形移位器 | `exp6_shift` | 进行中 | LFSR 伪随机数生成器、8 位桶形移位器 |
| 实验七：状态机及键盘输入 | `exp7_keyboard` | 待开始 | PS/2 键盘接收、通码/断码状态机、按键计数与 ASCII 显示 |
| 实验八：VGA 接口控制器实现 | `exp8_vga` | 待开始 | 640x480@60Hz 行场同步时序、显存读图输出 |

---

## 四、各数字电路实验归档

### 实验二：译码器和编码器（`exp2_encode83`）
- **实验目标**：实现带使能端和有效指示位的 8-3 高位优先编码器，并将编码结果同步输出到 LED 与七段数码管。
- **核心模块**（`npc/exps/exp2_encode83/vsrc/`）：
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
- **核心模块**（`npc/exps/exp3_alu/vsrc/`）：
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
