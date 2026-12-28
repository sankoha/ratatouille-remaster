import csv, os, pickle
W = os.path.join(os.environ['TEMP'], 'opencode', 'ps2work')
rows = pickle.load(open(os.path.join(W, 'matches.pkl'), 'rb'))
rep = list(csv.DictReader(open(r'G:\Games\Ratatouille\_hd_ps2\_ps2_pack_report.csv', encoding='utf-8')))
packed = {r['runtime_hash']: r for r in rep if r['format'] in ('dxt1', 'dxt5')}
skip = {r['pc_file']: r['note'] for r in rep if r['format'] == 'SKIPPED'}
FALSE = ('RT_dcfb5acddc85d018_64x64.png', 'RT_97884f7bdf3fdb45_64x64.png')
out = r'G:\Games\Ratatouille\_source-art\extras\ps2_matches.csv'
with open(out, 'w', newline='', encoding='utf-8') as f:
    w = csv.writer(f)
    w.writerow(['pc_file', 'pc_hash', 'category', 'pc_w', 'pc_h', 'ps2_src', 'ps2_file', 'ps2_w', 'ps2_h',
                'ham', 'cd', 'score', 'in_ps2_pack', 'note'])
    for r in sorted(rows, key=lambda r: (r['pc'], r['ham'] + r['cd'] / 25.0)):
        sc = r['ham'] + r['cd'] / 25.0
        pk = packed.get(r['pc_hash'])
        is_packed = 'yes' if (pk and pk['ps2_file'] == r['ps2'] and pk['ps2_src'] == r['src']) else 'no'
        note = ''
        if r['pc'] in FALSE:
            note = 'flat-colour false match'
        elif pk and pk['ps2_file'] == r['ps2'] and pk['ps2_src'] == r['src'] and r['pc'] in skip:
            note = skip[r['pc']]
        w.writerow([r['pc'], r['pc_hash'], r['cat'], r['pc_w'], r['pc_h'], r['src'], r['ps2'], r['ps2_w'],
                    r['ps2_h'], r['ham'], f"{r['cd']:.1f}", f'{sc:.2f}', is_packed, note])
print('wrote', out, len(rows), 'rows')
