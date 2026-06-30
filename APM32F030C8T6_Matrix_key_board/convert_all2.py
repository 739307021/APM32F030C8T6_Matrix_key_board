import os

base = r'f:\hezhonghua\APM32F030C8T6_Matrix_key_board\APM32F030C8T6_Matrix_key_board'
files = [
    'Src/auto_lock_window.c',
    'Src/lang_window.c', 
    'Src/matrix_gui.c',
    'Inc/Font.h',
]

# Convert remaining UTF-8 files to GBK
for fname in files:
    fpath = os.path.join(base, fname)
    with open(fpath, 'rb') as f:
        data = f.read()
    if len(data) == 0:
        print(f'{fname}: EMPTY - SKIP')
        continue
    # Check if already GBK
    is_utf8 = False
    for i in range(len(data) - 2):
        if data[i] >= 0xE0 and data[i] <= 0xEF and data[i+1] >= 0x80:
            is_utf8 = True
            break
    if is_utf8:
        try:
            text = data.decode('utf-8')
            with open(fpath, 'wb') as f:
                f.write(text.encode('gbk'))
            print(f'{fname}: UTF-8 -> GBK OK')
        except Exception as e:
            print(f'{fname}: CONVERT FAILED ({e})')
    else:
        print(f'{fname}: already GBK/ASCII')
