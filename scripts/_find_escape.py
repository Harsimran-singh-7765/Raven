with open(r'C:\Users\ronit\OneDrive\Desktop\RAVEN\scripts\generate_report_pdf.py', 'rb') as f:
    content = f.read()

pos = 21433
print("Bytes at error position:")
print(repr(content[pos-5:pos+10]))
print()
# Decode as utf-8 to find line
text = content.decode('utf-8', errors='replace')
# Find the \U issue - look for literal backslash followed by U
import re
# In the RAW bytes, find \Users or similar
for m in re.finditer(rb'\\U', content):
    line_num = content[:m.start()].count(b'\n') + 1
    print(f"Byte pos {m.start()}, line {line_num}: {repr(content[m.start()-15:m.start()+15])}")
