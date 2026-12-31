"""solve.exe가 만든 표를 웹페이지용으로 줄이고 결과를 한 파일로 모은다."""
import array
import json
from pathlib import Path

ROOT = Path(__file__).parent
v = array.array('f')
with open(ROOT / 'work/value.bin', 'rb') as f:
    v.frombytes(f.read())
(ROOT / 'data').mkdir(exist_ok=True)
array.array('H', (round(x * 65535) for x in v)).tofile(open(ROOT / 'data/two.bin', 'wb'))
runs = [json.loads((ROOT / f'work/{n}.json').read_text(encoding='utf-8')) for n in ('r1_54', 'r2_54', 'r3_54', 'r2_50', 'r2_60', 'r4_54', 'r4_50')]
(ROOT / 'data/results.json').write_text(json.dumps(runs, ensure_ascii=False, indent=1), encoding='utf-8')
