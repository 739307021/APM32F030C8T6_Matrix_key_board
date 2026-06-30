import os

font_path = 'Inc/Font.h'
with open(font_path, 'rb') as f:
    data = f.read()

# 查找所有可能的替代字
test_chars = {
    '关': 'B9D8', '闭': 'B1D5', '屏': 'C6C1', '幕': 'C4BB',
    '熄': 'CFA8', '灭': 'C3F0', '暗': 'B0B5', '黑': 'BADA',
    '休': 'D0DD', '眠': 'C3DF', '待': 'B4FD', '停': 'CDA3',
    '锁': 'CBF8', '定': 'B6A8', '自': 'D7D4', '动': 'B6AF',
    '背': 'B1B3', '光': 'B9E2',
}

for char, gbk_hex in test_chars.items():
    gbk_bytes = bytes.fromhex(gbk_hex)
    if gbk_bytes in data:
        print(f"{char} (GBK {gbk_hex}) - FOUND")
    else:
        print(f"{char} (GBK {gbk_hex}) - NOT FOUND")
