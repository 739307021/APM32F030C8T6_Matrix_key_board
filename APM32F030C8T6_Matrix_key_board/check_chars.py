import os

data = open('Inc/Font.h', 'rb').read()

chars = ['设', '置', '重', '语', '言', '使', '用', '确', '认', '选', '中', '自', '动', '锁', '定']
for c in chars:
    utf8_bytes = c.encode('utf-8')
    found = utf8_bytes in data
    print(f"{c} ({' '.join(f'{b:02X}' for b in utf8_bytes)}): {'FOUND' if found else 'NOT FOUND'}")
