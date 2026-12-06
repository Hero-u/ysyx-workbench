// minirv NPC 顶层模块：连接 IFU -> IDU -> RegisterFile -> EXU -> LSU -> WBU
// E5-17：IFU 与 LSU 均通过 DPI-C (pmem_read / pmem_write) 访存；pc/inst 仅作观测输出
module top (
  input         clk,
  input         rst,
  output [31:0] pc,
  output [31:0] inst
);
  wire [31:0] next_pc;
  wire [3:0]  rd, rs1, rs2;
  wire [31:0] imm;
  wire        rf_wen;
  wire        is_add, is_lui, is_jalr;
  wire        mem_ren, is_lbu, mem_wen, is_sb;
  wire        is_ebreak;
  wire [31:0] rdata1, rdata2;
  wire [31:0] exu_res;
  wire [31:0] lsu_res;
  wire [31:0] wdata;

  ifu u_ifu (
    .clk     (clk),
    .rst     (rst),
    .next_pc (next_pc),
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
    .clk     (clk),
    .rst     (rst),
    .exu_res (exu_res),
    .rdata2  (rdata2),
    .mem_ren (mem_ren),
    .is_lbu  (is_lbu),
    .mem_wen (mem_wen),
    .is_sb   (is_sb),
    .lsu_res (lsu_res)
  );

  wbu u_wbu (
    .clk       (clk),
    .rst       (rst),
    .pc        (pc),
    .lsu_res   (lsu_res),
    .is_jalr   (is_jalr),
    .is_ebreak (is_ebreak),
    .wdata     (wdata),
    .next_pc   (next_pc)
  );
endmodule
