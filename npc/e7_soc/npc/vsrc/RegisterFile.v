// minirv 通用寄存器堆（RV32E：16 个 32 位寄存器，x0 读出恒为 0、写入无效）
module RegisterFile #(
  parameter ADDR_WIDTH = 4,
  parameter DATA_WIDTH = 32
) (
  input                   clk,
  input  [ADDR_WIDTH-1:0] raddr1,
  output [DATA_WIDTH-1:0] rdata1,
  input  [ADDR_WIDTH-1:0] raddr2,
  output [DATA_WIDTH-1:0] rdata2,
  input  [DATA_WIDTH-1:0] wdata,
  input  [ADDR_WIDTH-1:0] waddr,
  input                   wen
);
  // 加上 public_flat_rd 方便 C++ 仿真环境通过 rootp 读取寄存器检查结果
  reg [DATA_WIDTH-1:0] rf [2**ADDR_WIDTH-1:0] /* verilator public_flat_rd */;

  // 同步写入（带 x0 写入保护）
  always @(posedge clk) begin
    if (wen && (waddr != {ADDR_WIDTH{1'b0}})) begin
      rf[waddr] <= wdata;
    end
  end

  // 双端口组合读（读 x0 恒返回 0）
  assign rdata1 = (raddr1 == {ADDR_WIDTH{1'b0}}) ? {DATA_WIDTH{1'b0}} : rf[raddr1];
  assign rdata2 = (raddr2 == {ADDR_WIDTH{1'b0}}) ? {DATA_WIDTH{1'b0}} : rf[raddr2];
endmodule
