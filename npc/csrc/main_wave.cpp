
#include <cassert>
#include <cstdio>

#include "verilated.h"
#include "verilated_vcd_c.h"
#include "Vtop.h"

int main(int argc, char** argv) {
    VerilatedContext context;
    context.commandArgs(argc, argv);
    context.traceEverOn(true);//	开启仿真跟踪能力

    Vtop top{&context};
    VerilatedVcdC wave;

    top.trace(&wave, 99);//	将模型连接到波形对象，指定跟踪层级深度
    wave.open("wave.vcd");//	打开输出文件

    // 按 00、01、10、11 顺序测试，重复四轮
    for (int i = 0; i < 16 && !context.gotFinish(); ++i) {
        int a = (i >> 1) & 1;
        int b = i & 1;

        top.a = a;
        top.b = b;
        top.eval();

        wave.dump(context.time());	//记录当前仿真时刻的信号值

        std::printf("a=%d, b=%d, f=%d\n",
                    a, b, static_cast<int>(top.f));
        assert(top.f == (a ^ b));

        context.timeInc(10);//将仿真时间推进 10 个精度单位
    }

    top.final();
    wave.dump(context.time());
    wave.close();//	写完并关闭文件
    return 0;
}
