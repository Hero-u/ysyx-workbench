// sCPU 通用寄存器堆：4 个 8 位寄存器（R[0] ~ R[3]），支持 2 读 1 写
module gpr (
  input        clk,
  input        rst,
  input  [1:0] raddr1,
  output [7:0] rdata1,
  input  [1:0] raddr2,
  output [7:0] rdata2,
  input  [1:0] waddr,
  input  [7:0] wdata,
  input        wen
);
  wire [7:0] r0 /* verilator public_flat_rd */;
  wire [7:0] r1 /* verilator public_flat_rd */;
  wire [7:0] r2 /* verilator public_flat_rd */;
  wire [7:0] r3 /* verilator public_flat_rd */;

  // 4 个 8 位寄存器，复位值均为 0，通过写地址译码产生独热写使能
  Reg #(8, 8'd0) u_r0 (.clk(clk), .rst(rst), .din(wdata), .dout(r0), .wen(wen & (waddr == 2'd0)));
  Reg #(8, 8'd0) u_r1 (.clk(clk), .rst(rst), .din(wdata), .dout(r1), .wen(wen & (waddr == 2'd1)));
  Reg #(8, 8'd0) u_r2 (.clk(clk), .rst(rst), .din(wdata), .dout(r2), .wen(wen & (waddr == 2'd2)));
  Reg #(8, 8'd0) u_r3 (.clk(clk), .rst(rst), .din(wdata), .dout(r3), .wen(wen & (waddr == 2'd3)));

  // 读端口 1
  MuxKey #(4, 2, 8) u_rd1 (
    .out(rdata1),
    .key(raddr1),
    .lut({
      2'd0, r0,
      2'd1, r1,
      2'd2, r2,
      2'd3, r3
    })
  );

  // 读端口 2
  MuxKey #(4, 2, 8) u_rd2 (
    .out(rdata2),
    .key(raddr2),
    .lut({
      2'd0, r0,
      2'd1, r1,
      2'd2, r2,
      2'd3, r3
    })
  );
endmodule
