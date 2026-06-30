import os

base = '.'
files = ['Src/strings.c', 'Inc/Font.h']

for f in files:
    path = os.path.join(base, f)
    data = open(path, 'rb').read()
    
    # Check if valid UTF-8
    try:
        text = data.decode('utf-8')
        print(f"{f}: valid UTF-8")
        
        # Find Chinese chars
        if 'strings.c' in f:
            # Check "选中"
            idx = data.find('选中'.encode('utf-8'))
            if idx >= 0:
                print(f"  '选中' at offset {idx}: {' '.join(f'{b:02X}' for b in data[idx:idx+20])}")
        elif 'Font.h' in f:
            # Check "简"
            idx = data.find('简'.encode('utf-8'))
            if idx >= 0:
                print(f"  '简' at offset {idx}: {' '.join(f'{b:02X}' for b in data[idx:idx+12])}")
    except:
        print(f"{f}: NOT valid UTF-8")
