# E7 简易总线和 SoC — 实验与复习记录

[E7 中文讲义](https://ysyx.oscc.cc/docs/2607/e/7.html) · [E7 英文讲义](https://ysyx.oscc.cc/docs/en/2607/e/7.html) · [E6 实验记录](../e6_rt/experiments.md)

E7 从 E6 的单周期 NPC 副本起步。RTL 和仿真代码在 `npc/e7_soc/npc/`，构建产物和日志在 `npc/build/e7_soc_npc/`。先记录预期和观察点，再根据波形、程序输出或测试结果勾选。

## 一、黄框任务进度

### 阶段 A · 单周期基线与 SimpleBus

- [x] **E7-01** 跑 `hello`，用指令数和周期数计算单周期基线 IPC。
- [ ] **E7-02** 给 IFU 接入单周期延迟的取指总线，用波形核对请求、返回与 PC 的时序。
- [ ] **E7-03** 把 DiffTest 改为在指令完成时比对，验证等待周期不会推进参考模型。
- [ ] **E7-04** 复测 `hello` 的 IPC 和 `archbench` 性能，记录只改 IFU 的结果。
- [ ] **E7-05** 给 LSU 接入 SimpleBus，核对 load 的返回时序以及 store 的字节掩码。
- [ ] **E7-06** 接入 LSU 后复测 `hello` 的 IPC 和 `archbench` 性能。
- [ ] **E7-07** 在 IFU、LSU 加上 `reqValid` 和 `respValid`，检查等待和响应的边界。
- [ ] **E7-08** 接入有效信号后复测 `hello` 的 IPC 和 `archbench` 性能。
- [ ] **E7-09** 用 5、10、20 周期固定延迟和 LFSR 随机延迟检验 SimpleBus。

### 阶段 B · 接入 ysyxSoC 与 Flash 启动

- [ ] **E7-10** 获取 ysyxSoC，核对 `ready-to-run/minirv/cpu-interface.md` 和 `SimTop.cpuClock`。
- [ ] **E7-11** 按 SoC 端口接上 NPC，检查复位从 `0x30000000` 取指，并观察第一次 `flash_read()` 调用。
- [ ] **E7-12** 将课程提供的 `hello` 镜像装入 Flash，观察 loader 搬运程序到 PSRAM 和串口输出。
- [ ] **E7-13** 配置 `minirv-ysyxsoc` 和 `gen.sh`，自己编译 `dummy` 并看到 `HIT GOOD TRAP`。
- [ ] **E7-14** 在 SoC 上运行 `cpu-tests`、`riscv-tests` 并记录结果。

### 阶段 C · UART16550 与 NVBoard

- [ ] **E7-15** 计算 UART 两端的分频和采样间隔，核对舍入后两端的实际速率。
- [ ] **E7-16** 实现 UART16550 初始化和 `putch()`，在 SoC 上跑自己编译的 `hello`。
- [ ] **E7-17** 把 UART TX 接入 NVBoard，核对虚拟串口与命令行的输出。
- [ ] **E7-18** 实现 APB GPIO 的 LED 寄存器，用程序驱动 NVBoard 流水灯。
- [ ] **E7-19** 读取 GPIO 拨码开关，实现输入匹配后继续执行的密码锁。
- [ ] **E7-20** 用程序在八位数码管上显示报名编号或自选数字。

### 阶段 D · CSR 与计时

- [ ] **E7-21** 实现 `csrrs`、`mvendorid`、`marchid`，用程序读出并打印。
- [ ] **E7-22** 加入 `mcycle`、`mcycleh`，核对周期计数随时钟推进。
- [ ] **E7-23** 将 AM uptime 接到周期计数器，用 `am-tests mainargs=t` 验证定时输出。

### 阶段 E · SoC 性能、双时钟与复盘

- [ ] **E7-24** 测量 SoC 上 `hello` 的 IPC，通过波形核对周期数。
- [ ] **E7-25** 重新综合 E7 NPC 核心，按综合频率换算时间，运行 SoC 上的 `100.blockchain`。
- [ ] **E7-26（选做）** 批量跑 SoC 上的 `archbench`，记录分数和仿真耗时。
- [ ] **E7-27** 让 `cpuClock` 按整数倍驱动，用波形和 `hello` 验证双时钟工作正常。
- [ ] **E7-28** 外设使用 25 MHz，先以 `k=1` 跑 `100.blockchain` 作为对照。
- [ ] **E7-29** 根据 E7 综合频率选最大的可用 `k`，按 CPU 时钟周期数和实际配置频率重新测量。
- [ ] **E7-30** 用两组双时钟结果分析提高 CPU 频率的收益与访存瓶颈。
- [ ] **E7-31** 根据综合面积与后端面积预留比例估算 NPC 的流片成本。
- [ ] **E7-32** 提供独立 NPC 和 SoC 两种运行入口，分别验证对应的复位地址和程序。

讲义更新检查包括 `SimTop.cpuClock` 和 `gen.sh` 的 `mainargs` 传入方式，分别在 E7-10 与 E7-13 核对。面向面积的综合策略对比是讲义中的待补充练习。

## 二、实测与过程记录

### E7-01 测量单周期基线 IPC

- **预期** — `hello` 正常输出并停机，单周期实现每拍执行一条指令，IPC 为 `1`。
- **测量口径** — 数从复位释放后到 `ebreak` 的 `--trace-inst` 记录，并用 DiffTest 核对执行结果。用 `HIT GOOD TRAP` 的 `cycles` 作分母。以后加入等待状态，指令数需要按实际完成的指令统计。
- **实测** — `hello` 正确输出 `mainargs = 'e7-baseline'.`，指令轨迹和 DiffTest 均记录 **19,519** 条，停机时为 **19,519** 周期，IPC 为 **1.000**。`dummy` 以 `a0=0` 正常停机，`wrong` 以 `a0=1` 触发预期失败。 [指令轨迹](../build/e7_soc_npc/baseline-hello.log) · [UART 输出](../build/e7_soc_npc/baseline-hello-uart.log) · [`dummy`](../build/e7_soc_npc/baseline-dummy.log) · [`wrong`](../build/e7_soc_npc/baseline-wrong.log)

从工作区根目录复现。`insert-arg` 先构建镜像并写入 `e7-baseline` 参数，再由 E7 的 Makefile 启动仿真。

```bash
export AM_HOME="$PWD/abstract-machine" CCACHE_DISABLE=1
e7_build="$PWD/npc/build/e7_soc_npc"
mkdir -p "$e7_build"
make -C am-kernels/kernels/hello ARCH=minirv-npc mainargs=e7-baseline \
  IMAGE_REL="$e7_build/baseline-hello-minirv-npc" insert-arg
make -C npc/e7_soc/npc lint
make -C npc/e7_soc/npc git_commit= run \
  IMG="$e7_build/baseline-hello-minirv-npc.bin" \
  ARGS='--difftest --trace-inst' \
  > "$e7_build/baseline-hello.log" \
  2> "$e7_build/baseline-hello-uart.log"
```

### 后续任务记录模板

- **输入与初始状态** —
- **预期与观察点** —
- **改动文件与复现命令** —
- **实测输出或第一处差异** —
- **复盘问题** —
