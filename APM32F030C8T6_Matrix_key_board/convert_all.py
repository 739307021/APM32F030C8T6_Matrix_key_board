import os

base = r'f:\hezhonghua\APM32F030C8T6_Matrix_key_board\APM32F030C8T6_Matrix_key_board'
files = [
    'Src/auto_lock_window.c',
    'Src/lang_window.c', 
    'Src/QDTFT_demo.c',
    'Src/matrix_gui.c',
    'Inc/Font.h',
]

for fname in files:
    fpath = os.path.join(base, fname)
    with open(fpath, 'rb') as f:
        data = f.read()
    try:
        text = data.decode('utf-8')
        with open(fpath, 'wb') as f:
            f.write(text.encode('gbk'))
        print(f'{fname}: UTF-8 -> GBK OK')
    except Exception as e:
        print(f'{fname}: SKIP ({e})')
