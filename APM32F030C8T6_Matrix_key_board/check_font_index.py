data = open('Inc/Font.h', 'rb').read()

# Find hz16 section
hz16_start = data.find(b'hz16[]')
print(f"hz16[] at offset {hz16_start}")

# Show all Index values (first 2 bytes of each Chinese char in hz16)
# Each entry starts with a string literal like "X",
# We need to find all 2-byte sequences that come from truncated UTF-8
section = data[hz16_start+10:]  # skip "hz16[] = {"

# Find all quoted strings (Index values)
import re
# Simple approach: find pattern "XX", where XX is Chinese char
# In UTF-8 encoded file, these are 3-byte sequences
# After compilation, Index[2] = first 2 bytes of UTF-8 encoding

entries = []
pos = 0
while True:
    # Find opening quote
    q = section.find(b'"', pos)
    if q < 0:
        break
    # Find closing quote
    q2 = section.find(b'"', q + 1)
    if q2 < 0:
        break
    char_bytes = section[q+1:q2]
    if len(char_bytes) >= 2:
        try:
            char = char_bytes.decode('utf-8')
            index_hex = f'{char_bytes[0]:02X} {char_bytes[1]:02X}'
            entries.append((char, index_hex, char_bytes))
        except:
            pass
    pos = q2 + 1

print(f"\nTotal {len(entries)} hz16 entries:")
for i, (ch, hex_str, raw) in enumerate(entries):
    print(f"  [{i:2d}] '{ch}' Index={{0x{hex_str}}}")

# Now check if "语" (E8 AF AD) and "使" (E4 BD BF) Index match
print("\n--- Check specific chars ---")
yu_utf8 = '语'.encode('utf-8')  # E8 AF AD
shi_utf8 = '使'.encode('utf-8')  # E4 BD BF
she_utf8 = '设'.encode('utf-8')  # E8 AE BE

for name, utf8 in [('语', yu_utf8), ('使', shi_utf8), ('设', she_utf8)]:
    index = utf8[:2]
    found = False
    for ch, hex_str, raw in entries:
        if raw[:2] == index:
            print(f"'{name}' Index {{0x{index[0]:02X}, 0x{index[1]:02X}}} -> hz16 entry '{ch}' (OK)")
            found = True
            break
    if not found:
        print(f"'{name}' Index {{0x{index[0]:02X}, 0x{index[1]:02X}}} -> NO MATCH in hz16!")
