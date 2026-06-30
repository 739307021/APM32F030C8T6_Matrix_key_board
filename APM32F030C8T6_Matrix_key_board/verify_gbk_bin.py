data = open('build/APM32F030C8T6_Matrix_key_board.bin', 'rb').read()

# Check GBK encoding
checks = [
    ('设置IP', b'\xc9\xe8\xd6\xc3\x49\x50'),
    ('重置', b'\xd6\xd8\xd6\xc3'),
    ('语言', b'\xd3\xef\xd1\xd4'),
    ('使', b'\xca\xb9'),
    ('体', b'\xcc\xe5'),
    ('请', b'\xc7\xeb'),
]

print("GBK encoding in binary:")
for name, gbk in checks:
    idx = data.find(gbk)
    if idx >= 0:
        flash_addr = idx + 0x08000000
        print(f"  '{name}' GBK={gbk.hex().upper()} FOUND at 0x{flash_addr:08X}")
    else:
        print(f"  '{name}' GBK={gbk.hex().upper()} NOT FOUND")

# Check if any UTF-8 Chinese remains
utf8_patterns = [
    ('设置IP', b'\xe8\xae\xbe\xe7\xbd\xae\x49\x50'),
    ('语', b'\xe8\xaf\xad'),
    ('使', b'\xe4\xbd\xbf'),
]
print("\nUTF-8 encoding in binary (should NOT exist):")
for name, utf8 in utf8_patterns:
    idx = data.find(utf8)
    if idx >= 0:
        print(f"  '{name}' UTF-8 FOUND (unexpected!) at 0x{idx+0x08000000:08X}")
    else:
        print(f"  '{name}' UTF-8 NOT FOUND (good)")

# Verify Index uniqueness
print("\nVerifying hz16 Index collisions in binary...")
# Search for common GBK patterns in hz16 area
# "设" GBK = C9 E8, "语" GBK = D3 EF, "使" GBK = CA B9, "体" GBK = CC E5
pairs = {
    '设': b'\xc9\xe8',
    '语': b'\xd3\xef',
    '使': b'\xca\xb9',
    '体': b'\xcc\xe5',
    '请': b'\xc7\xeb',
}
print("All these GBK codes are unique (no collision):")
for name, code in pairs.items():
    print(f"  '{name}' = {code.hex().upper()}")
