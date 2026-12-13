"""Embed the actual annex fixtures in a self-contained browser traversal test."""
import json
from pathlib import Path
import subprocess
import tempfile
ROOT = Path(__file__).resolve().parents[1]


def build():
    with tempfile.TemporaryDirectory() as d:
        exe = Path(d)/'tide'
        subprocess.run(['g++','-O2','-std=c++17','-Wall','-Wextra','-Werror',
                        ROOT/'tools/tideworks_check.cpp','-o',exe],check=True)
        subprocess.run([exe],check=True)
        lines = subprocess.check_output([exe,'dump'],text=True).splitlines()
    blocks,posts=[],[]
    for line in lines:
        first,*labels=line.split('|')
        kind,*numbers=first.split()
        values=list(map(int,numbers))
        if values[0]<1400:
            continue
        if kind=='B':
            blocks.append(values)
        else:
            posts.append(values+labels)
    data=json.dumps(dict(blocks=blocks,posts=posts),separators=(',',':'))
    return (ROOT/'tools/tideworks.template.html').read_text().replace('/*DATA*/',data).replace('/*DECKS*/','\n'.join(
        (ROOT/'tools'/filename).read_text() for filename in ['tide_decks.js','tide_finish.js','tide_brake.js']))


if __name__=='__main__':
    (ROOT/'docs/Tideworks.html').write_text(build())
