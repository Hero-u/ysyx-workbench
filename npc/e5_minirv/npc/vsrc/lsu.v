// LSU (Load-Store Unit)：通过 DPI-C 实现 lw / lbu / sw / sb 访存
module lsu (
  input         clk,
  input         rst,
  input  [31:0] exu_res,
  input  [31:0] rdata2,
  input         mem_ren,
  input         is_lbu,
  input         mem_wen,
  input         is_sb,
  output [31:0] lsu_res
);
  import "DPI-C" function int  pmem_read(input int raddr);
  import "DPI-C" function void pmem_write(input int waddr, input int wdata, input byte wmask);

  // 1. 组合读（仅 mem_ren 有效时读取 4 字节对齐字）
  reg [31:0] rdata_word;
  always @(*) begin
    if (mem_ren) begin
      rdata_word = pmem_read(exu_res);
    end else begin
      rdata_word = 32'd0;
    end
  end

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

  // 2. 同步写（时钟上升沿且非复位态执行）：sw 掩码 0x0f，sb 按 addr[1:0] 移位
  wire [7:0]  sb_wmask  = 8'b0000_0001 << exu_res[1:0];
  wire [7:0]  mem_wmask = is_sb ? sb_wmask : 8'h0f;
  wire [31:0] mem_wdata = is_sb ? {4{rdata2[7:0]}} : rdata2;

  always @(posedge clk) begin
    if (!rst && mem_wen) begin
      pmem_write(exu_res, mem_wdata, mem_wmask);
    end
  end
endmodule
