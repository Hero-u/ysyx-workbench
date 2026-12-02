module encode83 (
    input  [7:0] x,
    input        en,
    output [2:0] y,
    output       valid
);
// |x 是“缩位或”：x 的 8 位中只要有任意一位为 1，结果就是 1
assign valid = en & (|x);

// 高位优先：从 x[7] 依次往低位判断，en=0 时输出 0
assign y = (!en) ? 3'd0 :
    x[7]  ? 3'd7 :
    x[6]  ? 3'd6 :
    x[5]  ? 3'd5 :
    x[4]  ? 3'd4 :
    x[3]  ? 3'd3 :
    x[2]  ? 3'd2 :
    x[1]  ? 3'd1 :
            3'd0;
endmodule
//硬件上这条三目链就是一串级联的 2 选 1 选择器，x[7] 离输出最近、优先级最高
