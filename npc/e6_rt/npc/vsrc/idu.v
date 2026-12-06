// IDU (Instruction Decode Unit)：译码 minirv 全部 8 条指令 + ebreak
// 支持指令：addi, add, lui, jalr, lw, lbu, sw, sb, ebreak
module idu (
  input  [31:0] inst,
  output [3:0]  rd,
  output [3:0]  rs1,
  output [3:0]  rs2,
  output [31:0] imm,
  output        rf_wen,
  output        is_add,
  output        is_lui,
  output        is_jalr,
  output        mem_ren,
  output        is_lbu,
  output        mem_wen,
  output        is_sb,
  output        is_ebreak
);
  wire [6:0] opcode = inst[6:0];
  wire [2:0] funct3 = inst[14:12];
  wire [6:0] funct7 = inst[31:25];

  assign rd  = inst[10:7];
  assign rs1 = inst[18:15];
  assign rs2 = inst[23:20];

  // 3 种立即数格式：I 型 / S 型 / U 型
  wire [31:0] imm_i = {{20{inst[31]}}, inst[31:20]};
  wire [31:0] imm_s = {{20{inst[31]}}, inst[31:25], inst[11:7]};
  wire [31:0] imm_u = {inst[31:12], 12'd0};

  // 指令译码
  wire is_addi   = (opcode == 7'b0010011) && (funct3 == 3'b000);
  wire is_add_i  = (opcode == 7'b0110011) && (funct3 == 3'b000) && (funct7 == 7'b0000000);
  wire is_lui_i  = (opcode == 7'b0110111);
  wire is_jalr_i = (opcode == 7'b1100111) && (funct3 == 3'b000);
  wire is_lw     = (opcode == 7'b0000011) && (funct3 == 3'b010);
  wire is_lbu_i  = (opcode == 7'b0000011) && (funct3 == 3'b100);
  wire is_sw     = (opcode == 7'b0100011) && (funct3 == 3'b010);
  wire is_sb_i   = (opcode == 7'b0100011) && (funct3 == 3'b000);
  wire is_store  = is_sw || is_sb_i;
  wire is_load   = is_lw || is_lbu_i;

  // 按指令类型选择立即数（默认 I 型）
  MuxKeyWithDefault #(
    .NR_KEY   (2),
    .KEY_LEN  (2),
    .DATA_LEN (32)
  ) u_imm_mux (
    .out         (imm),
    .key         ({is_lui_i, is_store}),
    .default_out (imm_i),
    .lut         ({
      2'b10, imm_u,
      2'b01, imm_s
    })
  );

  assign is_add    = is_add_i;
  assign is_lui    = is_lui_i;
  assign is_jalr   = is_jalr_i;
  assign mem_ren   = is_load;
  assign is_lbu    = is_lbu_i;
  assign mem_wen   = is_store;
  assign is_sb     = is_sb_i;
  assign is_ebreak = (inst == 32'h00100073);
  assign rf_wen    = is_addi || is_add_i || is_lui_i || is_jalr_i || is_load;
endmodule
