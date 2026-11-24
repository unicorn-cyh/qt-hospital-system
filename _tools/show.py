import sys, re
s = open(sys.argv[1], encoding='utf-8').read()
body = s[s.index('<w:body>')+8:]
# split top-level elements roughly
parts = re.findall(r'<w:tbl>.*?</w:tbl>|<w:p(?: [^>]*)?/>|<w:p(?: [^>]*)?>.*?</w:p>|<w:sectPr.*?</w:sectPr>', body, re.S)
idx = int(sys.argv[2]) if len(sys.argv) > 2 else 0
n = int(sys.argv[3]) if len(sys.argv) > 3 else 1
print("total elements", len(parts))
for k in range(idx, min(idx+n, len(parts))):
    p = parts[k]
    p = p.replace('><', '>\n<')
    print(f"===== ELEMENT {k} (len {len(parts[k])}) =====")
    print(p[:4000])
