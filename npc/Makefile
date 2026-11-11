.DEFAULT_GOAL := sim

.PHONY: sim wave

sim:
	$(call git_commit, "sim RTL") # DO NOT REMOVE THIS LINE!!!
	verilator --cc --exe --build -j 2 -Wall \
		--trace-vcd \
		--top-module top \
		--Mdir obj_dir/wave \
		$(abspath csrc/main_wave.cpp) $(abspath vsrc/top.v)
	./obj_dir/wave/Vtop

wave:
	gtkwave wave.vcd

include ../Makefile
