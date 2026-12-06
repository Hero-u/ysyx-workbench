# E6 简易运行时环境 — 实验与复习记录

[E6 讲义](https://ysyx.oscc.cc/docs/2607/e/6.html) · [E5 实验记录](../e5_minirv/experiments.md) · [E4 实验记录](../e4_exps/EXPERIMENTS.md)

---

## 一、黄框任务进度（共 22 项）

### 阶段 A：体验 AM 与跑通第一个编译程序
- [ ] **E6-01** [体验 AM：运行红白机游戏](#e6-01-运行红白机游戏native)（`fceux-am` + `ARCH=native`，已提取 `mario.nes` 并编译通过，待桌面实测画面/按键/声音）。
- [x] **E6-02** [在 `minirv NPC` 上运行 `dummy` 程序](#e6-02-在-minirv-npc-上运行-dummy-程序)（`PC` 复位 `0x80000000`、128MB 内存与偏移访存、从 `.bin` 文件装载，观察在 `halt()` 陷入死循环）。

### 阶段 B：搭建批量自动运行与验证流程
- [x] **E6-03** [编译出包含 `ebreak` 指令的程序](#e6-03--e6-04-ebreak-与程序结束状态输出)（`trm.c` 的 `halt()` 插入 `asm volatile("ebreak");`，验证 `dummy` 自动退出）。
- [x] **E6-04** [让仿真环境输出程序结束信息](#e6-03--e6-04-ebreak-与程序结束状态输出)（`asm volatile("mv a0, %0; ebreak" : : "r"(code));`，按 `a0` 输出 `HIT GOOD TRAP` / `HIT BAD TRAP`，测试 `dummy` 与 `wrong`）。
- [x] **E6-05** [让 `run` 规则自动进行仿真](#e6-05--e6-06-run-规则自动化与-makefile-状态回传)（仿真程序接收命令行 `.bin` 路径，在 `abstract-machine/scripts/platform/npc.mk` 实现 `run` 规则）。
- [x] **E6-06** [让 Makefile 得知仿真结果是否正确](#e6-05--e6-06-run-规则自动化与-makefile-状态回传)（仿真程序 `main()` 正常返 0、出错返非零，验证 `ALL=wrong` 显示 `***FAIL***`）。
- [ ] **E6-07** 运行 `riscv-tests`（`bash init.sh riscv-tests`，执行 `make ARCH=minirv-npc run TEST_ISA=i`）。
- [ ] **E6-08** 添加 DiffTest 机制（接入 `minirvEMU` 作为 REF 逐拍对比，不一致返回非零；注入错误验证 DiffTest 与 Makefile 报错）。
- [ ] **E6-09** 运行 `cpu-tests`（部署预编译 `klib-minirv-npc.a` 并 `touch`，运行 `make ARCH=minirv-npc run` 全量测试）。

### 阶段 C：MMIO 外设（UART 与时钟）与复杂程序测试
- [ ] **E6-10** 添加 UART 行为模型（`trm.c` 实现 `putch()` 写 `0x10000000`，仿真器 `pmem_write` 输出到 `stderr`，DiffTest 跳过串口写，运行 `hello`）。
- [ ] **E6-11** 运行 benchmark（`am-kernels/benchmarks/`：`dhrystone`/`coremark` 改 2 轮、`microbench` 用 `mainargs=test`，先 `native` 对照再跑 `minirv-npc`）。
- [ ] **E6-12** 运行 LLaMa 大模型（`bash init.sh archbench`，运行 `202.llama2`，`test` 规模输出 `Once`，可选跑 `train`）。
- [ ] **E6-13** 运行 benchmark(2)（安装 `time parallel python3-numpy`，在 `archbench/scripts` 跑 `bash run.sh ARCH=minirv-npc mainargs=test`）。
- [ ] **E6-14** 为 UART 添加状态寄存器（`pmem_read(0x10000004)` 12.5% 概率返 1，`putch()` 轮询就绪后再写，DiffTest 同步读出的状态值）。
- [ ] **E6-15** 添加时钟（`pmem_read` 在 `0x20000000`/`0x20000004` 返回微秒数低/高 32 位，实现 `timer.c` 的 `__am_timer_uptime()`，DiffTest 同步时钟读，跑 `am-tests mainargs=t` 每秒输出）。
- [ ] **E6-16** 运行 benchmark(3)（接入时钟后重跑之前的 benchmark，确认输出有意义的时间/分数）。
- [ ] **E6-17** 在 NPC 上运行红白机游戏（注释 `fceux-am/src/config.h` 的 `#define HAS_GUI`，字符模式运行验证）。

### 阶段 D：性能评测入门与 EDA 综合频率评估
- [ ] **E6-18** 评估 NPC 的性能（用 `archbench` 跑 `train` 规模，记录各项分数、算术平均与几何平均）。
- [ ] **E6-19** 评估 NPC 的性能(2)（`get_time()` 改为按仿真周期数换算，假设工作频率 `100 MHz`，重跑 `archbench`）。
- [ ] **E6-20** 评估 NPC 的性能(3)（假设工作频率 `1000 MHz`，先预测分数再重跑 `archbench` 对比验证）。
- [ ] **E6-21** 评估 NPC 的综合频率（准备 ECC + ICsprout55 PDK + oss-cad-suite；先试跑 `light`，再将 NPC 与 Mem 解耦并用 `` `ifndef SYNTHESIS `` 隔离不可综合代码，综合 NPC 查 `qor_summary.rpt` 频率与面积）。
- [ ] **E6-22** 评估 NPC 的性能(4)（将综合报告最高频率代回 `get_time()`，重跑 `archbench` 记录电路级性能分数）。

---

## 二、环境与依赖前置清单

按阶段逐步安装即可，不必一次性装完：

1. **阶段 A/B（基础工具链与 AM 仓库）**：
   ```bash
   sudo apt update
   sudo apt install -y python-is-python3 g++-riscv64-linux-gnu libsdl2-dev
   cd /home/liu/ysyx-workbench
   bash init.sh abstract-machine
   bash init.sh am-kernels
   source ~/.bashrc
   ```
   > `init.sh` 默认通过 `git@github.com:` 克隆；若本地 SSH 22 端口受代理限制，可先在 `~/.ssh/config` 为 `github.com` 配 `ssh.github.com:443` 或临时检查网络连通性。

2. **阶段 B/C（测试集与预编译 klib）**：
   ```bash
   cd /home/liu/ysyx-workbench
   bash init.sh riscv-tests
   bash init.sh archbench
   sudo apt install -y time parallel python3-numpy
   ```
   - `klib-minirv-npc.a`：从 [官网归档](https://ysyx.oscc.cc/slides/resources/archive/klib-minirv-npc.tar.bz2) 下载解压至 `abstract-machine/klib/build/` 并执行 `touch klib-minirv-npc.a`。

3. **阶段 D（EDA 综合工具链）**：
   - [ECC v0.1.0-alpha.10](https://github.com/openecos-projects/ecc/releases/tag/v0.1.0-alpha.10)（`ecc-cli-linux-x86_64.tar.gz`）
   - [ICsprout55 PDK](https://github.com/openecos-projects/icsprout55-pdk/)（`unconfirmed` 分支，`make unzip` + `bash patch/patch.sh`）
   - [oss-cad-suite](https://github.com/YosysHQ/oss-cad-suite-build/releases)（将 `bin` 加入 `PATH`，提供 `yosys`）

---

## 三、关键架构演进备忘

### 1. 地址空间规划（E6）
| 地址范围 | 归属 | 访问说明 |
| :--- | :--- | :--- |
| `0x80000000 ~ 0x87ffffff` | 主存（128 MB） | `PC` 复位值改为 `0x80000000`；`pmem_read`/`pmem_write` 按 `addr - 0x80000000` 寻址 |
| `0x10000000` | UART 数据寄存器（写） | `sb` 写入低 8 位字符，`fputc(wdata & 0xff, stderr)` |
| `0x10000004` | UART 状态寄存器（读） | 12.5% 概率返 1 表示就绪，供 `putch()` 轮询（E6-14） |
| `0x20000000` | 时钟低 32 位（读） | 返回 `get_time() & 0xffffffff`（微秒，E6-15） |
| `0x20000004` | 时钟高 32 位（读） | 返回 `get_time() >> 32`（微秒，E6-15） |

### 2. 性能评测对照表（E6-18 ~ E6-22 汇总占位）
| 实验编号 | 计时方式 / 假设频率 | 综合面积 (`CELLA`) | 算术平均 | 几何平均 | 备注 |
| :--- | :--- | :---: | :---: | :---: | :--- |
| E6-18 | 主机 `gettimeofday()` | — | 待测 | 待测 | 仅验证脚本流程，受宿主机仿真速度影响 |
| E6-19 | 仿真周期 ÷ `100 MHz` | — | 待测 | 待测 | 固定 100 MHz 基准 |
| E6-20 | 仿真周期 ÷ `1000 MHz` | — | 待测 | 待测 | 验证分数与主频的线性关系（预期约 10×） |
| E6-21 / 22 | 仿真周期 ÷ 综合最高频率 | 待测 | 待测 | 待测 | ICsprout55 PDK `syn_sta` 实测频率 |

---

## 四、实测与过程记录

> 每完成一项，按编号记录改动文件、核心设计、复现命令与实测输出。命令以仓库根目录 `/home/liu/ysyx-workbench` 为起点。

### E6-01 运行红白机游戏（native）
- **ROM 获取**：`am-kernels/kernels/litenes/src/mario-rom.c` 内置了标准超级马里奥 iNES 字节数组（`rom_mario_nes[]`，40976 字节，文件头 `NES\x1a`），已提取至 `fceux-am/nes/rom/mario.nes`。
- **编译结果**：`make -C fceux-am ARCH=native -j4` 已成功生成 `fceux-am/build/fceux-native.elf`。
- **桌面检查命令**（WASD 移动，J/K 对应 A/B，U=SELECT，I=START，Q 退出）：
  ```bash
  cd /home/liu/ysyx-workbench/fceux-am
  make ARCH=native run mainargs=mario
  ```

### E6-02 在 minirv NPC 上运行 dummy 程序
- **交叉编译修复**：Ubuntu 22.04 的 `g++-riscv64-linux-gnu` 编译 32 位目标时报错 `fatal error: gnu/stubs-ilp32.h: No such file or directory`，按 PA2 讲义注释 `/usr/riscv64-linux-gnu/include/gnu/stubs.h` 第 8 行后，`make ARCH=riscv32-nemu ALL=dummy` 与 `make ARCH=minirv-npc ALL=dummy` 均成功生成 `.bin`/`.elf`/`.txt`。
- **NPC 升级（[npc/e6_rt/npc/](npc/)）**：
  - [ifu.v](npc/vsrc/ifu.v)：`Reg #(32, 32'h80000000)`，PC 复位值改为 `0x80000000`。
  - [main.cpp](npc/csrc/main.cpp)：使用 `calloc` 分配 128MB 主存（`0x80000000 ~ 0x87ffffff`），`pmem_read`/`pmem_write` 按 `addr - 0x80000000` 寻址，支持从命令行参数装载 `.bin` 镜像。
- **实测（修改 `trm.c` 前）**：装载 136 字节 `dummy-minirv-npc.bin` 运行 30 拍，依次经 `_start (0x80000000)` → `_trm_init (0x80000020)` → `main (0x80000018)` 返回后，在 `0x8000003c ~ 0x80000044` 处进入内联 `halt()` 死循环：
  ```text
  cyc=14 PC=0x80000018 inst=0x00000513 -> PC=0x8000001c | sp=0x80008ff4 ra=0x8000003c a0=0x00000000
  cyc=15 PC=0x8000001c inst=0x00008067 -> PC=0x8000003c | sp=0x80008ff4 ra=0x8000003c a0=0x00000000
  cyc=16 PC=0x8000003c inst=0x80000237 -> PC=0x80000040 | sp=0x80008ff4 ra=0x8000003c a0=0x00000000
  cyc=17 PC=0x80000040 inst=0x03c20213 -> PC=0x80000044 | sp=0x80008ff4 ra=0x8000003c a0=0x00000000
  cyc=18 PC=0x80000044 inst=0x00020067 -> PC=0x8000003c | sp=0x80008ff4 ra=0x8000003c a0=0x00000000
  ```

### E6-03 & E6-04 ebreak 与程序结束状态输出
- **改动**：
  - [abstract-machine/am/src/riscv/npc/trm.c](../../../abstract-machine/am/src/riscv/npc/trm.c)：在 `halt(int code)` 中加入 `asm volatile("mv a0, %0; ebreak" : : "r"(code));`。
  - [main.cpp](npc/csrc/main.cpp)：命中 `ebreak` 停机后读取 `rf[10]`（`a0`），为 0 时打印绿色 `[NPC] HIT GOOD TRAP`，非 0 时打印红色 `[NPC] HIT BAD TRAP`。
- **实测**：`dummy` 在第 17 拍（`pc = 0x80000040`）自动停机并输出 `HIT GOOD TRAP`；`wrong` 在第 17 拍（`pc = 0x80000040, a0 = 1`）自动停机并输出 `HIT BAD TRAP`。

### E6-05 & E6-06 run 规则自动化与 Makefile 状态回传
- **改动**：
  - [abstract-machine/scripts/platform/npc.mk](../../../abstract-machine/scripts/platform/npc.mk)：在 `run: insert-arg` 中添加 `$(MAKE) -C $(NPC_HOME)/e6_rt/npc run IMG=$(IMAGE).bin`。
  - [main.cpp](npc/csrc/main.cpp)：`HIT GOOD TRAP` 时 `main()` 返回 `0`，`HIT BAD TRAP` 时返回 `1`。
- **复现命令与实测输出**：
  ```bash
  make -C am-kernels/tests/cpu-tests ARCH=minirv-npc ALL=dummy run
  make -C am-kernels/tests/cpu-tests ARCH=minirv-npc ALL=wrong run
  ```
  ```text
  [NPC] Loaded .../dummy-minirv-npc.bin (144 bytes) at 0x80000000
  [NPC] HIT GOOD TRAP at pc = 0x80000040 (cycles = 17)
  [         dummy] PASS

  [NPC] Loaded .../wrong-minirv-npc.bin (144 bytes) at 0x80000000
  [NPC] HIT BAD TRAP at pc = 0x80000040 (a0 = 1, cycles = 17)
  [         wrong] ***FAIL***
  ```
