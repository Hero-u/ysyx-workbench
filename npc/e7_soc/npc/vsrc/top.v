// 仿真顶层：连接 NPC 核心和 C++ 内存、MMIO。
module top (
  input         clk,
  input         rst,
  output [31:0] pc,
  output [31:0] inst
);
  import "DPI-C" function int pmem_read(input int raddr);
  import "DPI-C" function int pmem_read_data(input int raddr, input bit read_clk);
  import "DPI-C" function void pmem_write(input int waddr, input int wdata, input byte wmask);
  import "DPI-C" function void npc_ebreak();

  wire mem_ren, mem_wen, is_ebreak;
  wire [31:0] mem_addr, mem_wdata;
  wire [7:0] mem_wmask;
  wire [31:0] imem_rdata = rst ? 32'd0 : pmem_read(pc);
  // 包含 clk 使两条相邻指令读相同 MMIO 地址时也会重新查询。
  wire [31:0] mem_rdata = mem_ren ? pmem_read_data(mem_addr, clk) : 32'd0;

  npc u_npc (
    .clk (clk), .rst (rst), .pc (pc), .inst (inst),
    .imem_rdata (imem_rdata), .mem_addr (mem_addr),
    .mem_ren (mem_ren), .mem_rdata (mem_rdata),
    .mem_wen (mem_wen), .mem_wdata (mem_wdata), .mem_wmask (mem_wmask),
    .is_ebreak (is_ebreak)
  );

  always @(posedge clk) begin
    if (!rst && mem_wen) pmem_write(mem_addr, mem_wdata, mem_wmask);
    if (!rst && is_ebreak) npc_ebreak();
  end
endmodule
