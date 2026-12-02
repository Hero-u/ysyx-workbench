module lfsr (
  input  wire clk,
  input  wire rst,
  input  wire wen,
  output wire [7:0] result
);

 // 反馈位：x8 = x4 ^ x3 ^ x2 ^ x0
  wire feedback = result[4] ^ result[3] ^ result[2] ^ result[0];
  // 右移 1 位并在最高位补 feedback；若意外全 0 则自恢复为 8'b0000_0001
  wire [7:0] result_next = (result == 8'b0) ? 8'b0000_0001
                                            : {feedback, result[7:1]};

  // LFSR 寄存器
  Reg #(8, 8'b1) u_lfsr_reg (
    .clk (clk),
    .rst (rst),
    .din (result_next),
    .dout(result),
    .wen (wen)
  );


endmodule
