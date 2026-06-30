import struct

# Read binary
data = open('build/APM32F030C8T6_Matrix_key_board.bin', 'rb').read()

# Read strings.c to see what it contains now
strings_data = open('Src/strings.c', 'rb').read()

# Read Font.h hz16 section
font_data = open('Inc/Font.h', 'rb').read()

# Find the hz16 array in Font.h
hz16_idx = font_data.find(b'hz16[]')
print(f"Font.h hz16[] at offset {hz16_idx}")

# Show first few hz16 entries from Font.h source
# Look for the first Chinese char pattern
# GBK: "简" = BC F2,  UTF-8: "简" = E7 AE 80
# Find a Chinese char in hz16 section
chunk = font_data[hz16_idx+10:hz16_idx+200]
# Find first quote
quote_idx = chunk.find(b'"')
if quote_idx >= 0:
    char_start = quote_idx + 1
    # Show first 30 bytes after quote
    print("Font.h hz16[] first entry bytes:")
    for i in range(30):
        if char_start + i < len(chunk):
            print(f"{chunk[char_start+i]:02X} ", end="")
    print()

# Now check what's in strings.c Chinese section
print("\nstrings.c Chinese section bytes (GBK area):")
# Find "选中" pattern - GBK D1 A1 D6 D0, UTF-8 E9 80 89 E4 B8 AD
ch = strings_data.find(b'\xd1\xa1')  # GBK "选"
if ch >= 0:
    print(f"Found GBK '选' at offset {ch}")
    for i in range(ch, min(ch+40, len(strings_data))):
        print(f"{strings_data[i]:02X} ", end="")
    print()
else:
    ch = strings_data.find(b'\xe9\x80\x89')  # UTF-8 "选"
    if ch >= 0:
        print(f"Found UTF-8 '选' at offset {ch}")
        for i in range(ch, min(ch+40, len(strings_data))):
            print(f"{strings_data[i]:02X} ", end="")
        print()
    else:
        print("No Chinese found in strings.c!")

# Now check binary for the same patterns
print("\n\nBinary analysis:")
# Find GBK "选中" (D1 A1 D6 D0)
gbk_select = data.find(b'\xd1\xa1\xd6\xd0')
print(f"GBK '选中' in binary at offset: {gbk_select if gbk_select >= 0 else 'NOT FOUND'}")

# Find UTF-8 "选中" (E9 80 89 E4 B8 AD)
utf8_select = data.find(b'\xe9\x80\x89\xe4\xb8\xad')
print(f"UTF-8 '选中' in binary at offset: {utf8_select if utf8_select >= 0 else 'NOT FOUND'}")

# Find hz16 Index pattern - search for common Chinese GBK/UTF-8 first bytes
# "简" GBK=BCF2, UTF-8=E7AE80
print(f"\nGBK '简'(BCF2) in binary: {'FOUND' if data.find(b'\xbc\xf2') >= 0 else 'NOT FOUND'}")
print(f"UTF-8 '简'(E7AE80) in binary: {'FOUND' if data.find(b'\xe7\xae\x80') >= 0 else 'NOT FOUND'}")

# Search for E7 AE pattern (first 2 bytes of UTF-8 "简") near hz16 area
# hz16 is typically in .rodata at 0x08006xxx area
# In bin file, offset = flash_addr - 0x08000000
# Search around 0x6000 area for hz16 data
print("\nSearching for hz16 index patterns in binary...")
for pattern_name, pattern in [("GBK 简 BC F2", b'\xbc\xf2'), ("UTF-8 简 E7 AE", b'\xe7\xae')]:
    found = []
    pos = 0
    while True:
        pos = data.find(pattern, pos)
        if pos < 0 or len(found) >= 5:
            break
        found.append(pos)
        pos += 1
    print(f"  {pattern_name}: found {len(found)} occurrences, first at {found[0] if found else 'N/A'}")
