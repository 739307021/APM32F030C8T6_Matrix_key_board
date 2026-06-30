import os

font_path = 'Inc/Font.h'
with open(font_path, 'rb') as f:
    data = f.read()

# 找 "自" "锁" "定" "动" 的 UTF-8 编码
test_chars = {
    '自': b'\xe8\x87\xaa',
    '锁': b'\xe9\x94\x81',
    '定': b'\xe5\xae\x9a',
    '动': b'\xe5\x8a\xa8',
    '屏': b'\xe5\xb1\x8f',
    '幕': b'\xe5\xb9\x95',
    '关': b'\xe5\x85\xb3',
    '闭': b'\xe9\x97\xad',
}

for char, utf8 in test_chars.items():
    if utf8[:2] in data:
        print(f"{char} UTF-8({utf8.hex()}) - first 2 bytes FOUND")
    else:
        print(f"{char} UTF-8({utf8.hex()}) - NOT FOUND")
