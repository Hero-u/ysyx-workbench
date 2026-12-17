module npc_ifu (
  input         clk,
  input         rst,
  input  [31:0] next_pc,
  input  [31:0] imem_rdata,
  output [31:0] pc,
  output [31:0] inst
);
  Reg #(
    .WIDTH     (32),
    .RESET_VAL (32'h80000000)
  ) u_pc (
    .clk  (clk),
    .rst  (rst),
    .din  (next_pc),
    .dout (pc),
    .wen  (1'b1)
  );

  assign inst = rst ? 32'h00000013 : imem_rdata;
endmodule
