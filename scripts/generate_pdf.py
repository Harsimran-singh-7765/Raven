import markdown
import subprocess
import os

md_path = r'C:\Users\ronit\.gemini\antigravity\brain\abc0e5d1-03f4-4ff0-9ce8-545aa8ad16ed\RAVEN_Plan.md'
html_path = r'c:\Users\ronit\OneDrive\Desktop\RAVEN\RAVEN_Plan.html'
pdf_path = r'c:\Users\ronit\OneDrive\Desktop\RAVEN\RAVEN_Plan.pdf'

with open(md_path, 'r', encoding='utf-8') as f:
    text = f.read()

html_body = markdown.markdown(text, extensions=['tables', 'fenced_code'])

html_template = """<!DOCTYPE html>
<html>
<head>
<meta charset="utf-8">
<title>RAVEN Project Plan</title>
<style>
@page {
    size: A4;
    margin: 15mm;
}
body {
    font-family: -apple-system, BlinkMacSystemFont, 'Segoe UI', Roboto, Helvetica, Arial, sans-serif;
    color: #24292e;
    line-height: 1.5;
    font-size: 13px;
}
h1, h2, h3, h4 {
    color: #0f172a;
    border-bottom: 1px solid #e2e8f0;
    padding-bottom: 0.3em;
    margin-top: 20px;
    margin-bottom: 12px;
}
h1 { font-size: 22px; }
h2 { font-size: 16px; margin-top: 24px; }
h3 { font-size: 14px; }
table {
    border-collapse: collapse;
    width: 100%;
    margin-bottom: 16px;
    font-size: 12px;
}
th, td {
    border: 1px solid #cbd5e1;
    padding: 6px 10px;
}
th {
    background-color: #f1f5f9;
    font-weight: 600;
    text-align: left;
}
tr:nth-child(2n) {
    background-color: #f8fafc;
}
code {
    font-family: Consolas, 'Liberation Mono', Menlo, Courier, monospace;
    background-color: #f1f5f9;
    padding: 0.2em 0.4em;
    border-radius: 3px;
    font-size: 88%;
}
pre {
    background-color: #0f172a;
    color: #f8fafc;
    border-radius: 6px;
    padding: 12px;
    overflow: auto;
    font-size: 11px;
    line-height: 1.4;
}
pre code {
    background-color: transparent;
    color: inherit;
    padding: 0;
}
blockquote {
    padding: 4px 12px;
    color: #475569;
    background-color: #f8fafc;
    border-left: 4px solid #3b82f6;
    margin: 0 0 16px 0;
}
</style>
</head>
<body>
""" + html_body + """
</body>
</html>"""

with open(html_path, 'w', encoding='utf-8') as f:
    f.write(html_template)

edge_exe = r'C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe'
cmd = [
    edge_exe,
    '--headless',
    '--disable-gpu',
    '--no-pdf-header-footer',
    f'--print-to-pdf={pdf_path}',
    html_path
]
subprocess.run(cmd, check=True)
print('PDF generated successfully at:', pdf_path)

