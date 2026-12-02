module top (
  input        clk,
  input        rst,
  input  [7:0] sw,
  input  [4:0] btn,
  output [7:0] led,
  output [7:0] seg0,
  output [7:0] seg1,
  output [7:0] seg6,
  output [7:0] seg7
);
  wire [7:0] seg_val;
  wire [7:0] pc;

  scpu u_scpu (
    .clk    (clk),
    .rst    (rst),
    .sw     (sw),
    .btn    (btn),
    .led    (led),
    .seg_val(seg_val),
    .pc     (pc)
  );

  // 低两位 [seg1 seg0] 显示 io 输出到数码管的 8 位十六进制结果（1+..+10 = 55 = 0x37）
  bcd7seg u_seg0 (.b(seg_val[3:0]), .h(seg0));
  bcd7seg u_seg1 (.b(seg_val[7:4]), .h(seg1));

  // 高两位 [seg7 seg6] 顺手显示当前 PC（程序结束后停在 0x0B）
  bcd7seg u_seg6 (.b(pc[3:0]), .h(seg6));
  bcd7seg u_seg7 (.b(pc[7:4]), .h(seg7));
endmodule
