// LSU：选取读回的字节，并生成内存写数据和字节掩码。
module lsu (
  input  [31:0] exu_res,
  input  [31:0] rdata2,
  input  [31:0] rdata_word,
  input         mem_ren,
  input         is_lbu,
  input         is_sb,
  output [31:0] lsu_res,
  output [31:0] mem_wdata,
  output [7:0]  mem_wmask
);
  // 小端序按 addr[1:0] 提取字节，供 lbu 零扩展使用
  wire [7:0] rdata_byte;
  MuxKey #(
    .NR_KEY   (4),
    .KEY_LEN  (2),
    .DATA_LEN (8)
  ) u_lbu_mux (
    .out (rdata_byte),
    .key (exu_res[1:0]),
    .lut ({
      2'd0, rdata_word[7:0],
      2'd1, rdata_word[15:8],
      2'd2, rdata_word[23:16],
      2'd3, rdata_word[31:24]
    })
  );

  wire [31:0] load_data = is_lbu ? {24'd0, rdata_byte} : rdata_word;
  assign lsu_res = mem_ren ? load_data : exu_res;

  // sw 的掩码为 0x0f，sb 按 addr[1:0] 选择目标字节。
  wire [7:0]  sb_wmask  = 8'b0000_0001 << exu_res[1:0];
  assign mem_wmask = is_sb ? sb_wmask : 8'h0f;
  assign mem_wdata = is_sb ? {4{rdata2[7:0]}} : rdata2;
endmodule
