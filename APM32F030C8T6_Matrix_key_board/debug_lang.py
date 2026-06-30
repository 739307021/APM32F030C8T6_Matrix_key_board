import os

base = r'f:\hezhonghua\APM32F030C8T6_Matrix_key_board\APM32F030C8T6_Matrix_key_board'
with open(os.path.join(base, 'Src/lang_window.c'), 'rb') as f:
    data = f.read()
print(f'Size: {len(data)} bytes')
print(' '.join(f'{b:02X}' for b in data[:100]))
