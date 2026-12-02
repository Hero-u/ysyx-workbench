// PS/2 键盘物理层串转并接收器
// 帧格式(11 bit)：bit0 起始位(0) + bit[8:1] 8位扫描码(低位先传) + bit9 奇校验位 + bit10 停止位(1)
module ps2_keyboard (
  input            clk,
  input            rst,
  input            ps2_clk,
  input            ps2_data,
  output reg [7:0] data,
  output reg       data_valid
);
  reg [9:0] buffer;
  reg [3:0] count;
  reg [2:0] ps2_clk_sync;

  // 3 拍同步链：复位期间也持续采样 ps2_clk，避免复位释放后因初始电平(NVBoard 为 0)产生假下降沿导致错位
  always @(posedge clk) begin
    ps2_clk_sync <= {ps2_clk_sync[1:0], ps2_clk};
  end

  wire sampling = ps2_clk_sync[2] & (~ps2_clk_sync[1]);

  always @(posedge clk) begin
    if (rst) begin
      count      <= 4'd0;
      buffer     <= 10'd0;
      data       <= 8'd0;
      data_valid <= 1'b0;
    end else begin
      data_valid <= 1'b0; // 默认拉低，仅在完整收到 1 字节且校验正确时产生单周期高脉冲
      if (sampling) begin
        if (count == 4'd10) begin
          if ((buffer[0] == 1'b0) && // 起始位为 0
              (ps2_data  == 1'b1) && // 停止位为 1
              (^buffer[9:1])) begin  // 奇校验（8 位数据 + 1 位校验的异或为 1）
            data       <= buffer[8:1];
            data_valid <= 1'b1;
          end
          count <= 4'd0;
        end else begin
          buffer[count] <= ps2_data;
          count         <= count + 4'd1;
        end
      end
    end
  end
endmodule
