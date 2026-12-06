// WBU (WriteBack Unit)：准备寄存器写回数据并计算下一拍 PC
module wbu (
  input         clk,
  input         rst,
  input  [31:0] pc,
  input  [31:0] lsu_res,
  input         is_jalr,
  input         is_ebreak,
  output [31:0] wdata,
  output [31:0] next_pc
);
  import "DPI-C" function void npc_ebreak();

  wire [31:0] snpc        = pc + 32'd4;
  wire [31:0] jalr_target = {lsu_res[31:1], 1'b0};

  assign wdata   = is_jalr ? snpc : lsu_res;
  assign next_pc = is_ebreak ? pc : (is_jalr ? jalr_target : snpc);

  always @(posedge clk) begin
    if (!rst && is_ebreak) begin
      npc_ebreak();
    end
  end
endmodule
