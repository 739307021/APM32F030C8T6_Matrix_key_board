data = open('Src/strings.c', 'rb').read()

# Show all Chinese strings
strings_zh = ['选中', '设置IP', '重置', '语言', '自动锁定', '欢迎使用']
for s in strings_zh:
    utf8 = s.encode('utf-8')
    idx = data.find(utf8)
    if idx >= 0:
        end_idx = data.find(b'"', idx + len(utf8))
        chunk = data[idx:end_idx]
        hex_str = ' '.join(f'{b:02X}' for b in chunk)
        print(f"'{s}' at {idx}: {hex_str}")
    else:
        print(f"'{s}': NOT FOUND")

print()
print(f"Strings.c encoding check:")
# Check first few bytes for BOM
print(f"First 4 bytes: {' '.join(f'{b:02X}' for b in data[:4])}")
