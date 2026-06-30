import os

# Files that may contain Chinese characters
files_to_convert = [
    'Src/strings.c',
    'Src/lang_window.c',
    'Src/auto_lock_window.c',
    'Src/matrix_gui.c',
    'Inc/Font.h',
    'Src/QDTFT_demo.c',
]

base = '.'

for f in files_to_convert:
    path = os.path.join(base, f)
    if not os.path.exists(path):
        print(f"SKIP (not found): {path}")
        continue
    data = open(path, 'rb').read()
    try:
        # Try to decode as GBK, then encode as UTF-8
        text = data.decode('gbk')
        open(path, 'wb').write(text.encode('utf-8'))
        print(f"OK (GBK->UTF-8): {path}")
    except Exception as e:
        try:
            # Already UTF-8? Verify by trying to decode
            text = data.decode('utf-8')
            print(f"SKIP (already UTF-8): {path}")
        except:
            print(f"FAIL: {path} - {e}")

print("\nDone!")
