// 24-bit 真彩色静态显存：按列组织（640 列 x 512 行 = 327680 像素）
// 地址格式：{h_addr[9:0], v_addr[8:0]}，通过 $readmemh 加载 picture.hex
module vmem (
  input  [9:0]  h_addr,
  input  [9:0]  v_addr,
  output [23:0] vga_data
);
  reg [23:0] vga_mem [524287:0];

  initial begin
    // 注意：make -C npc EXP=exp8_vga run 时工作目录在 npc/
    $readmemh("e4_exps/exp8_vga/resource/picture.hex", vga_mem);
  end

  wire in_screen = (h_addr < 10'd640) & (v_addr < 10'd480);
  assign vga_data = in_screen ? vga_mem[{h_addr, v_addr[8:0]}] : 24'h000000;
endmodule
