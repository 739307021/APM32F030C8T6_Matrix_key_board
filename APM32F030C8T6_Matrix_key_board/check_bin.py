data = open('build/APM32F030C8T6_Matrix_key_board.bin', 'rb').read()

utf8_select = data.find(b'\xe9\x80\x89\xe4\xb8\xad')
gbk_select = data.find(b'\xd1\xa1\xd6\xd0')
utf8_jian = data.find(b'\xe7\xae')
gbk_jian = data.find(b'\xbc\xf2')

print(f"UTF-8 选中 in binary: {'FOUND at 0x%08X' % (utf8_select+0x08000000) if utf8_select>=0 else 'NOT FOUND'}")
print(f"GBK 选中 in binary: {'FOUND at 0x%08X' % (gbk_select+0x08000000) if gbk_select>=0 else 'NOT FOUND'}")
print(f"UTF-8 简(E7AE) in binary: {'FOUND' if utf8_jian>=0 else 'NOT FOUND'}")
print(f"GBK 简(BCF2) in binary: {'FOUND' if gbk_jian>=0 else 'NOT FOUND'}")

# Count occurrences of UTF-8 vs GBK patterns
utf8_count = 0
pos = 0
while True:
    pos = data.find(b'\xe7\xae', pos)
    if pos < 0:
        break
    utf8_count += 1
    pos += 1
print(f"UTF-8 E7AE occurrences: {utf8_count}")

gbk_count = 0
pos = 0
while True:
    pos = data.find(b'\xbc\xf2', pos)
    if pos < 0:
        break
    gbk_count += 1
    pos += 1
print(f"GBK BCF2 occurrences: {gbk_count}")
