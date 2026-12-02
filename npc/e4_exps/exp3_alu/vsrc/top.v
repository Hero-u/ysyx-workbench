module top (
  input  [3:0] a,
  input  [3:0] b,
  input  [2:0] op,
  output [3:0] result,
  output       carry,
  output       overflow,//overflow 表示“有符号溢出
  output       zero,
  output [7:0] seg0
);
//carry 看最高位有没有向外进 1；
//`overflow` 看有符号的真实答案能不能用 4 位补码表示
  alu u_alu (
    .a       (a),
    .b       (b),
    .op      (op),
    .result  (result),
    .carry   (carry),
    .overflow(overflow),
    .zero    (zero)
  );

  // 把 4 位 result 以十六进制显示在 0 号数码管上
  bcd7seg u_bcd7seg (
    .b(result),
    .h(seg0)
  );
endmodule
