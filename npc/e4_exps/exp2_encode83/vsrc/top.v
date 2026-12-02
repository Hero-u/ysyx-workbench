module top (
  input  [7:0] x,
  input        en,
  output [2:0] y,
  output       valid,
  output [7:0] seg0
);
  // 1. 实例化 8-3 优先编码器
  encode83 u_encode83 (
    .x    (x),
    .en   (en),
    .y    (y),
    .valid(valid)
  );

  // 2. 实例化七段数码管译码器（把 3 位 y 高位补 0 扩成 4 位）
  wire [7:0] seg_raw;
  bcd7seg u_bcd7seg (
    .b({1'b0, y}),
    .h(seg_raw)
  );

  // 3. 无有效输入（valid == 0）时让数码管全灭，避免和数字 0 混淆
  assign seg0 = valid ? seg_raw : 8'b1111_1111;
endmodule
