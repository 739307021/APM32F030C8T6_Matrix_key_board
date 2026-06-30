import os

base = r'f:\hezhonghua\APM32F030C8T6_Matrix_key_board\APM32F030C8T6_Matrix_key_board'
files = ['Src/auto_lock_window.c', 'Src/lang_window.c', 'Src/QDTFT_demo.c', 'Src/matrix_gui.c']

for fname in files:
    fpath = os.path.join(base, fname)
    with open(fpath, 'rb') as f:
        data = f.read()
    # Check if file contains UTF-8 Chinese (3-byte sequences)
    has_utf8_cn = False
    i = 0
    while i < len(data) - 2:
        if data[i] >= 0xE0 and data[i] <= 0xEF:
            has_utf8_cn = True
            break
        i += 1
    print(f'{fname}: has UTF-8 Chinese = {has_utf8_cn}')
