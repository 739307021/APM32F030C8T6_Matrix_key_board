import os

# Check Font.h hz16 GBK encoding
font_path = r'f:\hezhonghua\APM32F030C8T6_Matrix_key_board\APM32F030C8T6_Matrix_key_board\Inc\Font.h'
with open(font_path, 'rb') as f:
    data = f.read()

# Find hz16 array
idx = data.find(b'hz16[]')
print(f'hz16[] found at offset {idx}')

# The first entry after hz16[] should be "简"
# In GBK, 简 = BC F2
gbk_jian = data.find(b'\xBC\xF2')
print(f'GBK BC F2 (简) found at offset {gbk_jian}')

# Show bytes around it
chunk = data[gbk_jian-4:gbk_jian+16]
print(f'Context: {" ".join(f"{b:02X}" for b in chunk)}')

# Also check strings.c
strings_path = r'f:\hezhonghua\APM32F030C8T6_Matrix_key_board\APM32F030C8T6_Matrix_key_board\Src\strings.c'
with open(strings_path, 'rb') as f:
    sdata = f.read()
gbk_xuan = sdata.find(b'\xD1\xA1')
print(f'\nstrings.c GBK D1 A1 (选) found at offset {gbk_xuan}')
chunk2 = sdata[gbk_xuan:gbk_xuan+20]
print(f'Context: {" ".join(f"{b:02X}" for b in chunk2)}')
