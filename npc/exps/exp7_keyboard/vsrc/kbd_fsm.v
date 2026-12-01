// 按键通码/断码三状态机 + 按键次数统计（按住不放只计 1 次）
module kbd_fsm (
  input        clk,
  input        rst,
  input  [7:0] data,
  input        data_valid,
  output       pressed,
  output [7:0] cur_key,
  output [7:0] key_cnt
);
  localparam [1:0] S_IDLE    = 2'd0; // 空闲（无按键按下，低 4 位数码管全灭）
  localparam [1:0] S_PRESSED = 2'd1; // 按键按住中（显示扫描码与 ASCII）
  localparam [1:0] S_BREAK   = 2'd2; // 已收到断码前缀 0xF0，等待吸收紧随的松开键码

  wire [1:0] state;
  wire [1:0] next_state;

  wire is_break  = (data == 8'hF0);
  wire is_ext    = (data == 8'hE0); // 忽略扩展键前缀 0xE0
  wire is_normal = data_valid & (~is_break) & (~is_ext);

  // 状态转移逻辑（仅在 data_valid 为 1 时更新状态寄存器）
  wire [1:0] idle_next    = is_normal ? S_PRESSED : (is_break ? S_BREAK : S_IDLE);
  wire [1:0] pressed_next = is_break  ? S_BREAK   : S_PRESSED;
  wire [1:0] break_next   = is_ext    ? S_BREAK   : S_IDLE;

  MuxKeyWithDefault #(3, 2, 2) u_state_mux (
    .out        (next_state),
    .key        (state),
    .default_out(S_IDLE),
    .lut        ({
      S_IDLE,    idle_next,
      S_PRESSED, pressed_next,
      S_BREAK,   break_next
    })
  );

  Reg #(2, S_IDLE) u_state (
    .clk (clk),
    .rst (rst),
    .din (next_state),
    .dout(state),
    .wen (data_valid)
  );

  // 仅在 S_IDLE -> S_PRESSED 时锁存当前键码并累加次数（按住重复发通码不会重复计数）
  wire new_press = (state == S_IDLE) & is_normal;

  Reg #(8, 8'h00) u_cur_key (
    .clk (clk),
    .rst (rst),
    .din (data),
    .dout(cur_key),
    .wen (new_press)
  );

  Reg #(8, 8'h00) u_key_cnt (
    .clk (clk),
    .rst (rst),
    .din (key_cnt + 8'd1),
    .dout(key_cnt),
    .wen (new_press)
  );

  assign pressed = (state == S_PRESSED);
endmodule
