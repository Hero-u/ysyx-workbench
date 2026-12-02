// sISA v2.0 简易处理器核心（单周期，全程使用 Reg / MuxKey 模板，无 always 块）
// 指令集：
//   00 | rd[5:4] | rs1[3:2] | rs2[1:0]  -> add   : R[rd] = R[rs1] + R[rs2]
//   01 | rd[5:4] | dir[3]   | idx[2:0]  -> io    : dir=0 读外设到 R[rd]；dir=1 写 R[rd] 到外设
//   10 | rd[5:4] | s[3:2]   | imm[1:0]  -> li    : R[rd] = imm << (s << 1)
//   11 | offset[5:2]        | rs2[1:0]  -> bner0 : if (R[0] != R[rs2]) PC = PC + sign_ext(offset)
module scpu (
  input        clk,
  input        rst,
  input  [7:0] sw,      // 输入设备 idx=000：8 位拨码开关
  input  [4:0] btn,     // 输入设备 idx=001：5 位按钮（高位补 0 扩成 8 位）
  output [7:0] led,     // 输出设备 idx=000：8 位 LED（带输出保持寄存器）
  output [7:0] seg_val, // 输出设备 idx=001：8 位数值，送两位七段数码管显示
  output [7:0] pc       // 导出当前 PC 方便观察与调试
);
  // ======================== 1. 取指 (IF) ========================
  wire [7:0] pc_reg /* verilator public_flat_rd */;
  wire [7:0] pc_next;
  wire [7:0] inst;

  Reg #(8, 8'd0) u_pc (
    .clk (clk),
    .rst (rst),
    .din (pc_next),
    .dout(pc_reg),
    .wen (1'b1)
  );
  assign pc = pc_reg;

  rom u_rom (
    .addr(pc_reg),
    .inst(inst)
  );

  // ======================== 2. 译码 (ID) ========================
  wire [1:0] opcode = inst[7:6];
  wire [1:0] rd     = inst[5:4];
  wire [1:0] rs1    = inst[3:2];
  wire [1:0] rs2    = inst[1:0];
  wire [1:0] li_s   = inst[3:2];
  wire [1:0] li_imm = inst[1:0];
  wire [3:0] offset = inst[5:2];
  wire       io_dir = inst[3];   // 0: 输入(dev -> GPR)，1: 输出(GPR -> dev)
  wire [2:0] io_idx = inst[2:0];

  wire is_add   = (opcode == 2'b00);
  wire is_io    = (opcode == 2'b01);
  wire is_li    = (opcode == 2'b10);
  wire is_bner0 = (opcode == 2'b11);

  // ======================== 3. 通用寄存器访问 ========================
  // 读端口 1 复用：bner0 读 R[0]，io 输出读 R[rd]，add 读 R[rs1]
  wire [1:0] raddr1;
  MuxKey #(4, 2, 2) u_raddr1_mux (
    .out(raddr1),
    .key(opcode),
    .lut({
      2'b00, rs1,
      2'b01, rd,
      2'b10, 2'd0,
      2'b11, 2'd0
    })
  );

  wire [7:0] rdata1;
  wire [7:0] rdata2;
  wire [7:0] gpr_wdata;
  wire       gpr_wen = is_add | is_li | (is_io & (~io_dir));

  gpr u_gpr (
    .clk   (clk),
    .rst   (rst),
    .raddr1(raddr1),
    .rdata1(rdata1),
    .raddr2(rs2),
    .rdata2(rdata2),
    .waddr (rd),
    .wdata (gpr_wdata),
    .wen   (gpr_wen)
  );

  // ======================== 4. 执行 (EX) 与写回 (WB) ========================
  // (1) add 结果
  //wire [7:0] add_res = rdata1 + rdata2;
  wire [7:0] add_res = rdata1 + rdata2 + 8'd1;//注入bug
  // (2) 增强版 li：按 s[1:0] 将 2 位 imm 放到 8 位中的第 0/2/4/6 位
  wire [7:0] li_val;
  MuxKey #(4, 2, 8) u_li_mux (
    .out(li_val),
    .key(li_s),
    .lut({
      2'b00, {6'b0, li_imm},
      2'b01, {4'b0, li_imm, 2'b0},
      2'b10, {2'b0, li_imm, 4'b0},
      2'b11, {li_imm, 6'b0}
    })
  );

  // (3) io 输入设备多路选择（idx=000: 开关, idx=001: 按钮）
  wire [7:0] dev_in;
  MuxKeyWithDefault #(2, 3, 8) u_dev_in_mux (
    .out        (dev_in),
    .key        (io_idx),
    .default_out(8'd0),
    .lut        ({
      3'b000, sw,
      3'b001, {3'b0, btn}
    })
  );

  // 写回数据选择：add -> add_res, io输入 -> dev_in, li -> li_val
  MuxKeyWithDefault #(3, 2, 8) u_wdata_mux (
    .out        (gpr_wdata),
    .key        (opcode),
    .default_out(8'd0),
    .lut        ({
      2'b00, add_res,
      2'b01, dev_in,
      2'b10, li_val
    })
  );

  // (4) io 输出保持寄存器（idx=000: LED, idx=001: 七段数码管）
  wire io_out_en = is_io & io_dir;
  Reg #(8, 8'd0) u_led_reg (
    .clk (clk),
    .rst (rst),
    .din (rdata1),
    .dout(led),
    .wen (io_out_en & (io_idx == 3'b000))
  );
  Reg #(8, 8'd0) u_seg_reg (
    .clk (clk),
    .rst (rst),
    .din (rdata1),
    .dout(seg_val),
    .wen (io_out_en & (io_idx == 3'b001))
  );

  // ======================== 5. 更新 PC ========================
  // 复用同一个 8 位加法器：跳转时加 4 位符号扩展 offset，否则加 1
  wire       branch_taken = is_bner0 & (rdata1 != rdata2);
  wire [7:0] offset_sext  = {{4{offset[3]}}, offset};
  wire [7:0] pc_delta     = branch_taken ? offset_sext : 8'd1;
  assign pc_next = pc_reg + pc_delta;
endmodule
