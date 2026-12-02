// 指令存储器 ROM（256x8）：存放 sISA v2.0 数列求和程序 1+2+...+10 = 55 (0x37)
module rom (
  input  [7:0] addr,
  output [7:0] inst
);
  MuxKeyWithDefault #(12, 8, 8) u_rom (
    .out        (inst),
    .key        (addr),
    .default_out(8'hC3), // 默认原地停机（bner0 0, r3）
    .lut        ({
      8'd0,  8'h86, // li    r0, 2<<2   ; r0 = 8
      8'd1,  8'h92, // li    r1, 2<<0   ; r1 = 2
      8'd2,  8'h01, // add   r0, r0, r1 ; r0 = 10 (循环上限)
      8'd3,  8'h90, // li    r1, 0      ; r1 = 0  (当前项 i)
      8'd4,  8'hA1, // li    r2, 1      ; r2 = 1  (步长 1)
      8'd5,  8'hB0, // li    r3, 0      ; r3 = 0  (累加和 sum)
      8'd6,  8'h16, // add   r1, r1, r2 ; i = i + 1
      8'd7,  8'h3D, // add   r3, r3, r1 ; sum = sum + i
      8'd8,  8'hF9, // bner0 -2, r1     ; if (r0 != r1) PC = PC - 2 (跳回 6)
      8'd9,  8'h78, // io    r3, out, 0 ; LED = r3 (55 = 0x37 = 0011_0111)
      8'd10, 8'h79, // io    r3, out, 1 ; SEG = r3 (数码管显示 37)
      8'd11, 8'hC3  // bner0 0, r3      ; 原地停机循环 (PC 停在 11)
    })
  );
endmodule
