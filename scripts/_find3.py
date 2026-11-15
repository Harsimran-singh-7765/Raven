with open(r'C:\Users\ronit\OneDrive\Desktop\RAVEN\scripts\generate_report_pdf.py', 'rb') as f:
    d = f.read()

# Find all \U and \u sequences that could be unicode escapes
import re
text = d.decode('utf-8', errors='replace')
lines = text.splitlines()

# Look for backslash followed by U or u in the Python string content (not in raw strings or comments)
# Since the file has triple-quoted strings, we need to find lines with \U or \u in HTML content
for i, line in enumerate(lines, 1):
    # Check for single backslash followed by U or u (not \\U which is escaped)
    cleaned = line.replace('\\\\', '__')
    if re.search(r'\\[Uu]', cleaned):
        print(f"Line {i}: {line[:120]}")

