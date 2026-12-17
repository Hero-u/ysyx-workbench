// EXU (EXecution Unit)：统一复用单加法器完成算术、地址计算与 lui
module exu (
  input  [31:0] rdata1,
  input  [31:0] rdata2,
  input  [31:0] imm,
  input         is_add,
  input         is_lui,
  output [31:0] exu_res
);
  wire [31:0] op1 = is_lui ? 32'd0 : rdata1;
  wire [31:0] op2 = is_add ? rdata2 : imm;

  assign exu_res = op1 + op2;
endmodule
