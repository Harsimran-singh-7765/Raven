path = r'C:\Users\ronit\OneDrive\Desktop\RAVEN\scripts\generate_report_pdf.py'
with open(path, 'r', encoding='utf-8') as f:
    content = f.read()

# Find and show the msys64 context
idx = content.find('msys64')
print("Context:", repr(content[idx-20:idx+50]))
print()

# Replace the bad path in HTML content with HTML-safe version
# The issue: C:\msys64\ucrt64 has \u which Python reads as unicode escape
# Fix: use the path without backslash issues
content = content.replace(
    'REM Full rebuild (requires MSYS2 UCRT64 at C:\\msys64\\ucrt64\\bin)',
    'REM Full rebuild (requires MSYS2 UCRT64 GCC at C:/msys64/ucrt64/bin)'
)

with open(path, 'w', encoding='utf-8') as f:
    f.write(content)
print("Fixed!")

# Verify no more issues
import ast
try:
    ast.parse(content)
    print("Syntax OK!")
except SyntaxError as e:
    print(f"Still has error at line {e.lineno}: {e.msg}")
    lines = content.splitlines()
    for i in range(max(0,e.lineno-3), min(len(lines), e.lineno+2)):
        print(i+1, ':', repr(lines[i][:80]))

