import os

# Convert all files with Chinese to GBK encoding
files = [
    'Src/strings.c',
    'Src/lang_window.c',
    'Src/auto_lock_window.c',
    'Src/matrix_gui.c',
    'Inc/Font.h',
    'Src/QDTFT_demo.c',
]

for f in files:
    path = f
    if not os.path.exists(path):
        print(f"SKIP: {path} not found")
        continue
    data = open(path, 'rb').read()
    try:
        text = data.decode('utf-8')
        open(path, 'wb').write(text.encode('gbk'))
        print(f"OK (UTF-8->GBK): {path}")
    except Exception as e:
        print(f"FAIL: {path} - {e}")

print("\nDone! Now all files are GBK encoded.")

# Verify key characters
font = open('Inc/Font.h', 'rb').read()
for c in ['设', '置', '语', '言', '使', '体', '请']:
    gbk = c.encode('gbk')
    if gbk in font:
        idx = font.find(gbk)
        print(f"  '{c}' GBK={gbk.hex().upper()} FOUND in Font.h")
    else:
        print(f"  '{c}' GBK={gbk.hex().upper()} NOT FOUND in Font.h")

strings = open('Src/strings.c', 'rb').read()
for s in ['设置IP', '语言', '欢迎使用']:
    gbk = s.encode('gbk')
    if gbk in strings:
        print(f"  '{s}' GBK={gbk.hex().upper()} FOUND in strings.c")
    else:
        print(f"  '{s}' GBK={gbk.hex().upper()} NOT FOUND in strings.c")
