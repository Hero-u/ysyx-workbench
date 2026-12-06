// IFU (Instruction Fetch Unit)：维护 32 位 PC 寄存器（E6 复位初值 0x80000000），通过 DPI-C 取指
module ifu (
  input             clk,
  input             rst,
  input      [31:0] next_pc,
  output     [31:0] pc,
  output reg [31:0] inst
);
  import "DPI-C" function int pmem_read(input int raddr);

  Reg #(
    .WIDTH     (32),
    .RESET_VAL (32'h80000000)
  ) u_pc (
    .clk  (clk),
    .rst  (rst),
    .din  (next_pc),
    .dout (pc),
    .wen  (1'b1)
  );

  // 复位期间输出 NOP (addi x0, x0, 0)，避免复位态误触发访存或 ebreak
  always @(*) begin
    if (rst) begin
      inst = 32'h00000013;
    end else begin
      inst = pmem_read(pc);
    end
  end
endmodule
