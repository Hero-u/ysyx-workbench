# ======================== 基本配置（可用命令行覆盖） ========================
# 支持两种用法（避免不同实验互相覆盖）：
#   1) 默认运行当前基础练习：make run / make lint
#   2) 按实验独立目录运行：  make EXP=exp2_encode83 run / make EXP=exp2_encode83 lint
# 公共 RTL 模板文件（Reg / MuxKey 积木，所有实验均可直接复用）
COMMON_VSRCS := $(abspath ./vsrc/Reg.v ./vsrc/MuxKeyInternal.v ./vsrc/MuxKey.v ./vsrc/MuxKeyWithDefault.v)

ifdef EXP
# E4 实验目录：e4_exps/<EXP>/{vsrc,constr,csrc}，产物隔离在 build/<EXP>/
EXP_DIR := e4_exps/$(EXP)
TOPNAME ?= top
NXDC_FILES ?= $(wildcard $(EXP_DIR)/constr/*.nxdc)
VSRCS ?= $(shell find $(abspath $(EXP_DIR)/vsrc) -name "*.v") $(COMMON_VSRCS)
CSRCS ?= $(shell find $(abspath $(EXP_DIR)/csrc) -name "*.c" -or -name "*.cc" -or -name "*.cpp")
BUILD_DIR = ./build/$(EXP)
else
# 默认模式：运行 npc/ 下的默认顶层模块
TOPNAME ?= light
NXDC_FILES ?= constr/light.nxdc
VSRCS ?= $(abspath ./vsrc/$(TOPNAME).v) $(COMMON_VSRCS)
CSRCS ?= $(abspath ./csrc/main_light.cpp)
BUILD_DIR = ./build
endif

# 额外的 C/C++ 头文件搜索路径
INC_PATH ?=

# ======================== Verilator 编译选项 ========================
VERILATOR = verilator
# -MMD             : 生成头文件依赖关系（.d），便于增量编译
# --build          : 生成 C++ 代码后自动调用 make 编译出可执行文件
# -cc              : 将 Verilog 编译为 C++ 模型
# -Wall            : 开启所有静态检查警告
# -O3              : 开启高级编译优化（流水灯等大周期计数时非常关键）
# --x-assign fast  : 将不定态 X 按更快的方式处理，提升仿真速度
# --x-initial fast : 寄存器/变量按更快的方式初始化
# --noassert       : 禁用 RTL 中的断言，减少仿真开销
VERILATOR_CFLAGS += -MMD --build -cc -Wall \
				-O3 --x-assign fast --x-initial fast --noassert

# ======================== 构建输出目录与目标文件名 ========================
# Verilator 生成的 C++ 源码和中间 .o 文件目录
OBJ_DIR = $(BUILD_DIR)/obj_dir
# 最终生成的仿真可执行文件路径
BIN = $(BUILD_DIR)/$(TOPNAME)

# 默认目标（放在 include ../Makefile 之前，确保直接输入 make 时默认构建 $(BIN)）
default: $(BIN)

# 解析 Makefile 时立即创建构建目录，避免后续生成文件时目录不存在
$(shell mkdir -p $(BUILD_DIR))

# ======================== NVBoard 引脚自动绑定 ========================
# 根据 .nxdc 约束文件自动生成 auto_bind.cpp，提供 nvboard_bind_all_pins() 函数
# $^ 表示所有依赖（即 $(NXDC_FILES)），$@ 表示目标本身（即 $(SRC_AUTO_BIND)）
SRC_AUTO_BIND = $(abspath $(BUILD_DIR)/auto_bind.cpp)
$(SRC_AUTO_BIND): $(NXDC_FILES)
	python3 $(NVBOARD_HOME)/scripts/auto_pin_bind.py $^ $@

# 将自动生成的引脚绑定代码追加到 C++ 源文件列表中一起编译（用 override 确保命令行覆盖 CSRCS 时依然会追加）
override CSRCS += $(SRC_AUTO_BIND)

# ======================== 引入 NVBoard 构建规则 ========================
# 若未设置环境变量 NVBOARD_HOME，则默认指向同级的 ../nvboard 目录
NVBOARD_HOME ?= $(abspath ../nvboard)
# 引入后会自动定义 NVBOARD_ARCHIVE（nvboard.a 静态库）、INC_PATH、CXXFLAGS 和 LDFLAGS（SDL2 库）
include $(NVBOARD_HOME)/scripts/nvboard.mk

# ======================== Verilator 编译与链接规则 ========================
# 将 INC_PATH 中的每个目录前加上 -I，例如 /path -> -I/path
INCFLAGS = $(addprefix -I, $(INC_PATH))
# -DTOP_NAME="\"V$(TOPNAME)\"" 向 C++ 传入宏 TOP_NAME（如 Vtop），方便通用 C++ 驱动复用
CXXFLAGS += $(INCFLAGS) -DTOP_NAME="\"V$(TOPNAME)\""

# 依赖全部 RTL、C++ 源文件及 NVBoard 静态库，生成最终可执行文件 $(BIN)
# addprefix 用于给每个编译/链接参数加上 -CFLAGS / -LDFLAGS 前缀传给 Verilator
# --Mdir 指定中间目录，--exe 表示生成可执行文件，-o 指定输出可执行文件路径
$(BIN): $(VSRCS) $(CSRCS) $(NVBOARD_ARCHIVE)
	@rm -rf $(OBJ_DIR)
	$(VERILATOR) $(VERILATOR_CFLAGS) \
		--top-module $(TOPNAME) $^ \
		$(addprefix -CFLAGS , $(CXXFLAGS)) $(addprefix -LDFLAGS , $(LDFLAGS)) \
		--Mdir $(OBJ_DIR) --exe -o $(abspath $(BIN))

# ======================== 常用伪目标 ========================
# 编译默认目标（只编译，不运行）
all: default

# 运行仿真：先通过 git_commit 记录开发追踪到 tracer-ysyx 分支，再启动可执行文件（@ 表示不回显命令）
sim: $(BIN)
	$(call git_commit, "sim RTL") # DO NOT REMOVE THIS LINE!!!
	@$(BIN)

# 兼容 nvboard/example 的习惯用法，make run 等价于 make sim
run: sim

# 仅做 RTL 静态代码检查（不生成 C++，用于尽早发现位宽不匹配等隐患）
lint:
	$(VERILATOR) --lint-only -Wall --top-module $(TOPNAME) $(VSRCS)

# 使用 GTKWave 打开波形文件
wave:
	gtkwave wave.vcd

# 清理构建产物（带 EXP=... 时只清理该实验，不带时清理整个 ./build）
clean:
	rm -rf $(BUILD_DIR)

# ======================== 引入 ysyx 根目录追踪脚本 ========================
# 兜底：尚未初始化 nemu（NEMU_HOME 为空）时，让 ../Makefile 中的 YSYX_HOME=$(NEMU_HOME)/.. 正确指向仓库根目录
ifeq ($(NEMU_HOME),)
export NEMU_HOME := $(abspath .)
endif

# 引入根目录 Makefile，提供 git_commit 宏用于一生一芯过程追踪
include ../Makefile

# 声明伪目标，避免目录中出现同名文件导致规则失效
.PHONY: default all sim run lint wave clean
