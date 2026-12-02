module top (
  input  wire clk,
  input  wire rst,
  input  wire btn,
  output wire [7:0] led,
  output wire [7:0] seg0,
  output wire [7:0] seg1
);

  wire btn_prev;
  Reg #(1, 1'b0) u_btn_d (
    .clk (clk),
    .rst (rst),
    .din (btn),
    .dout(btn_prev),
    .wen (1'b1)
  );
  // 仅在按钮从 0 变 1 的那一拍产生 1 周期脉冲，作为 LFSR 的写使能 wen！
  wire btn_posedge = btn & (~btn_prev);

  //  8 位 LFSR，结果直接连到 8 位 LED
  lfsr u1_lfsr (
    .clk   (clk),
    .rst   (rst),
    .wen   (btn_posedge),
    .result(led)
  );
  // 把 8 位 result 以十六进制显示在 0 号数码管上
  bcd7seg u1_bcd7seg (
    .b(led[3:0]),
    .h(seg0)
  );
  bcd7seg u2_bcd7seg (
    .b(led[7:4]),
    .h(seg1)
  );
endmodule
