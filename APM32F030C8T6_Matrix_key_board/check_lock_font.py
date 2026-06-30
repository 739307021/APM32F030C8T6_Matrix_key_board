import sys
sys.path.insert(0, r'f:\hezhonghua\APM32F030C8T6_Matrix_key_board\APM32F030C8T6_Matrix_key_board')

# Read Font.h to get available chars
with open(r'f:\hezhonghua\APM32F030C8T6_Matrix_key_board\APM32F030C8T6_Matrix_key_board\Inc\Font.h', 'r', encoding='utf-8', errors='replace') as f:
    content = f.read()

# Find all hz16 entries
import re
# The format is like: "简", ... {0xBDA2,0xBCC2, ...}
chars_in_font = []
for line in content.split('\n'):
    if '"' in line and '{' in line:
        # Extract the Chinese char from the string
        m = re.search(r'"([^"]*)"', line)
        if m:
            s = m.group(1)
            if s:
                # Get first char
                c = s[0]
                if ord(c) > 127:
                    chars_in_font.append(c)

print(f"Total Chinese chars in font: {len(chars_in_font)}")
print("Chars:", ''.join(chars_in_font))

# Check auto-lock Chinese texts
cn_texts = ["30秒", "1分钟", "2分钟", "3分钟", "4分钟", "5分钟", "永不"]
for text in cn_texts:
    missing = [c for c in text if c not in chars_in_font and ord(c) > 127]
    if missing:
        print(f"  '{text}' - MISSING chars: {missing}")
    else:
        print(f"  '{text}' - all chars OK")
