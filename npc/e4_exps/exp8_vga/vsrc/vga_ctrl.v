// 640x480@60Hz VGA 时序控制器（总扫描区域 800 x 525）
module vga_ctrl (
  input         pclk,
  input         reset,
  input  [23:0] vga_data,
  output [9:0]  h_addr,
  output [9:0]  v_addr,
  output        hsync,
  output        vsync,
  output        valid,
  output [7:0]  vga_r,
  output [7:0]  vga_g,
  output [7:0]  vga_b
);
  localparam [9:0] H_FRONTPORCH = 10'd96;
  localparam [9:0] H_ACTIVE     = 10'd144;
  localparam [9:0] H_BACKPORCH  = 10'd784;
  localparam [9:0] H_TOTAL      = 10'd800;

  localparam [9:0] V_FRONTPORCH = 10'd2;
  localparam [9:0] V_ACTIVE     = 10'd35;
  localparam [9:0] V_BACKPORCH  = 10'd515;
  localparam [9:0] V_TOTAL      = 10'd525;

  wire [9:0] x_cnt;
  wire [9:0] y_cnt;
  wire       x_end  = (x_cnt == H_TOTAL);
  wire       y_end  = (y_cnt == V_TOTAL);
  wire [9:0] x_next = x_end ? 10'd1 : (x_cnt + 10'd1);
  wire [9:0] y_next = y_end ? 10'd1 : (y_cnt + 10'd1);

  // 水平像素计数器（1 ~ 800），每拍加 1
  Reg #(10, 10'd1) u_x_cnt (
    .clk (pclk),
    .rst (reset),
    .din (x_next),
    .dout(x_cnt),
    .wen (1'b1)
  );

  // 垂直行计数器（1 ~ 525），每扫完一整行（x_end == 1）加 1
  Reg #(10, 10'd1) u_y_cnt (
    .clk (pclk),
    .rst (reset),
    .din (y_next),
    .dout(y_cnt),
    .wen (x_end)
  );

  // 行场同步信号（同步脉冲段为低电平 0）
  assign hsync = (x_cnt > H_FRONTPORCH);
  assign vsync = (y_cnt > V_FRONTPORCH);

  // 有效显示区消隐信号
  wire h_valid = (x_cnt > H_ACTIVE) & (x_cnt <= H_BACKPORCH);
  wire v_valid = (y_cnt > V_ACTIVE) & (y_cnt <= V_BACKPORCH);
  assign valid = h_valid & v_valid;

  // 当前扫描到的有效像素坐标（h_addr: 0~639, v_addr: 0~479）
  assign h_addr = h_valid ? (x_cnt - 10'd145) : 10'd0;
  assign v_addr = v_valid ? (y_cnt - 10'd36)  : 10'd0;

  // 输出 24-bit RGB888（消隐区输出全黑）
  assign {vga_r, vga_g, vga_b} = valid ? vga_data : 24'h000000;
endmodule
