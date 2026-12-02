#!/usr/bin/env python3
"""将任意常见图片（PNG/JPG/BMP 等）转换为实验八 VGA 显存格式（640x512, 24-bit RGB888, 按列排列）。

用法示例：
  python3 npc/e4_exps/exp8_vga/scripts/img2hex.py my_photo.png
  python3 npc/e4_exps/exp8_vga/scripts/img2hex.py my_photo.jpg --stretch
  python3 npc/e4_exps/exp8_vga/scripts/img2hex.py my_photo.png -o npc/e4_exps/exp8_vga/resource/picture.hex
"""

import argparse
from pathlib import Path
from PIL import Image

WIDTH = 640
HEIGHT = 480
STRIDE_Y = 512  # 显存按 {h_addr[9:0], v_addr[8:0]} 寻址，每列对齐到 512 行


def convert(input_path: Path, output_path: Path, stretch: bool) -> None:
    img = Image.open(input_path).convert("RGB")
    resample = getattr(Image, "Resampling", Image).LANCZOS

    if stretch:
        canvas = img.resize((WIDTH, HEIGHT), resample)
    else:
        # 保持原图宽高比居中缩放，多余边缘填充黑色
        canvas = Image.new("RGB", (WIDTH, HEIGHT), (0, 0, 0))
        scale = min(WIDTH / img.width, HEIGHT / img.height)
        new_w = max(1, int(round(img.width * scale)))
        new_h = max(1, int(round(img.height * scale)))
        resized = img.resize((new_w, new_h), resample)
        canvas.paste(resized, ((WIDTH - new_w) // 2, (HEIGHT - new_h) // 2))

    pixels = canvas.load()
    output_path.parent.mkdir(parents=True, exist_ok=True)
    with output_path.open("w", encoding="utf-8") as f:
        f.write("@000000\n")
        for x in range(WIDTH):
            for y in range(STRIDE_Y):
                if y < HEIGHT:
                    r, g, b = pixels[x, y]
                    f.write(f"{r:02X}{g:02X}{b:02X}\n")
                else:
                    f.write("000000\n")

    print(f"转换完成: {input_path} -> {output_path} ({WIDTH}x{HEIGHT}, 共 {WIDTH * STRIDE_Y} 字)")


def main() -> None:
    default_out = Path(__file__).resolve().parent.parent / "resource" / "picture.hex"
    parser = argparse.ArgumentParser(description="将图片转换为 NVBoard VGA 640x512 24-bit hex 显存文件")
    parser.add_argument("input", type=Path, help="输入图片路径（png/jpg/bmp 等）")
    parser.add_argument("-o", "--output", type=Path, default=default_out, help=f"输出 hex 路径（默认：{default_out}）")
    parser.add_argument("--stretch", action="store_true", help="直接拉伸填满 640x480（默认等比缩放居中留黑边）")
    args = parser.parse_args()
    convert(args.input, args.output, args.stretch)


if __name__ == "__main__":
    main()
