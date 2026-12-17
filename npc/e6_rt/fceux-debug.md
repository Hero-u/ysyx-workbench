# NPC 运行 FCEUX 的画面与刷新速度调试记录

在 NPC 上运行 FCEUX 时，出现了画面难以辨认、刷新速度低的问题。调试围绕程序启动、字符画输出和仿真速度逐步进行。

**1．保存日志，确认程序执行位置**

在工作区根目录执行，采集 45 秒输出。

```bash
cd ~/ysyx-workbench
export AM_HOME="$PWD/abstract-machine"
export NPC_HOME="$PWD/npc"
export CCACHE_DISABLE=1

timeout 45s make -C fceux-am ARCH=minirv-npc mainargs=thwaite \
  ARGS=--difftest git_commit= run > /tmp/fceux-debug.log 2>&1

rg -a 'ROM is|Found ROM|Power on|Initializing video|DiffTest' \
  /tmp/fceux-debug.log
```

日志显示 ROM 已加载，程序执行到了视频初始化。`timeout` 到时会结束测试，通常返回退出码 `124`。

**2．检查画面数据和终端尺寸**

```bash
stty size
```

输出依次是行数、列数。字符画每帧为 60 行、128 列，窗口尺寸不足会导致折行和滚屏。

下面的命令解析当前修正后的字符帧格式。

```bash
python3 - <<'PY'
from pathlib import Path

data = Path("/tmp/fceux-debug.log").read_bytes()
parts = data.split(b"\x1b[H\x1b[J")[1:]
frames = []

for part in parts:
    frame = part[:7739]
    rows = frame.splitlines()
    if len(rows) == 60 and all(len(row) == 128 for row in rows):
        frames.append(frame)

print("完整帧数", len(frames))
print("不同画面数", len(set(frames)))
PY
```

最初采集到了 6 帧完整画面，其中 3 帧内容不同，证明程序已经生成画面并通过串口输出。

**3．调整字符显示**

检查 `fceux-am/src/drivers/sdl/sdl-video.cpp`，发现黑色背景被映射成字符 `o`，密集字符影响辨认。我们将黑色背景改为空格，关闭字符模式的 FPS 文本，并调整清屏和帧尾换行，减少刷新时的干扰与滚屏。

重新编译运行，观察画面后按 `Ctrl+C` 结束。

```bash
make -C fceux-am ARCH=minirv-npc mainargs=thwaite \
  ARGS=--difftest git_commit= run
```

修改后采集到了完整文字画面，采集期间 DiffTest 未报差异。

**4．优化仿真速度并对比**

检查编译命令发现，Verilator 的 `-O3` 用于优化 RTL 转换，生成的宿主 C++ 默认仍使用 `-Os`。在 `npc/e6_rt/npc/Makefile` 中加入以下配置，将宿主 C++ 优化级别改为 `-O3`。

```make
HOST_OPT ?= -O3
VERILATOR_CFLAGS += -MAKEFLAGS "OPT_FAST=$(HOST_OPT) OPT_GLOBAL=$(HOST_OPT)"
```

强制重编译，再运行本次调试保留的测速脚本。

```bash
make -B -C npc/e6_rt/npc HOST_OPT=-O3

python3 -u npc/build/e6_rt_npc/measure-nes-fps.py
```

测速脚本使用当前工作区中保存的优化前程序 `npc/build/e6_rt_npc/fps-before` 和优化后程序 `npc/build/e6_rt_npc/top`，对同一个游戏镜像顺序采集，每轮测量 4 帧。

| 配置 | 完整字符帧间隔中位数 |
| --- | ---: |
| 优化前，关闭 DiffTest | 4.19 秒 |
| 优化后，关闭 DiffTest | 2.98 秒 |
| 优化后，开启 DiffTest | 5.11 秒 |

关闭 DiffTest 时提速约 1.41 倍，三轮对应帧的哈希一致。显示效果得到改善，但刷新速度仍未达到流畅运行的程度。当前需要由主机模拟 NPC，再由 NPC 执行 FCEUX 来模拟红白机，存在多层执行开销。键盘接口也尚未实现，游戏启动说明页本身会保持静止。

[测速脚本](../build/e6_rt_npc/measure-nes-fps.py) · [测量记录](../build/e6_rt_npc/fps-comparison.log) · [测量数据](../build/e6_rt_npc/fps-comparison.json)
