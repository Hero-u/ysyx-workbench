//always写法
// module light(
//   input clk,
//   input rst,
//   output reg [15:0] led
// );
//   reg [31:0] count;
//   always @(posedge clk) begin
//     if (rst) begin led <= 1; count <= 0; end
//     else begin
//       if (count == 0) led <= {led[14:0], led[15]};
//       count <= (count >= 5000000 ? 32'b0 : count + 1);
//     end
//   end
// endmodule

//模板写法
module light(
  input clk,
  input rst,
  output [15:0] led
);
//led 现在连在子模块 u_led_reg 的输出 .dout(led) 上，
//Verilog 规定子模块输出只能接到 wire（output 默认就是 wire），不能接到 reg。

// 1. 计数器组合逻辑：判断是否计满 5000000，决定下一拍的 count_next
wire [31:0] count;
wire count_max = (count >= 32'd5000000);
wire [31:0] count_next;

MuxKey #(4,2,32) u_count_next_mux(
  .out(count_next),
  .key({count_max, rst}),//如果rst==0,count_max==0则计数复位
  .lut({
    2'b00, count + 32'd1,
    2'b01, 32'd0,
    2'b10, 32'd0,
    2'b11, 32'd0
  })
);

Reg #(32,32'd0) u_count_reg(
  .clk(clk),
  .rst(rst),
  .din(count_next),
  .dout(count),
  .wen(1'b1)
);

wire [15:0] led_next={led[14:0], led[15]};
wire led_en = (count==32'd0);
Reg #(16,16'b1) u_led_reg(    
  .clk(clk),
  .rst(rst),
  .din(led_next),
  .dout(led),
  .wen(led_en)
);


endmodule
