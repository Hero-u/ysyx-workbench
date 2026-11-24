#include <cstdio>
#include <nvboard.h>
#include "Vtop.h"
/*
 *nvboard_bind_all_pins() 由 NVBoard 根据 .nxdc 生成。循环中，`nvboard_update()` 处理板卡输入和显示，`dut.eval()` 根据最新输入重新计算 f。异或门是组合逻辑，改变输入后调用 eval() 就能更新输出
 * */
void nvboard_bind_all_pins(Vtop *top);

int main() {
    Vtop dut;
    nvboard_bind_all_pins(&dut);
    nvboard_init();

    dut.eval();
    int last_input = -1;
    while (true) {
        nvboard_update();
        dut.eval();

        const int a = dut.a;
        const int b = dut.b;
        const int input = (a << 1) | b;
        if (input != last_input) {
            std::printf("a=%d b=%d f=%d\n", a, b, static_cast<int>(dut.f));
            std::fflush(stdout);
            last_input = input;
        }
    }
}
