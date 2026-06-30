data = open('build/APM32F030C8T6_Matrix_key_board.bin', 'rb').read()

# Find "设置IP" UTF-8 bytes
pattern = '设置IP'.encode('utf-8')
idx = data.find(pattern)
if idx >= 0:
    flash_addr = idx + 0x08000000
    print(f"'设置IP' at flash 0x{flash_addr:08X}")
    print(f"Bytes: {' '.join(f'{b:02X}' for b in data[idx:idx+20])}")
else:
    print("'设置IP' NOT FOUND in binary!")

# Also check if "设" appears with wrong context
she = '设'.encode('utf-8')  # E8 AE BE
count = 0
pos = 0
while True:
    pos = data.find(she, pos)
    if pos < 0:
        break
    flash_addr = pos + 0x08000000
    print(f"  '设' at 0x{flash_addr:08X}: {' '.join(f'{b:02X}' for b in data[pos:pos+6])}")
    count += 1
    pos += 1
    if count >= 5:
        break

# Check "使" appearances
shi = '使'.encode('utf-8')  # E4 BD BF
pos = 0
while True:
    pos = data.find(shi, pos)
    if pos < 0:
        break
    flash_addr = pos + 0x08000000
    print(f"  '使' at 0x{flash_addr:08X}: {' '.join(f'{b:02X}' for b in data[pos:pos+6])}")
    pos += 1
