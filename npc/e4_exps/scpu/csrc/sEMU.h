#ifndef __SEMU_H__
#define __SEMU_H__

#include <cstdint>

// 复位 REF (sEMU) 内部状态（PC=0, R[0..3]=0）
void ref_reset();

// 让 REF (sEMU) 执行一条指令
void ref_inst_cycle();

// 获取 REF 的 4 个通用寄存器数组指针 R[0..3]
const uint8_t *ref_get_regs();

// 获取 REF 当前 PC
uint8_t ref_get_pc();

// 按地址读取指令机器码（用于报错时打印出错指令）
uint8_t ref_get_inst(uint8_t pc);

#endif
