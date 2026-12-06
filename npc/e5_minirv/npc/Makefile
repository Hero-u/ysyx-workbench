# ======================== E5 minirv NPC 构建脚本 ========================
# 纯 Verilator 命令行仿真（无需 NVBoard），构建产物统一放在 npc/build/e5_minirv_npc/（已被 git 忽略）
TOPNAME ?= top

# 复用 npc/vsrc/ 下的公共结构化模板（Reg / MuxKey）
COMMON_VSRCS := $(abspath ../../vsrc/Reg.v ../../vsrc/MuxKeyInternal.v ../../vsrc/MuxKey.v ../../vsrc/MuxKeyWithDefault.v)
VSRCS := $(shell find $(abspath ./vsrc) -name "*.v") $(COMMON_VSRCS)
CSRCS := $(shell find $(abspath ./csrc) -name "*.c" -or -name "*.cc" -or -name "*.cpp")

BUILD_DIR = $(abspath ../../build/e5_minirv_npc)
OBJ_DIR   = $(BUILD_DIR)/obj_dir
BIN       = $(BUILD_DIR)/$(TOPNAME)

VERILATOR = verilator
VERILATOR_CFLAGS += -MMD --build -cc -Wall -O3 --x-assign fast --x-initial fast
# 需要导出波形时可传 TRACE=1：make TRACE=1 run
ifeq ($(TRACE),1)
VERILATOR_CFLAGS += --trace-vcd
CXXFLAGS += -DENABLE_TRACE=1 -DWAVE_PATH=$(BUILD_DIR)/wave.vcd
endif

CXXFLAGS += -DTOP_NAME="\"V$(TOPNAME)\""

default: $(BIN)

$(shell mkdir -p $(BUILD_DIR))

$(BIN): $(VSRCS) $(CSRCS)
	@rm -rf $(OBJ_DIR)
	$(VERILATOR) $(VERILATOR_CFLAGS) \
		--top-module $(TOPNAME) $^ \
		$(addprefix -CFLAGS , $(CXXFLAGS)) \
		--Mdir $(OBJ_DIR) --exe -o $(BIN)

all: default

sim: $(BIN)
	$(call git_commit, "sim RTL") # DO NOT REMOVE THIS LINE!!!
	@$(BIN)

run: sim

lint:
	$(VERILATOR) --lint-only -Wall --top-module $(TOPNAME) $(VSRCS)

clean:
	rm -rf $(BUILD_DIR)

# 兜底：尚未初始化 nemu（NEMU_HOME 为空）时指向 npc/，使 $(NEMU_HOME)/.. 为仓库根目录
ifeq ($(NEMU_HOME),)
export NEMU_HOME := $(abspath ../..)
endif

include ../../../Makefile

.PHONY: default all sim run lint clean
