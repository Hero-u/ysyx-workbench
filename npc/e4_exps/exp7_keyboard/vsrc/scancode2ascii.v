// PS/2 扫描码 (AT Set-2) -> ASCII 码查找表（覆盖小写字母 a-z 与数字 0-9）
module scancode2ascii (
  input  [7:0] scancode,
  output [7:0] ascii
);
  MuxKeyWithDefault #(36, 8, 8) u_ascii_rom (
    .out        (ascii),
    .key        (scancode),
    .default_out(8'h00),
    .lut        ({
      // 字母 a - z
      8'h1C, 8'h61, // a
      8'h32, 8'h62, // b
      8'h21, 8'h63, // c
      8'h23, 8'h64, // d
      8'h24, 8'h65, // e
      8'h2B, 8'h66, // f
      8'h34, 8'h67, // g
      8'h33, 8'h68, // h
      8'h43, 8'h69, // i
      8'h3B, 8'h6A, // j
      8'h42, 8'h6B, // k
      8'h4B, 8'h6C, // l
      8'h3A, 8'h6D, // m
      8'h31, 8'h6E, // n
      8'h44, 8'h6F, // o
      8'h4D, 8'h70, // p
      8'h15, 8'h71, // q
      8'h2D, 8'h72, // r
      8'h1B, 8'h73, // s
      8'h2C, 8'h74, // t
      8'h3C, 8'h75, // u
      8'h2A, 8'h76, // v
      8'h1D, 8'h77, // w
      8'h22, 8'h78, // x
      8'h35, 8'h79, // y
      8'h1A, 8'h7A, // z
      // 数字 0 - 9
      8'h45, 8'h30, // 0
      8'h16, 8'h31, // 1
      8'h1E, 8'h32, // 2
      8'h26, 8'h33, // 3
      8'h25, 8'h34, // 4
      8'h2E, 8'h35, // 5
      8'h36, 8'h36, // 6
      8'h3D, 8'h37, // 7
      8'h3E, 8'h38, // 8
      8'h46, 8'h39  // 9
    })
  );
endmodule
