module top (
  input        clk,
  input        rst,
  input        ps2_clk,
  input        ps2_data,
  output [7:0] seg0,
  output [7:0] seg1,
  output [7:0] seg2,
  output [7:0] seg3,
  output [7:0] seg4,
  output [7:0] seg5,
  output [7:0] seg6,
  output [7:0] seg7
);
  // 1. PS/2 接收器
  wire [7:0] kbd_data;
  wire       kbd_valid;
  ps2_keyboard u_ps2 (
    .clk       (clk),
    .rst       (rst),
    .ps2_clk   (ps2_clk),
    .ps2_data  (ps2_data),
    .data      (kbd_data),
    .data_valid(kbd_valid)
  );

  // 2. 通码/断码状态机与按键计数
  wire       pressed;
  wire [7:0] cur_key;
  wire [7:0] key_cnt;
  kbd_fsm u_fsm (
    .clk       (clk),
    .rst       (rst),
    .data      (kbd_data),
    .data_valid(kbd_valid),
    .pressed   (pressed),
    .cur_key   (cur_key),
    .key_cnt   (key_cnt)
  );

  // 3. 扫描码 -> ASCII 译码
  wire [7:0] ascii;
  scancode2ascii u_ascii (
    .scancode(cur_key),
    .ascii   (ascii)
  );

  // 4. 七段数码管显示：
  //    [seg7 seg6] = 按键总次数 | [seg5 seg4] = 熄灭分隔 | [seg3 seg2] = ASCII | [seg1 seg0] = 扫描码
  wire [7:0] seg0_raw, seg1_raw, seg2_raw, seg3_raw;
  bcd7seg u_seg0 (.b(cur_key[3:0]), .h(seg0_raw));
  bcd7seg u_seg1 (.b(cur_key[7:4]), .h(seg1_raw));
  bcd7seg u_seg2 (.b(ascii[3:0]),   .h(seg2_raw));
  bcd7seg u_seg3 (.b(ascii[7:4]),   .h(seg3_raw));
  bcd7seg u_seg6 (.b(key_cnt[3:0]), .h(seg6));
  bcd7seg u_seg7 (.b(key_cnt[7:4]), .h(seg7));

  // 松开按键时低四位全灭；中间 seg5/seg4 固定熄灭用于视觉分隔
  assign seg0 = pressed ? seg0_raw : 8'hff;
  assign seg1 = pressed ? seg1_raw : 8'hff;
  assign seg2 = pressed ? seg2_raw : 8'hff;
  assign seg3 = pressed ? seg3_raw : 8'hff;
  assign seg4 = 8'hff;
  assign seg5 = 8'hff;
endmodule
