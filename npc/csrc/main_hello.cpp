#include "verilated.h"
#include "Vexample.h"
/*
- VerilatedContext context：创建一个管理仿真状态的对象。
- Vexample top{&context}：创建硬件模型对象，并关联仿真环境。
- top.eval()：调用对象的方法，计算模型的行为。
- top.final()：处理 Verilog 的 final 块；本例没有这样的块。
Vexample.h 不需要手写，Verilator 会根据模块 example 自动生成它。
*/
int main(int argc, char** argv) {
    VerilatedContext context;
    context.commandArgs(argc, argv);

    Vexample top{&context};

    while (!context.gotFinish()) {
        top.eval();
    }

    top.final();
    return 0;
}
