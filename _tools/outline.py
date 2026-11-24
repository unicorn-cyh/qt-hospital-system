import sys, re
s = open(sys.argv[1], encoding='utf-8').read()
body = s[s.index('<w:body>')+8:]
parts = re.findall(r'<w:tbl>.*?</w:tbl>|<w:p(?: [^>]*)?/>|<w:p(?: [^>]*)?>.*?</w:p>|<w:sectPr.*?</w:sectPr>', body, re.S)
for k, p in enumerate(parts):
    if p.startswith('<w:tbl'):
        rows = re.findall(r'<w:tr[ >].*?</w:tr>', p, re.S)
        shd = 'shd' if 'w:shd' in p else ''
        print(f"{k:3d} TBL rows={len(rows)} len={len(p)} {shd}")
        continue
    txt = ''.join(re.findall(r'<w:t[^>]*>(.*?)</w:t>', p, re.S))
    flags = []
    if '<w:br w:type="page"/>' in p: flags.append('PAGEBREAK')
    if 'w:pBdr' in p: flags.append('BORDER')
    if '<w:jc w:val="center"/>' in p: flags.append('CENTER')
    if '<w:b/>' in p: flags.append('BOLD')
    if 'w:drawing' in p or '<w:pict' in p: flags.append('IMG')
    m = re.search(r'w:sz w:val="(\d+)"', p)
    if m: flags.append('sz'+m.group(1))
    m = re.search(r'w:ascii="([^"]+)"', p)
    if m: flags.append(m.group(1))
    if '<w:numPr>' in p: flags.append('NUMPR')
    print(f"{k:3d} P {','.join(flags)}\t{txt[:90]}")
