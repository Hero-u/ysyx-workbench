# E6 简易运行时环境 — 实验与复习记录

[E6 讲义](https://ysyx.oscc.cc/docs/2607/e/6.html) · [E5 实验记录](../e5_minirv/experiments.md)

## 一、黄框任务进度

本轮从空的 `npc/csrc/` 和 `npc/vsrc/` 重新开始。每项先写下预期和观察点，再记录实际结果。复验通过后勾选。

### 阶段 A · 体验 AM 与运行第一个程序

- [x] **E6-01** [在 `native` 上体验红白机游戏](#e6-01-在-native-上体验红白机游戏)，检查画面、按键和声音。
- [x] **E6-02** [在 minirv NPC 上运行 `dummy`](#e6-02-在-minirv-npc-上运行-dummy)，核对镜像装载、第一条指令和运行轨迹。

### 阶段 B · 自动运行与验证

- [x] **E6-03** 让编译后的程序执行 `ebreak`，观察 `dummy` 自动结束。
- [x] **E6-04** 输出停机结果，用 `dummy` 和 `wrong` 分别验证成功和失败。
- [x] **E6-05** 通过 Makefile 的 `run` 规则自动构建并启动仿真。
- [x] **E6-06** 让 Makefile 收到仿真退出状态，核对失败能否传回。
- [x] **E6-07** 运行 `riscv-tests`，记录单测和整组测试结果。
- [x] **E6-08** 接入 DiffTest，验证首次不一致能否定位，以及错误能否传回 Makefile。
- [x] **E6-09** 使用预编译 `klib` 运行 `cpu-tests`，记录通过和失败项。

### 阶段 C · 串口、时钟与应用程序

- [x] **E6-10** 添加 UART 输出行为模型，运行 `hello` 核对输出。
- [x] **E6-11** 运行 `am-kernels` 中的 benchmark，记录 `native` 对照和 NPC 实测。
- [x] **E6-12** 运行 `archbench` 的 LLaMa，检查 `test` 规模的输出。
- [x] **E6-13** 批量运行 `archbench` 的其他 `test` 程序，检查退出状态和输出。
- [x] **E6-14** 加入 UART 就绪状态，检查轮询行为和 DiffTest 读值的一致性。
- [x] **E6-15** 添加时钟，在 `am-tests` 中检查定时输出和 DiffTest 读值的一致性。
- [x] **E6-16** 用接入的时钟重跑 benchmark，记录耗时和分数。
- [x] **E6-17** 在 NPC 上运行字符模式的红白机模拟器，观察画面变化。

### 阶段 D · 性能评测与综合

- [x] **E6-18** 跑 `archbench` 的 `train` 规模，记录单项分数、算术平均和几何平均。
- [x] **E6-19** 按 `100 MHz` 假定频率从周期数换算时间，再跑 `train` 并记录分数。
- [x] **E6-20** 按 `1000 MHz` 重跑，核对实测分数和运行前的预测。
- [x] **E6-21** 用 ECC 综合 NPC，记录报告路径、频率和面积。
- [x] **E6-22** 使用综合报告给出的频率重跑 benchmark，记录分数。

## 二、实测与过程记录

后续每项按 E6 编号追加小节。记录命令时注明工作目录，初次失败时保留第一处异常和对应输入。

### E6-01 在 `native` 上体验红白机游戏

- **预期与观察点** — 画面持续更新，按键产生可见反应，能听到声音。
- **环境** — 使用 `fceux-am` 的 `ics2021` 分支和 PA1 讲义中的 Thwaite ROM。ROM 已放在 `fceux-am/nes/rom/thwaite.nes`。
- **可执行文件检查** — `file fceux-am/build/fceux-native.elf` 实测为 `ELF 64-bit LSB pie executable, x86-64`，由 Linux 动态链接器装载。
- **实测结果** — 按下按键时，画面上的光标移动。能听到声音。
- **复盘** — 宿主机执行 x86-64 的 FCEUX。FCEUX 的 `X6502_Run()` 按模拟的 PC 取操作码、执行相应的指令并更新 6502 状态。 [取指与译码](../../fceux-am/src/x6502.cpp#L479)

从工作区根目录运行。

```bash
make -C fceux-am AM_HOME="$PWD/abstract-machine" ARCH=native run mainargs=thwaite
```

按 `I` 开始游戏，进入关卡后再检查声音，按 `Q` 退出。 [PA1 画面、按键和声音检查](https://ysyx.oscc.cc/docs/ics-pa/1.1.html#检查画面-按键和声音) · [FCEUX 使用说明](https://github.com/NJU-ProjectN/fceux-am/blob/ics2021/README.md)

### E6-02 在 minirv NPC 上运行 `dummy`

- **输入与初始状态** — `am-kernels/tests/cpu-tests/build/dummy-minirv-npc.bin`，144 字节。反汇编显示 `_start` 位于 `0x80000000`，第一条机器码是 `0x00000413`。
- **预期与观察点** — 对照反汇编与第一拍取指，记录从 `_start` 到 `main` 再到 `halt` 的轨迹。
- **编译** — 从工作区根目录先编译 `riscv32-nemu` 验证工具链，再编译 `minirv-npc` 生成目标镜像。
- **编译实测** — 两个目标都生成了 `.elf`、`.bin` 和 `.txt`。
- **镜像格式检查** — 仿真器装载 `.bin` 的原始字节。`.txt` 供人工对照指令地址和机器码。用 `od` 读到镜像开头的字节为 `13 04 00 00`。
- **装载与取指小实验** — [仿真入口](npc/csrc/main.cpp) 把镜像装入模拟内存。传入 PC 时，用 `PC - 0x80000000` 求缓冲区下标，再按小端序拼出指令。用 `dummy` 实测，前 3 条指令在下标 `0`、`4`、`8` 处，机器码依次为 `0x00000413`、`0x80009137`、`0x00010113`，与反汇编一致。非法 PC 和无法读到完整指令的情况均返回非零。
- **复位时序小实验** — 用 Verilator 单独验证[共用的 `Reg` 模板](../vsrc/Reg.v)，配置为 32 位，复位值为 `0x80000000`。在时钟低电平拉高 `rst` 后仍读到 `0x80000008`，到上升沿才读到 `0x80000000`。
- **IFU 首次取指** — `TOPNAME=ifu lint` 已通过。第一次仿真在复位上升沿仍得到 E5 的 `0x00000000`。修改[复位值](npc/vsrc/ifu.v)后重新仿真，复位上升沿得到 `0x80000000`，解除复位后取到 `dummy` 首字 `0x00000413`。
- **整核实测** — 复用 E5 的 RTL，通过 DPI-C 从 128 MiB 模拟内存取指和访存。实测 `_start`（`0x80000000`）→ `_trm_init`（`0x80000020`）→ `main`（`0x80000018`）→ `halt` 中的 `ebreak`（`0x80000040`），共 17 拍，`a0 = 0`，输出 `HIT GOOD TRAP`。顶层 RTL 静态检查通过。
- **运行时现状** — 继续使用工作区已有的 `abstract-machine`。当前镜像已包含 `ebreak`，E6-03 再记录编译和自动结束的验证。
- **复盘** — 链接入口、镜像装载位置和 PC 复位值如何对上？

```bash
make -C am-kernels/tests/cpu-tests AM_HOME="$PWD/abstract-machine" ARCH=riscv32-nemu ALL=dummy
make -C am-kernels/tests/cpu-tests AM_HOME="$PWD/abstract-machine" ARCH=minirv-npc ALL=dummy
grep -n -A 6 ' <_start>:' am-kernels/tests/cpu-tests/build/dummy-minirv-npc.txt
od -An -tx1 -N4 am-kernels/tests/cpu-tests/build/dummy-minirv-npc.bin
```

单独复现装载与取指小实验。

```bash
g++ -Wall -Wextra npc/e6_rt/npc/csrc/main.cpp -o /tmp/e6-read-bin
/tmp/e6-read-bin am-kernels/tests/cpu-tests/build/dummy-minirv-npc.bin
/tmp/e6-read-bin am-kernels/tests/cpu-tests/build/dummy-minirv-npc.bin 0x80000008
```

复现 Verilator 的 IFU 首次取指检查。

```bash
CCACHE_DISABLE=1 make -C npc/e6_rt/npc TOPNAME=ifu BUILD_DIR="$PWD/npc/build/e6_ifu" all
./npc/build/e6_ifu/ifu am-kernels/tests/cpu-tests/build/dummy-minirv-npc.bin
```

复现完整 NPC 的 `dummy` 运行轨迹。

```bash
CCACHE_DISABLE=1 make -C npc/e6_rt/npc all
./npc/build/e6_rt_npc/top --trace-inst am-kernels/tests/cpu-tests/build/dummy-minirv-npc.bin
```

### E6-03 至 E6-06 自动停机、运行和结果回传

- **编译检查** — 两个镜像的反汇编都在 `0x80000040` 出现 `00100073 ebreak`。工作区已有的 AM `halt()` 先把返回值送入 `a0`，再执行 `ebreak`。 [AM 运行时](../../abstract-machine/am/src/riscv/npc/trm.c)
- **实测** — 两个测试都在第 17 拍自动停机。`dummy` 的 `a0` 为 `0`，仿真器输出 `HIT GOOD TRAP`，进程退出码为 `0`，测试显示 `PASS`。`wrong` 的 `a0` 为 `1`，仿真器输出 `HIT BAD TRAP`，进程退出码为 `1`，内层 Makefile 收到 `Error 1`，测试显示 `FAIL`。
- **复现** — 从仓库根目录调用 AM 的 `run`，由它生成镜像并启动 NPC。此次用 `git_commit=` 跳过自动提交。

```bash
CCACHE_DISABLE=1 make -C am-kernels/tests/cpu-tests AM_HOME="$PWD/abstract-machine" NPC_HOME="$PWD/npc" ARCH=minirv-npc 'ALL=dummy wrong' git_commit= run
```

### E6-07 运行 `riscv-tests`

- **输入** — 使用本地缓存的课程版 `riscv-tests-am`，提交 `676cbc7`。
- **实测** — `addi` 单测通过，在第 2283 拍停机。`TEST_ISA=i` 按默认排除项筛选后运行 38 个用例，全部通过，整组退出码为 `0`。 [单测日志](../build/e6_rt_npc/riscv-tests-addi.log) · [整组日志](../build/e6_rt_npc/riscv-tests-rv32i.log)
- **复盘** — `ARCH=minirv-npc` 按 minirv 目标生成指令。测试名 `and` 对应测试的运算语义，反汇编可以用来核对编译器实际采用的指令。

```bash
CCACHE_DISABLE=1 make -C npc/build/e6-deps/riscv-tests AM_HOME="$PWD/abstract-machine" NPC_HOME="$PWD/npc" ARCH=minirv-npc TEST_ISA=i ALL=addi git_commit= run
CCACHE_DISABLE=1 make -C npc/build/e6-deps/riscv-tests AM_HOME="$PWD/abstract-machine" NPC_HOME="$PWD/npc" ARCH=minirv-npc TEST_ISA=i git_commit= run
```

### E6-08 接入 DiffTest

- **参考模型** — E6 自带 [minirv_ref.cpp](npc/csrc/minirv_ref.cpp)，沿用 E5 的指令语义。NPC 和参考模型分别加载同一镜像到各自的内存。E6 构建使用本目录的实现和 `npc/vsrc` 的公共 RTL 模块。
- **观察点** — `dummy` 第 2 拍在 `0x80000004` 执行 `lui sp,0x80009`。写回后，预期 PC 为 `0x80000008`，`sp` 为 `0x80009000`。用 `--difftest` 逐拍比较取指、写回后的 PC 和寄存器、存储操作及停机状态。
- **正常实测** — `dummy` 的 17 条指令、`fib` 的 5921 条指令均与参考模型一致。开启 DiffTest 后，`riscv-tests` 的 38 个用例全部通过。 [执行日志](../build/e6_rt_npc/difftest-riscv-tests.log)
- **故障实测** — 在临时构建中让 EXU 的加法结果多加 `1`，DiffTest 在第 1 拍的 `0x80000000` 报告 `x8` 的 NPC 值为 `1`，REF 值为 `0`。仿真进程退出码为 `1`，Makefile 报 `FAIL`。 [故障日志](../build/e6_rt_npc/difftest-fault.log)

```bash
CCACHE_DISABLE=1 make -C npc/e6_rt/npc all
./npc/build/e6_rt_npc/top --difftest --trace-inst am-kernels/tests/cpu-tests/build/dummy-minirv-npc.bin
```

### E6-09 运行 `cpu-tests`

- **环境** — 从本地课程归档 `npc/build/e6-deps/klib.tar.bz2` 安装预编译的 `klib-minirv-npc.a` 到 `abstract-machine/klib/build/`，更新文件时间，避免构建时覆盖。
- **实测** — 开启 DiffTest 运行了 36 个用例，35 项 `PASS`。`wrong` 按预期返回 `1`，测试显示 `FAIL`，且它的 17 条指令也全部与参考模型一致。整组无 DiffTest 差异。 [执行日志](../build/e6_rt_npc/difftest-cpu-tests.log)

```bash
tar -xjf npc/build/e6-deps/klib.tar.bz2 -C abstract-machine/klib/build klib-minirv-npc.a
touch abstract-machine/klib/build/klib-minirv-npc.a
CCACHE_DISABLE=1 make -C am-kernels/tests/cpu-tests AM_HOME="$PWD/abstract-machine" NPC_HOME="$PWD/npc" ARCH=minirv-npc ARGS=--difftest git_commit= run
```

### E6-10 添加 UART 字符输出

- **数据路径** — AM 的 `putch()` 用 `sb` 向地址 `0x10000000` 写一个字节。NPC 的 `pmem_write()` 识别该地址并输出字符。DiffTest 核对写地址、掩码和字符，REF 记录写入值。 [AM 接口](../../abstract-machine/am/src/riscv/npc/trm.c) · [NPC 实现](npc/csrc/main.cpp)
- **实测** — `native` 和 NPC 各输出一次 `Hello, AbstractMachine!` 以及 `mainargs = 'uart-e6'.`。NPC 以 `a0 = 0` 停机，4443 条指令通过 DiffTest。 [native 日志](../build/e6_rt_npc/hello-native.log) · [NPC 日志](../build/e6_rt_npc/hello-minirv-npc.log)

```bash
export AM_HOME="$PWD/abstract-machine" NPC_HOME="$PWD/npc" CCACHE_DISABLE=1
make -C am-kernels/kernels/hello ARCH=native mainargs=uart-e6 run
make -C am-kernels/kernels/hello ARCH=minirv-npc mainargs=uart-e6 ARGS=--difftest git_commit= run
```
```text
hello.c 调用 putch('H')
          ↓
NPC 版 AM 让 CPU 执行 sb，把 0x48 写到 0x10000000
          ↓
RTL 的 LSU 在上升沿调用 C++ 的 pmem_write()
          ↓
C++ 认出 0x10000000 是串口地址，打印 H
```

### E6-11 运行 `am-kernels` benchmark

- **测试配置** — 用原始源码跑 `native` 对照。NPC 用临时源码副本将 Dhrystone 的 `NUMBER_OF_RUNS` 和 CoreMark 的 `ITERATIONS` 各设为 2。两边的 MicroBench 都用 `mainargs=test`。
- **实测** — 三个程序在两种目标上均报告 `PASS`。NPC 三项分别匹配 79531、35439969 和 8040508 条指令。此时 NPC 的计时仍为占位值，本轮用程序自检结果验收。 [Dhrystone](../build/e6_rt_npc/c-bench-dhrystone-minirv-npc.log) · [CoreMark](../build/e6_rt_npc/c-bench-coremark-minirv-npc.log) · [MicroBench](../build/e6_rt_npc/c-bench-microbench-minirv-npc.log)

### E6-12 运行 LLaMa

- **测试配置** — 用本地 `archbench/bench/202.llama2` 的 `test` 规模分别跑 `native` 和 NPC。
- **实测** — 两边都输出 `Once` 并报告 `PASS`。NPC 以 `a0 = 0` 停机，53283499 条指令通过 DiffTest。 [native 日志](../build/e6_rt_npc/c-bench-llama2-native.log) · [NPC 日志](../build/e6_rt_npc/c-bench-llama2-minirv-npc.log)
- **终端复跑** — `native` 的推理计时为 105 μs。NPC 装载了 559716 字节，仍输出 `Once`，逐条匹配 53283499 条指令并正常停机。NPC 的 `Total time = 0 us` 来自当前 AM 的计时占位实现。`min time` 的 1 μs 是测试框架给零耗时设的下限。

```bash
export AM_HOME="$PWD/abstract-machine" NPC_HOME="$PWD/npc" CCACHE_DISABLE=1
export BENCH_HOME="$PWD/npc/build/e6-deps/archbench"
make -C "$BENCH_HOME/bench/202.llama2" ARCH=native mainargs=test run
make -C "$BENCH_HOME/bench/202.llama2" ARCH=minirv-npc mainargs=test ARGS=--difftest git_commit= run
```

### E6-13 批量运行 `archbench`

- **测试配置** — 使用课程脚本 `scripts/run.sh`，输入规模为 `test`，并行度为 2，开启 DiffTest。GNU Parallel、NumPy 和依赖库解压在 `npc/build/e6-deps/archbench-tools/`。
- **实测** — 脚本退出码为 `0`，20 个 benchmark 逐项报告 `PASS`，每项都有 DiffTest 匹配和 `HIT GOOD TRAP`。本轮计时仍为占位值，分数留待 E6-16 实测。 [汇总日志](../build/e6_rt_npc/c-archbench-test.log) · [各用例日志目录](../build/e6-deps/archbench/result/)
- **回归** — 接入 UART 后，`dummy` 和 `load-store` 仍通过，`wrong` 仍按预期失败，三个用例的 DiffTest 均匹配。 [回归日志](../build/e6_rt_npc/c-uart-regression.log)

```bash
export AM_HOME="$PWD/abstract-machine" NPC_HOME="$PWD/npc" CCACHE_DISABLE=1
export BENCH_HOME="$PWD/npc/build/e6-deps/archbench"
tools="$PWD/npc/build/e6-deps/archbench-tools/usr"
export PATH="$tools/bin:$PATH"
export PYTHONPATH="$tools/lib/python3/dist-packages${PYTHONPATH:+:$PYTHONPATH}"
lib="$tools/lib/x86_64-linux-gnu"
export LD_LIBRARY_PATH="$lib:$lib/blas:$lib/lapack${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
(cd "$BENCH_HOME/scripts" && PARALLEL=--will-cite nproc=2 bash run.sh ARCH=minirv-npc mainargs=test ARGS=--difftest git_commit=)
```

### E6-14 轮询 UART 就绪状态

- **AM 驱动** — `putch()` 每次发送前反复读取 `0x10000004`。状态为 `0` 时继续等待，状态为 `1` 时将字符写到 `0x10000000`。状态指针带 `volatile`，所以每次轮询都会执行一次读操作。
- **仿真与 DiffTest** — C++ 设备模型在每条状态读取指令的低电平阶段采样一次。`(rand() & 7) == 0` 时返回 `1`，模拟约 12.5% 的就绪概率。参考模型独立计算访存地址，确认读的是状态寄存器后使用同一次采样。连续两条读取相同地址的指令各自采样。
- **实测** — `hello` 两行输出保持一致。指令轨迹中有 401 次状态读取、46 次字符写入，18,879 条指令通过 DiffTest，最后 `HIT GOOD TRAP`。用 32 对相邻的 `lw` 读取同一地址，64 次读取合计得到预期的 4 次就绪，开启和关闭 DiffTest 均正常结束。 [运行日志](../build/e6_rt_npc/c-uart-status-hello.log) · [轮询日志](../build/e6_rt_npc/c-uart-status-poll.log)
- **终端复跑** — NPC 将 297216 字节装载到 `0x80000000`，输出 `Hello, AbstractMachine!` 和 `mainargs = 'uart-e6'.`。18,879 条指令通过 DiffTest，在 `PC = 0x80000468` 以 `a0 = 0` 正常停机。
- **回归** — Verilator lint 通过。`dummy` 和 `load-store` 通过，`wrong` 按预期以 `a0 = 1` 结束，三项均通过逐指令比对。 [回归日志](../build/e6_rt_npc/c-uart-status-regression.log)

```bash
export AM_HOME="$PWD/abstract-machine" NPC_HOME="$PWD/npc" CCACHE_DISABLE=1
make -C am-kernels/kernels/hello ARCH=minirv-npc mainargs=uart-e6 ARGS=--difftest git_commit= run
```

### E6-15 添加计时器

- **仿真器** — 用 C++ `steady_clock` 计算从仿真启动起经过的微秒数。`0x20000000` 返回低 32 位，`0x20000004` 返回高 32 位。计时器和 UART 状态寄存器共用设备读值记录。仿真器给 NPC 和参考模型提供同一条 `lw` 的采样值。
- **AM 驱动** — `__am_timer_uptime()` 按高、低、高的顺序读三个字。两次高位读值一致时拼成 64 位结果。高位发生进位时重读，防止把跨进位的高低位拼在一起。
- **课程测试** — `am-tests mainargs=t` 连续打印 `1 second`、`2 seconds`、`3 seconds`，相邻输出约间隔 1 秒，开启 DiffTest 未报差异。第三行后手动结束常驻测试。开头的 `1900-0-0` 仍来自日历接口 `AM_TIMER_RTC` 的占位值。 [课程测试日志](../build/e6_rt_npc/c-timer-am-tests.log)
- **补充验证** — 临时用例等待 25 ms，检查 `uptime` 单调递增后自动停机，152,556 条指令通过 DiffTest。模拟低 32 位在读取期间进位，确认 AM 重读并得到 `4294967300 μs`，12,783 条指令通过 DiffTest。两项均报告 `HIT GOOD TRAP`。UART `hello` 回归匹配 18,879 条指令。 [补充测试日志](../build/e6_rt_npc/c-timer-finite.log) · [UART 回归日志](../build/e6_rt_npc/c-timer-uart-regression.log)

```bash
export AM_HOME="$PWD/abstract-machine" NPC_HOME="$PWD/npc" CCACHE_DISABLE=1
make -C am-kernels/tests/am-tests ARCH=minirv-npc mainargs=t ARGS=--difftest git_commit= run
```

看到连续几行定时输出后，按 `Ctrl+C` 结束测试。

### E6-16 接入计时器后复跑 benchmark

沿用 E6-11 的输入配置。Dhrystone 和 CoreMark 各自在临时源码副本里设为 2 轮，MicroBench 用 `mainargs=test`。在 `ARCH=minirv-npc` 下开启 `ARGS=--difftest`，三项均自检通过并报告 `HIT GOOD TRAP`。

| 程序 | 程序报告的时间 | 程序报告的分数 | DiffTest 匹配指令数 |
| --- | ---: | ---: | ---: |
| [Dhrystone](../build/e6_rt_npc/c-timed-dhrystone-minirv-npc.log) | 3 ms | 1 Marks | 172,516 |
| [CoreMark](../build/e6_rt_npc/c-timed-coremark-minirv-npc.log) | 5,156 ms | 1 Marks | 35,573,078 |
| [MicroBench](../build/e6_rt_npc/c-timed-microbench-minirv-npc.log) | 1,000.760 ms（计分段合计），1,402.634 ms（总计） | `test` 规模不输出分数 | 8,370,854 |

`archbench` 沿用 E6-13 的命令参数和两个并行任务，20 项 `test` 用例均自检通过、通过 DiffTest 并正常停机。各项报告的最短耗时介于 `101.igemm` 的 6,733 μs 与 `200.genann` 的 11,132,002 μs 之间。LLaMa 仍输出 `Once`，报告 9,069,370 μs，匹配 53,903,953 条指令。`test` 模式只输出耗时与自检结果，汇总脚本显示的 `0 Marks` 是没有单项分数时的占位值。 [汇总日志](../build/e6_rt_npc/c-timed-archbench-test.log) · [各用例日志](../build/e6_rt_npc/c-timed-archbench-results/) · [LLaMa 日志](../build/e6_rt_npc/c-timed-archbench-results/202.llama2.log)

这里测的是主机执行仿真的经过时间，会受 DiffTest 和同时运行的任务影响。后续 E6-19 再按 NPC 的周期数与假定频率换算时间。

### E6-17 在 NPC 上运行字符模式的红白机

- **配置** — 沿用 E6-01 的 Thwaite ROM。`src/config.h` 根据 AM 提供的 `__ARCH_MINIRV_NPC` 宏选择显示方式。`minirv-npc` 构建启用字符输出，`native` 构建使用图形界面，两个目标均编译通过。 [FCEUX 配置](../../fceux-am/src/config.h) · [RISC-V 构建日志](../build/e6_rt_npc/c-nes-build.log) · [native 构建日志](../build/e6_rt_npc/c-nes-native-build.log)
- **执行路径** — NPC 执行编译成 minirv 指令的 FCEUX。FCEUX 在软件里模拟 ROM 的 6502 程序和红白机的视频电路。`BlitScreen()` 从 256 × 240 像素的画面中每隔 2 列、4 行取样，把颜色转成字符，再用 AM 的 `putch()` 通过 UART 输出。 [字符绘制代码](../../fceux-am/src/drivers/sdl/sdl-video.cpp#L141)
- **实测** — NPC 从 `0x80000000` 启动、识别 Thwaite ROM。开启 DiffTest，采集到 10 帧完整的 128 × 60 字符画，其中 3 帧内容不同。采集期间未报差异，在观察画面后主动终止仿真。当前 NPC 的键盘接口固定返回 `AM_KEY_NONE`，因此这项实验验收画面输出。 [帧校验](../build/e6_rt_npc/c-nes-verify.log) · [一帧字符画](../build/e6_rt_npc/c-nes-frame.txt)

在工作区根目录运行，看到画面后按 `Ctrl+C` 退出。终端至少需要 128 列、60 行才能完整显示一帧。

**字符画显示排查（2026-12-17）** — 按正常 `make run` 入口复跑，11.70 s 时收到第一帧，19.05 s 时第三帧出现文字内容，32.03 s 内共收到 6 帧完整的 128 × 60 字符画，其中 3 帧内容不同。当前可访问的 Bash 终端 `/dev/pts/4` 尺寸为 14 行、100 列。每行字符超出宽度后折行，60 行的画面又会滚屏，而采集到的画面最后 12 行全部是背景字符 `o`，因此小窗口可能只显示背景。把终端扩大到至少 128 列、60 行后再观察，启动期间需等待文字帧出现。若仍有问题，应继续记录该窗口的 `stty size` 与运行输出。 [本次日志](../build/e6_rt_npc/nes-debug-current.log) · [本次完整文字帧](../build/e6_rt_npc/nes-debug-frame.txt)

**截图复核与显示调整** — 用户截图已经包含多行字符画。原映射把黑色像素显示为 `o`，背景会铺满终端，FPS 文本又会插入刷新过程。现将字符灰度表改为 ` .:-=+*#`，字符模式关闭 FPS，每帧先回到左上角清除旧内容，最后一行末尾直接结束以避免触发滚屏。重新编译后开启 DiffTest，26.20 s 内收到 4 帧完整画面，第三帧于 21.03 s 出现文字；黑色背景为空格，输出中没有 FPS 文本、退格符或 DiffTest 差异。`native` 目标也编译通过。终端窗口的最终观感待用户复看。 [调整后的完整文字帧](../build/e6_rt_npc/nes-display-frame.txt) · [复验输出](../build/e6_rt_npc/nes-display-verify.log)

**刷新速度排查** — 原构建中的 Verilator `-O3` 对 RTL 转换做优化，生成的宿主 C++ 默认仍用 `-Os`。在 NPC Makefile 中用 `OPT_FAST`、`OPT_GLOBAL` 将宿主 C++ 改为 `-O3`，并把 Makefile 加入重编译依赖。默认 `HOST_OPT=-O3`。对同一个镜像顺序运行，每轮采集 4 帧，关闭 DiffTest 的帧间隔中位数从 4.187 s 降至 2.980 s，约提速 1.41 倍。优化后开启 DiffTest 的中位数为 5.105 s。三轮逐帧哈希一致，CPU 的 `dummy`、`load-store`、`wrong` 回归符合预期。测量统计的是传到主机的完整字符帧间隔，实测仍为每几秒一帧。当前键盘接口固定返回无按键，启动说明页本身会保持静止。 [测量记录](../build/e6_rt_npc/fps-comparison.log) · [测量数据](../build/e6_rt_npc/fps-comparison.json)

```bash
export AM_HOME="$PWD/abstract-machine" NPC_HOME="$PWD/npc" CCACHE_DISABLE=1
make -C fceux-am ARCH=minirv-npc mainargs=thwaite git_commit= run
```

### E6-18 `train` 主机计时基线

用 `archbench/scripts/run.sh` 运行 `ARCH=minirv-npc mainargs=train`，串行运行，关闭 DiffTest。20 个正式用例均自检通过并 `HIT GOOD TRAP`。算术平均为 **56 Marks**，几何平均为 **21 Marks**。LLaMa 的 `train` 模型生成完整的一句文本，计分时间为 282.950 s。主机耗时受仿真开销和系统负载影响。 [汇总输出](../build/e6_rt_npc/d-stage/host/run.log) · [成绩 CSV](../build/e6_rt_npc/d-stage/host/result/excel.txt) · [单项日志](../build/e6_rt_npc/d-stage/host/result/)

**`test` 能否作为性能评测结果** — `test` 的输入为快速自检设计，评分框架也跳过该规模的打分。例如 LLaMa 的 `test` 只生成一个词，`train` 的整次运行则执行约 40 亿个周期。D 阶段固定 `train` 输入，比较同一负载在各种计时模式下的结果。

### E6-19 与 E6-20 按 NPC 周期计时

`--freq-mhz=100` 和 `--freq-mhz=1000` 设置计时器的换算频率。每个上升沿计一个周期，计时值为 `已执行周期数 × 1,000,000 ÷ 频率（Hz）`，单位是微秒，保留整数。省略参数时继续用主机计时，便于运行阶段 C 的外设测试。周期计时复跑使用 E6-18 为每个用例编译出的同一个 `train` 镜像，关闭 DiffTest，检查程序输出和停机状态。小镜像在开启 DiffTest 时验证了 100、1000 和 312.5 MHz 下的计时换算。 [换算代码](npc/csrc/main.cpp#L52) · [计时回归](../build/e6_rt_npc/d-stage/timer-regression.log)

**运行前预测** — 对同一计算段，1000 MHz 的耗时约为 100 MHz 的十分之一，分数约为十倍。最低分限制和微秒、分数取整会影响实际比例。 [预测记录](../build/e6_rt_npc/d-stage/frequency-prediction.txt)

| 计时模式 | 自检通过 | 算术平均 | 几何平均 | LLaMa 计分时间 |
| --- | ---: | ---: | ---: | ---: |
| 主机计时 | 20/20 | 56 | 21 | 282.950440 s |
| 100 MHz | 20/20 | 415 | 150 | 39.965048 s |
| 1000 MHz | 20/20 | 4161 | 1526 | 3.996511 s |
| 378 MHz（综合估计） | 20/20 | 1572 | 574 | 10.572777 s |

20 个用例的耗时比例相对 `10:1` 的最大偏差为 0.01345%。算术平均约为 10.03 倍，几何平均约为 10.17 倍。例如 `108.ntt` 从 5 分变为 57 分，小分数的取整相对影响更明显。 [单项分数](../build/e6_rt_npc/d-stage/scores.md) · [耗时、分数与周期 CSV](../build/e6_rt_npc/d-stage/comparison.csv)

从工作区根目录复跑一个用例。`1000` 可换成任意待测频率，省略 `ARGS` 即回到主机计时。

```bash
export AM_HOME="$PWD/abstract-machine" NPC_HOME="$PWD/npc" CCACHE_DISABLE=1
export BENCH_HOME="$NPC_HOME/build/e6-deps/archbench"
make -C "$BENCH_HOME/bench/100.blockchain" ARCH=minirv-npc mainargs=train ARGS=--freq-mhz=1000 git_commit= run
```

### E6-21 用 ECC 综合 NPC

- **RTL 改动** — `npc.v` 是可综合核心，取指、数据读写和 `ebreak` 通过端口连接。仿真由 `top.v` 连接核心与 DPI-C 的内存、MMIO 和停机回调。ECC 的顶层是 `npc`。独立 IFU 取指、`dummy`、`wrong`、`load-store`、`hello` 和计时器均做了回归。 [核心](npc/vsrc/npc.v) · [仿真顶层](npc/vsrc/top.v) · [CPU 回归](../build/e6_rt_npc/d-stage/cpu-regression.log)
- **综合配置** — 使用 ECC `v0.1.0-alpha.10`、OSS CAD Suite `2026-12-07` 与 ICsprout55 `v1.10.103` 的 H7CR、H7CL 典型角时序库，按讲义应用 ICG 补丁。`syn_sta` 的时钟约束为 100 MHz。先用同一流程综合流水灯，再综合 NPC。 [NPC 配置](../build/e6_rt_npc/d-stage/ecc-projects/npc/ecc.toml) · [RTL 文件列表](../build/e6_rt_npc/d-stage/ecc-projects/npc/rtl/filelist.f)

| 综合对象 | 估计频率 `FREQ` | 标准单元面积 `CELLA` | 建立时序裕量 `WNS` |
| --- | ---: | ---: | ---: |
| [流水灯](../build/e6_rt_npc/d-stage/ecc-projects/light/runs/default/Synthesis_yosys/report/post_synthesis/qor_summary.rpt) | 1328 MHz | 428 µm² | +9.247 ns |
| [NPC 核心](../build/e6_rt_npc/d-stage/ecc-projects/npc/runs/default/Synthesis_yosys/report/post_synthesis/qor_summary.rpt) | 378 MHz | 6769 µm² | +7.354 ns |

在 100 MHz 约束下，NPC 的目标周期是 10 ns，综合时序报告的建立裕量为 7.354 ns。用 `10 − 7.354` 得到约 2.646 ns 的临界周期，约合 378 MHz。这里的时序和面积都来自综合阶段。 [NPC 综合日志](../build/e6_rt_npc/d-stage/ecc-projects/npc/runs/default/Synthesis_yosys/log/Synthesis.log)

从工作区根目录运行一轮新的综合，报告放进 `runs/e6-repeat/`。

```bash
d_dir="$PWD/npc/build/e6_rt_npc/d-stage"
export PATH="$d_dir/tools-oss/oss-cad-suite/bin:$PATH"
(cd "$d_dir/ecc-projects" && "$d_dir/tools-ecc/ecc" run --project npc --run-id e6-repeat)
```

### E6-22 按综合频率复跑 `train`

从 `qor_summary.rpt` 取 `clk` 行的 **378 MHz**，用 `ARGS=--freq-mhz=378` 跑完同一组 20 个 `train` 镜像。全部自检通过，并以 `a0=0` 正常停机。算术平均 **1572 Marks**，几何平均 **574 Marks**。LLaMa 的计分时间为 10.572777 s，主机跑完这一仿真实际用了 286.57 s。这个频率来自布局布线前的核心时序估计。 [378 MHz 汇总](../build/e6_rt_npc/d-stage/378mhz/summary.csv) · [LLaMa 日志](../build/e6_rt_npc/d-stage/378mhz/202.llama2.log) · [四轮原始数据](../build/e6_rt_npc/d-stage/comparison.csv)

| 用例 | 主机计时 | 100 MHz | 1000 MHz | 378 MHz |
| --- | ---: | ---: | ---: | ---: |
| 100.blockchain | 38 | 265 | 2650 | 1002 |
| 101.igemm | 1 | 7 | 71 | 27 |
| 102.queen | 88 | 622 | 6225 | 2353 |
| 103.dinic | 115 | 810 | 8108 | 3065 |
| 104.malloc | 109 | 771 | 7716 | 2916 |
| 105.bf | 75 | 521 | 5210 | 1969 |
| 106.qsort | 161 | 1143 | 11438 | 4323 |
| 107.stream | 49 | 348 | 3480 | 1315 |
| 108.ntt | 1 | 5 | 57 | 21 |
| 200.genann | 1 | 8 | 84 | 31 |
| 201.jpeg | 23 | 161 | 1616 | 611 |
| 202.llama2 | 1 | 5 | 51 | 19 |
| 203.rsa | 12 | 92 | 920 | 347 |
| 204.hypergraph | 129 | 998 | 9986 | 3774 |
| 300.bzip3 | 69 | 512 | 5122 | 1936 |
| 301.gsim | 35 | 284 | 2840 | 1073 |
| 302.lua | 79 | 573 | 5735 | 2167 |
| 303.cproc | 111 | 933 | 9332 | 3527 |
| 304.mp3 | 1 | 4 | 43 | 16 |
| 305.h264 | 34 | 254 | 2543 | 961 |

### 后续任务记录模板

- **输入与初始状态** —
- **预期与观察点** —
- **改动文件与复现命令** —
- **实测输出或第一处差异** —
- **结论与仍待验证的问题** —
