// 可综合的 minirv 核心，取指和数据存储器连接到顶层端口。
module npc (
  input         clk,
  input         rst,
  output [31:0] pc,
  output [31:0] inst,
  input  [31:0] imem_rdata,
  output        mem_ren,
  output        mem_wen,
  output [31:0] mem_addr,
  input  [31:0] mem_rdata,
  output [31:0] mem_wdata,
  output [7:0]  mem_wmask,
  output        is_ebreak
);
  wire [31:0] next_pc;
  wire [3:0]  rd, rs1, rs2;
  wire [31:0] imm;
  wire        rf_wen;
  wire        is_add, is_lui, is_jalr;
  wire        is_lbu, is_sb;
  wire [31:0] rdata1, rdata2;
  wire [31:0] exu_res;
  wire [31:0] lsu_res;
  wire [31:0] wdata;

  assign mem_addr = exu_res;

  npc_ifu u_ifu (
    .clk     (clk),
    .rst     (rst),
    .next_pc (next_pc),
    .imem_rdata (imem_rdata),
    .pc      (pc),
    .inst    (inst)
  );

  idu u_idu (
    .inst      (inst),
    .rd        (rd),
    .rs1       (rs1),
    .rs2       (rs2),
    .imm       (imm),
    .rf_wen    (rf_wen),
    .is_add    (is_add),
    .is_lui    (is_lui),
    .is_jalr   (is_jalr),
    .mem_ren   (mem_ren),
    .is_lbu    (is_lbu),
    .mem_wen   (mem_wen),
    .is_sb     (is_sb),
    .is_ebreak (is_ebreak)
  );

  RegisterFile #(
    .ADDR_WIDTH (4),
    .DATA_WIDTH (32)
  ) u_rf (
    .clk    (clk),
    .raddr1 (rs1),
    .rdata1 (rdata1),
    .raddr2 (rs2),
    .rdata2 (rdata2),
    .wdata  (wdata),
    .waddr  (rd),
    .wen    (rf_wen)
  );

  exu u_exu (
    .rdata1  (rdata1),
    .rdata2  (rdata2),
    .imm     (imm),
    .is_add  (is_add),
    .is_lui  (is_lui),
    .exu_res (exu_res)
  );

  lsu u_lsu (
    .exu_res (exu_res),
    .rdata2  (rdata2),
    .rdata_word (mem_rdata),
    .mem_ren (mem_ren),
    .is_lbu  (is_lbu),
    .is_sb   (is_sb),
    .lsu_res (lsu_res),
    .mem_wdata (mem_wdata),
    .mem_wmask (mem_wmask)
  );

  wbu u_wbu (
    .pc        (pc),
    .lsu_res   (lsu_res),
    .is_jalr   (is_jalr),
    .is_ebreak (is_ebreak),
    .wdata     (wdata),
    .next_pc   (next_pc)
  );
endmodule
