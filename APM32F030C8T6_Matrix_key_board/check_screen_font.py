import os

font_path = 'Inc/Font.h'
with open(font_path, 'rb') as f:
    data = f.read()

# 屏幕关闭 的 GBK 编码
chars = {
    '屏': 'C6C1',
    '幕': 'C4BB',
    '关': 'B9D8',
    '闭': 'B1D5',
}

for char, gbk_hex in chars.items():
    gbk_bytes = bytes.fromhex(gbk_hex)
    if gbk_bytes in data:
        print(f"{char} (GBK {gbk_hex}) - FOUND in Font.h")
    else:
        print(f"{char} (GBK {gbk_hex}) - NOT FOUND in Font.h!")
