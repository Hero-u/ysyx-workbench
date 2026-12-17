# ======================== E6 minirv NPC 构建脚本 ========================
TOPNAME ?= top

COMMON_VSRCS := $(abspath ../../vsrc/Reg.v ../../vsrc/MuxKeyInternal.v ../../vsrc/MuxKey.v ../../vsrc/MuxKeyWithDefault.v)
VSRCS := $(shell find $(abspath ./vsrc) -name "*.v") $(COMMON_VSRCS)
CSRCS := $(shell find $(abspath ./csrc) -name "*.c" -or -name "*.cc" -or -name "*.cpp")
CHDRS := $(wildcard $(abspath ./csrc)/*.h)

BUILD_DIR = $(abspath ../../build/e6_rt_npc)
OBJ_DIR   = $(BUILD_DIR)/obj_dir
BIN       = $(BUILD_DIR)/$(TOPNAME)

VERILATOR = verilator
HOST_OPT ?= -O3
VERILATOR_CFLAGS += -MMD --build -cc -Wall -O3 --x-assign fast --x-initial fast
# Verilator 的 -O3 优化 RTL 转换，宿主 C++ 的优化级别由生成的 Makefile 控制。
VERILATOR_CFLAGS += -MAKEFLAGS "OPT_FAST=$(HOST_OPT) OPT_GLOBAL=$(HOST_OPT)"
ifeq ($(TRACE),1)
VERILATOR_CFLAGS += --trace-vcd
CXXFLAGS += -DENABLE_TRACE=1 -DWAVE_PATH=$(BUILD_DIR)/wave.vcd
endif

CXXFLAGS += -DTOP_NAME="\"V$(TOPNAME)\""

default: $(BIN)

$(shell mkdir -p $(BUILD_DIR))

$(BIN): $(VSRCS) $(CSRCS) $(CHDRS) Makefile
	@rm -rf $(OBJ_DIR)
	$(VERILATOR) $(VERILATOR_CFLAGS) \
		--top-module $(TOPNAME) $(VSRCS) $(CSRCS) \
		$(addprefix -CFLAGS , $(CXXFLAGS)) \
		--Mdir $(OBJ_DIR) --exe -o $(BIN)

all: default

# 运行仿真：make run IMG=path/to/prog.bin [ARGS="..."]
sim: $(BIN)
	$(call git_commit, "sim RTL") # DO NOT REMOVE THIS LINE!!!
	@$(BIN) $(ARGS) $(IMG)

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
