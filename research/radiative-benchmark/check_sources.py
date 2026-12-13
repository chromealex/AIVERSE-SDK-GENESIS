"""Optionally check the archived NASA PDF versions. No network by default."""
import argparse
import hashlib
import logging
from pathlib import Path
import subprocess

from benchmark import HERE, need, table


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('cache', type=Path)
    parser.add_argument('--fetch', action='store_true')
    args = parser.parse_args()
    from pypdf import PdfReader
    logging.getLogger('pypdf').setLevel(logging.ERROR)
    args.cache.mkdir(parents=True,exist_ok=True)
    for d in table(HERE/'documents.csv'):
        path = args.cache/d['file']
        if not path.exists() and args.fetch:
            data = subprocess.check_output(['curl','-fsSL','--max-time','90',d['url']])
            need(hashlib.sha256(data).hexdigest()==d['sha256'], d['file']+' release changed')
            path.write_bytes(data)
        need(hashlib.sha256(path.read_bytes()).hexdigest()==d['sha256'],d['file']+' checksum')

    def page(file,num):
        doc = PdfReader(args.cache/file)
        return ' '.join(doc.pages[num-1].extract_text().split())

    loeb = page('Loeb.pdf',10)
    dqs = page('DQS.pdf',18)
    raw, a, clear, b = table(HERE/'ceres.csv')
    for key, prefix in [('SWdown','Incoming Solar 339.8 339.8'), ('LWup','All-sky LW 238.7 239.6'),
                        ('SWup','All-sky SW 97.9 99.6'), ('netDown','All-sky net 3.2 0.63')]:
        need(f'{prefix} {raw[key]} {a[key]}' in loeb, key)
        need(f'{a[key]} {b[key]} 0.0' in dqs, key)
    for key, prefix in [('SWup','Clear-sky SW 51.5 52.5 52.3'),
                        ('LWup','Clear-sky LW 264.5 265.4 266.3'),
                        ('netDown','Clear-sky net 23.8 21.9 21.4')]:
        need(f'{prefix} {clear[key]}' in loeb, key)
    for field in ('CRE_SW','CRE_LW','CRE_net'):
        need(f'{a[field]} {b[field]}' in dqs, field)
    grid = page('DQS.pdf',25)
    uncertainty = {r['quantity']: r['size'] for r in table(HERE/'uncertainty.csv')
                   if r['scope']=='grid_1deg_month'}
    for key, prefix, mid, cre in [('SWup','SW','5.4','CRE_SW'),('LWup','LW','4.6','CRE_LW'),
                                  ('netDown','NET','7.1','CRE_net')]:
        need(' '.join([prefix,uncertainty[key],mid,uncertainty[cre]]) in grid, key)
    # Figure values were read visually. Only its document and caption are checked here.
    need('Figure 2.2' in page('ERB.pdf',14),'ERB caption')
    print('3 NASA PDFs verified, Loeb Table 5 and EBAF DQS Tables 4-1, 6-1 checked')


if __name__ == '__main__':
    main()
