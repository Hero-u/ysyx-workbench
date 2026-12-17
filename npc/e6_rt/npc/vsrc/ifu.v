// 单独仿真取指单元时使用的 DPI-C 包装。
module ifu (
  input             clk,
  input             rst,
  input      [31:0] next_pc,
  output     [31:0] pc,
  output     [31:0] inst
);
  import "DPI-C" function int pmem_read(input int raddr);

  wire [31:0] imem_rdata = rst ? 32'd0 : pmem_read(pc);
  npc_ifu u_ifu (
    .clk (clk), .rst (rst), .next_pc (next_pc),
    .imem_rdata (imem_rdata), .pc (pc), .inst (inst)
  );
endmodule
