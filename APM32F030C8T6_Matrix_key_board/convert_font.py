import os

# Convert Font.h from UTF-8 to GBK
font_path = r'f:\hezhonghua\APM32F030C8T6_Matrix_key_board\APM32F030C8T6_Matrix_key_board\Inc\Font.h'
with open(font_path, 'rb') as f:
    data = f.read()
text = data.decode('utf-8')
with open(font_path, 'wb') as f:
    f.write(text.encode('gbk'))
print('Font.h converted from UTF-8 to GBK')

# Verify
with open(font_path, 'rb') as f:
    data2 = f.read()
idx = data2.find(b'hz16')
print(f'hz16 found at offset {idx}')
# Check a few chinese char indices
for off in [idx+20, idx+56, idx+92]:
    chunk = data2[off:off+20]
    print(f'  @{off}: {" ".join(f"{b:02X}" for b in chunk)}')
