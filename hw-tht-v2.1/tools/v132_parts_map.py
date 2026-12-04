#!/usr/bin/env python3
"""Writes docs/v1.3.2-to-v2.1-parts.md and a printable HTML page of the same list: for parts sorted by the THT v1.3.2
reference designators, the THT v2.1 reference each bag goes to. Made from the two BOMs by part number.

    python3 hw-tht-v2.1/tools/v132_parts_map.py [OUT.html]

Run it from the repository root. With OUT.html it also writes the page that docs/v1.3.2-to-v2.1-parts.pdf is printed
from (A4, in Chromium: page.pdf with preferCSSPageSize).
"""
import csv, sys, html, datetime

V13, V21, MD = 'hw-tht-v1.3/docs/BOM-THT.csv', 'hw-tht-v2.1/docs/BOM-THT.csv', 'hw-tht-v2.1/docs/v1.3.2-to-v2.1-parts.md'
a = list(csv.DictReader(open(V13, newline='', encoding='utf-8')))
b = [r for r in csv.DictReader(open(V21, newline='', encoding='utf-8')) if r['Qty'] != '0']
# the same part under another number
EQUIV = {'RCER71H106MWK1H03B': 'RCER71H106MWM1H03A', '77313-118-18LF': '10129381-918001BLF', '77313-118-26LF': 'PEC13DAAN'}
OPT = {'R35': 'boot ROM', 'R36': 'boot ROM', 'C48': 'boot ROM', 'C49': 'boot ROM', 'C47': 'radio'}
WHY = {'SC0915': 'the Core2350B2 module replaces the Pico', 'PPTC201LFBN-RC': "the Pico's sockets", 'APS6404L-3SQR-SN': 'the PSRAM is on the module',
       'ECE-A1HN100U': 'v2.1 uses four 2.2 µF film capacitors (C39–C42) for the Waveblaster audio', 'PTD902-2015F-A103': 'the M62429L (U13) sets the Waveblaster volume',
       '16ZLH220MEFC6.3X11': 'no 220 µF on v2.1', 'USBLC6-2SC6': 'not on v2.1'}
NAMES = {'(U3, U4, U5, U6 socket)': 'sockets of U3, U4, U5, U6', '(U7 socket)': 'socket of U7', '(U11 socket)': 'socket of U11', '(J3 jumpers)': 'jumpers on J3'}

def part(val, m):
    if val.startswith(m): return val
    if m.startswith(val): return m
    return '%s, %s' % (val, m)
def word(d, bold='**'): return 'exact' if d == 0 else ('%d spare' % d if d > 0 else '%s%d short%s' % (bold, -d, bold))

B = {}
for r in b: B.setdefault(r['MPN'].strip(), []).append(r)
used, rows, unused = set(), [], []
for r in a:
    m, q = r['MPN (DigiKey line)'].strip(), int(r['Qty'])
    if q == 0: continue
    row = dict(bag=r['References'].strip('()'), value=r['Value'], mpn=m, part=part(r['Value'], m), have=q, opt=[], note='')
    if m == '77311-118-02LF':       # v2.1 cuts J4 (1x2) and J2 (1x3) from a pin strip: the ready 1x2 header fits J4
        row.update(req=['J4 (UART)'], need=1, note='v2.1 cuts this from a pin strip; the ready 1x2 header fits. J2 (SWD, 1x3) still needs the strip')
        rows.append(row); continue
    m2 = EQUIV.get(m, m)
    if m2 not in B: unused.append(dict(bag=row['bag'], part=row['part'], why=WHY[m])); continue
    used.add(m2)
    refs = [NAMES.get(rr['References'], None) or x.strip() for rr in B[m2] for x in ([rr['References']] if rr['References'] in NAMES else rr['References'].split(','))]
    row.update(req=[x for x in refs if x not in OPT], opt=[x for x in refs if x in OPT], need=sum(int(rr['Qty']) for rr in B[m2]))
    if m2 != m: row['note'] = 'v2.1 BOM names %s: interchangeable' % m2
    rows.append(row)
new = []
for m, rs in B.items():
    if m in used: continue
    for rr in rs:
        st = rr['THT status']
        o = 'optional: boot ROM' if 'boot ROM' in st else ('optional: radio' if 'radio' in st.lower() or rr['References'] == 'U14' else '')
        if m == 'PREC040SAAN-RC': o = 'J4 can take a v1.3.2 1x2 header instead'
        new.append(dict(refs=rr['References'].strip('()'), part=part(rr['Value'], m), qty=rr['Qty'], note=o))
def result(r, bold='**'):
    n = len(r['opt']); d = r['have'] - r['need']
    if not n: return word(d, bold)
    kind = ' and '.join(sorted({OPT[x] for x in r['opt']}))
    return '%s; with the %s parts %s' % (word(d + n, bold), kind, word(d, bold))
def needs(r): return '%d' % r['need'] if not r['opt'] else '%d + %d' % (r['need'] - len(r['opt']), len(r['opt']))

# ---------------------------------------------------------------- Markdown
out = []; w = out.append
w('# Parts sorted for THT v1.3.2: where they go on THT v2.1\n')
w('For bags labelled with the **v1.3.2** reference designators. The reference numbers of the two boards do not match')
w('(U9 is the DAC on v1.3.2 and the regulator on v2.1), so look the bag up here and fit the part at the v2.1 reference.')
w('Made from the two BOMs (`hw-tht-v1.3/docs/BOM-THT.csv`, `docs/BOM-THT.csv`) by part number. Quantities are per board:')
w('"In the bag" is what one v1.3.2 board takes, "v2.1 needs" what one v2.1 board takes (required + optional).\n')
w('To print: [v1.3.2-to-v2.1-parts.pdf](v1.3.2-to-v2.1-parts.pdf). `tools/v132_parts_map.py` writes this page and the PDF\'s source.\n')
w('## Bags that are used on v2.1\n')
w('| v1.3.2 bag | Part | In the bag | v2.1 references | v2.1 needs | Result |')
w('|---|---|---|---|---|---|')
for r in rows:
    refs2 = ', '.join(r['req']) + ('; optional: ' + ', '.join('%s (%s)' % (x, OPT[x]) for x in r['opt']) if r['opt'] else '')
    w('| %s | %s | %d | %s | %s | %s%s |' % (r['bag'], r['part'], r['have'], refs2, needs(r), result(r), ('. ' + r['note']) if r['note'] else ''))
w('\n## v1.3.2 bags with no place on v2.1\n')
w('| v1.3.2 bag | Part | Why |'); w('|---|---|---|')
for r in unused: w('| %s | %s | %s |' % (r['bag'], r['part'], r['why']))
w('\n## v2.1 parts that no v1.3.2 bag covers\n')
w('| v2.1 references | Part | Qty | |'); w('|---|---|---|---|')
for r in new: w('| %s | %s | %s | %s |' % (r['refs'], r['part'], r['qty'], r['note']))
open(MD, 'w', encoding='utf-8').write('\n'.join(out) + '\n')
print('wrote', MD)

# ---------------------------------------------------------------- HTML for the PDF
if len(sys.argv) > 1:
    e = html.escape
    def group(r):
        bag = r['bag']
        if 'socket' in bag or bag[0] == 'U': return 0
        if bag[0] == 'R': return 1
        if bag[0] == 'C': return 2
        return 3
    GROUPS = ['Chips and sockets', 'Resistors', 'Capacitors', 'Connectors and other parts']
    def res_html(r): return result(r, bold='@').replace('@', '<b>', 1).replace('@', '</b>', 1).replace('@', '<b>', 1).replace('@', '</b>', 1)
    h = ['''<!doctype html><html lang="en"><head><meta charset="utf-8"><title>PicoGUS THT: v1.3.2 bags on a v2.1 board</title><style>
@page { size: A4; margin: 11mm 12mm 11mm 12mm; }
* { box-sizing: border-box; }
body { font-family: Inter, "Liberation Sans", "DejaVu Sans", Arial, sans-serif; font-size: 9.2pt; color: #111; margin: 0; line-height: 1.3; }
h1 { font-size: 16pt; margin: 0 0 1.5mm; }
h2 { font-size: 11pt; margin: 4.5mm 0 1mm; break-after: avoid; page-break-after: avoid; }
p { margin: 0 0 2mm; }
.lead { color: #333; max-width: 175mm; }
table { border-collapse: collapse; width: 100%; }
th { text-align: left; font-size: 7.8pt; text-transform: uppercase; letter-spacing: .04em; color: #444; border-bottom: 1.2pt solid #111; padding: 1mm 1.5mm; vertical-align: bottom; }
td { border-bottom: .5pt solid #999; padding: 1.0mm 1.5mm; vertical-align: top; }
tr { break-inside: avoid; }
.box { width: 5mm; } .box span { display: inline-block; width: 3.4mm; height: 3.4mm; border: .8pt solid #111; margin-top: .3mm; }
.old { width: 37mm; font-weight: 600; }
.to { width: 44mm; font-weight: 700; font-size: 10.5pt; }
.to small { display: block; font-weight: 400; font-size: 8pt; color: #333; margin-top: .4mm; }
.arrow { width: 5mm; color: #555; font-size: 10.5pt; }
.part small { display: block; color: #444; font-size: 7.8pt; }
.n { width: 15mm; white-space: nowrap; text-align: center; } th.n { text-align: center; }
.res { width: 38mm; } .res small { display: block; color: #333; font-size: 7.8pt; margin-top: .4mm; }
b { font-weight: 700; }
.cols { display: flex; gap: 6mm; align-items: flex-start; } .cols > div { flex: 1; }
.foot { margin-top: 4mm; font-size: 7.6pt; color: #555; }
.short { border: 1pt solid #111; padding: 2mm 3mm; margin: 3mm 0 0; break-inside: avoid; } .short b { font-size: 9.6pt; }
</style></head><body>''']
    h.append('<h1>PicoGUS THT: v1.3.2 bags on a v2.1 board</h1>')
    h.append('<p class="lead">For parts sorted by the <b>v1.3.2</b> reference designators. The numbers of the two boards do not match, so find the bag in the left '
             'column and fit the part at the <b>v2.1</b> reference. Quantities are per board: what one v1.3.2 kit holds and what one v2.1 board takes '
             '(required + optional).</p>')
    short = [r for r in rows if r['have'] < r['need']]
    h.append('<div class="short"><b>Short with one v1.3.2 kit per board:</b> ' + '; '.join('%s (%s)' % (e(r['value']), res_html(r).replace('<b>', '').replace('</b>', '')) for r in short) + '.</div>')
    HEAD = ('<table><thead><tr><th class="box"></th><th class="old">v1.3.2 bag</th><th class="arrow"></th><th class="to">Fit at v2.1</th><th class="part">Part</th>'
            '<th class="n">Bag / needs</th><th class="res">Result</th></tr></thead><tbody>')
    for g, name in enumerate(GROUPS):
        h.append(('</tbody></table>' if g else '') + '<h2>%s</h2>' % e(name) + HEAD)
        for r in rows:
            if group(r) != g: continue
            to = e(', '.join(r['req']))
            if r['opt']: to += '<small>optional (%s): %s</small>' % (e(' and '.join(sorted({OPT[x] for x in r['opt']}))), e(', '.join(r['opt'])))
            val, mpn = r['value'], r['mpn']
            p = e(r['part']) if r['part'] in (val, mpn) else '%s<small>%s</small>' % (e(val), e(mpn))
            res = res_html(r) + ('<small>%s</small>' % e(r['note']) if r['note'] else '')
            h.append('<tr><td class="box"><span></span></td><td class="old">%s</td><td class="arrow">→</td><td class="to">%s</td><td class="part">%s</td><td class="n">%d / %s</td><td class="res">%s</td></tr>'
                     % (e(r['bag']), to, p, r['have'], needs(r), res))
    h.append('</tbody></table>')
    h.append('<div class="cols"><div><h2>v1.3.2 bags with no place on v2.1</h2><table><thead><tr><th>v1.3.2 bag</th><th>Part</th><th>Why</th></tr></thead><tbody>')
    for r in unused: h.append('<tr><td class="old" style="width:20mm">%s</td><td>%s</td><td>%s</td></tr>' % (e(r['bag']), e(r['part']), e(r['why'])))
    h.append('</tbody></table></div></div>')
    h.append('<h2>v2.1 parts that no v1.3.2 bag covers</h2><table><thead><tr><th class="box"></th><th style="width:34mm">v2.1 reference</th><th>Part</th><th class="n">Qty</th><th style="width:62mm"></th></tr></thead><tbody>')
    for r in new: h.append('<tr><td class="box"><span></span></td><td style="font-weight:700">%s</td><td>%s</td><td class="n">%s</td><td>%s</td></tr>' % (e(r['refs']), e(r['part']), e(r['qty']), e(r['note'])))
    h.append('</tbody></table>')
    h.append('<p class="foot">Made from hw-tht-v1.3/docs/BOM-THT.csv and hw-tht-v2.1/docs/BOM-THT.csv by part number, %s. '
             'github.com/waagbo/picogus-tht, hw-tht-v2.1/docs/v1.3.2-to-v2.1-parts.md</p></body></html>' % datetime.date.today().isoformat())
    open(sys.argv[1], 'w', encoding='utf-8').write('\n'.join(h))
    print('wrote', sys.argv[1])
