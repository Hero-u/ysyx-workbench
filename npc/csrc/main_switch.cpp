#include <cstdio>
#include <cstdlib>
#include <cassert>

#include "verilated.h"
#include "Vtop.h"

int main(int argc, char** argv) {
    VerilatedContext context;
    context.commandArgs(argc, argv);

    Vtop top{&context};

    while (!context.gotFinish()) {
        int a = std::rand() & 1;
        int b = std::rand() & 1;

        top.a = a;
        top.b = b;
        top.eval();

        std::printf("a = %d, b = %d, f = %d\n",
                    a, b, static_cast<int>(top.f));

        assert(top.f == (a ^ b));
    }

    top.final();
    return 0;
}