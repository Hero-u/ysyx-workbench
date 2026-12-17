# ======================== E7 minirv NPC 构建脚本 ========================
TOPNAME ?= top

VSRCS := $(shell find $(abspath ./vsrc) -name "*.v")
CSRCS := $(shell find $(abspath ./csrc) -name "*.c" -or -name "*.cc" -or -name "*.cpp")
CHDRS := $(wildcard $(abspath ./csrc)/*.h)

BUILD_DIR = $(abspath ../../build/e7_soc_npc)
OBJ_DIR   = $(BUILD_DIR)/obj_dir/$(TOPNAME)
BIN       = $(BUILD_DIR)/$(TOPNAME)

VERILATOR = verilator
VERILATOR_CFLAGS += -MMD --build -cc -Wall -O3 --x-assign fast --x-initial fast

CXXFLAGS += -DTOP_NAME="\"V$(TOPNAME)\""

default: $(BIN)

$(shell mkdir -p $(BUILD_DIR))

$(BIN): $(VSRCS) $(CSRCS) $(CHDRS) Makefile
	@rm -rf $(OBJ_DIR)
	@mkdir -p $(OBJ_DIR)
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
