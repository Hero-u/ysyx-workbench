module alu (
  input  [3:0] a,
  input  [3:0] b,
  input  [2:0] op,
  output [3:0] result,
  output       carry,//overflow 表示“有符号溢出
  output       overflow,
  output       zero
);
  // 1. 统一加减法器：减法(001)、有符号比较(110)、判等(111) 都复用作 A - B = A + (~B) + 1
  wire is_sub    = (op == 3'b001) | (op == 3'b110) | (op == 3'b111);
  wire is_addsub = (op == 3'b000) | (op == 3'b001);

  wire [3:0] b_xor   = {4{is_sub}} ^ b;//is_sub决定要不要把 b 取反
  wire [4:0] sum_ext = {1'b0, a} + {1'b0, b_xor} + {4'b0, is_sub};//结果拓展成5位
  wire [3:0] add_res = sum_ext[3:0];
  wire       add_carry   = sum_ext[4];

  // 有符号溢出：
  // 1、两个输入同号吗？ 0 == 0，成立。
  // 2、结果和第一个输入变号了吗？ 1 != 0，也成立
  wire add_overflow = (a[3] == b_xor[3]) & (add_res[3] != a[3]);

  // 2. 用减法结果实现有符号比较 (A < B) 与判等 (A == B)
  wire less_signed = add_res[3] ^ add_overflow;
  wire is_equal    = ~(|add_res);
  // |x 是“缩位或”：x 的 8 位中只要有任意一位为 1，结果就是 1

  // 3. 逻辑运算
  wire [3:0] not_res = ~a;
  wire [3:0] and_res = a & b;
  wire [3:0] or_res  = a | b;
  wire [3:0] xor_res = a ^ b;

  // 4. 用 MuxKeyWithDefault 根据 op[2:0] 选出 4 位结果
  MuxKeyWithDefault #(8, 3, 4) u_alu_mux (
    .out        (result),
    .key        (op),
    .default_out(4'b0000),
    .lut        ({
      3'b000, add_res,
      3'b001, add_res,
      3'b010, not_res,
      3'b011, and_res,
      3'b100, or_res,
      3'b101, xor_res,
      3'b110, {3'b000, less_signed},
      3'b111, {3'b000, is_equal}
    })
  );

  // 5. 标志位：carry/overflow 仅在加减法时有效，zero 始终反映 result 是否为 0
  assign carry    = is_addsub & add_carry;
  assign overflow = is_addsub & add_overflow;
  assign zero     = ~(|result);
endmodule
