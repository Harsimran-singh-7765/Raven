with open(r'C:\Users\ronit\OneDrive\Desktop\RAVEN\scripts\generate_report_pdf.py', 'rb') as f:
    d = f.read()
pos = 19362
print(repr(d[pos-30:pos+30]))
# Also show surrounding text as decoded
text = d.decode('utf-8', errors='replace')
lines = text.splitlines()
# find line containing the unicode escape issue
for i, line in enumerate(lines, 1):
    if 'C:\\Users' in line or 'C:\\\\Users' in line:
        print(f"Line {i}: {line[:120]}")

