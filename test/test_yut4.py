"""말 네 개의 풀이표를 파이썬으로 따로 짠 규칙(test_yut.py)으로 다시 계산해 본다.

work/four_*.bin(solve4가 저장)과 numpy가 있어야 한다. 표의 자리는 solve4와 다른 방법으로,
겹치지 않는 묶음을 하나씩 세어서 찾는다.
"""
import itertools
import math
import os
import random
import unittest
from pathlib import Path

import numpy as np

from test_yut import OUT, ahead, chances

WORK = Path(os.environ.get('YUT_TABLES') or Path(__file__).parent.parent / 'work')
P = float(os.environ.get('YUT_P', 0.54))  # 표를 풀 때 쓴 배 확률
SETS = {k: sorted(itertools.combinations_with_replacement(range(30), k), key=lambda s: s[::-1]) for k in range(1, 5)}
WHERE = {k: {s: i for i, s in enumerate(v)} for k, v in SETS.items()}
MASK = {k: np.array([sum(1 << x for x in set(s) if x) for s in v], dtype=np.uint32) for k, v in SETS.items()}


class Table:
    def __init__(self, k, l):
        self.k, self.l = k, l
        self.v = np.memmap(WORK / f'four_{k}{l}.bin', dtype=np.float32 if k + l <= 6 else np.uint16, mode='r')
        free = [30 - bin(m).count('1') for m in MASK[k].tolist()]
        self.start = np.concatenate([[0], np.cumsum([math.comb(n + l - 1, l) for n in free])])
        assert self.start[-1] == len(self.v)

    def __getitem__(self, pair):
        me, op = pair
        i, j = WHERE[self.k][me], WHERE[self.l][op]
        x = self.v[self.start[i] + np.count_nonzero((MASK[self.l][:j] & MASK[self.k][i]) == 0)]
        return float(x) if self.v.dtype == np.float32 else float(x) / 65535


def value(table, me, op, p):
    total = 0
    for r, pr in p.items():
        best = 0
        for at in set(me):
            to = ahead(at)[r - 1]
            mine = list(me)
            if at == 0:
                mine[0] = to
            else:
                mine = [to if x == at else x for x in me]
            mine = tuple(sorted(x for x in mine if x != OUT))
            caught = to != OUT and to in op
            theirs = tuple(sorted(0 if caught and x == to else x for x in op))
            if not mine:
                w = 1
            elif caught or r >= 4:
                w = table(len(mine), len(theirs))[mine, theirs]
            else:
                w = 1 - table(len(theirs), len(mine))[theirs, mine]
            best = max(best, w)
        total += pr * best
    return total


def table(k, l, made={}):
    if (k, l) not in made:
        made[k, l] = Table(k, l)
    return made[k, l]


class Four(unittest.TestCase):
    def check(self, k, count, seed=1):
        """내 말 k개, 상대 말 네 개가 남은 판을 무작위로 골라 다시 계산한다."""
        rng, p, diff = random.Random(seed), chances(P), []
        while len(diff) < count:
            me, op = rng.choice(SETS[k]), rng.choice(SETS[4])
            if not set(me) & set(op) - {0}:
                diff.append(value(table, me, op, p) - table(k, 4)[me, op])
        worst, mean = max(map(abs, diff)), sum(diff) / count
        print(f'{k}:4 판 {count}개, 가장 큰 차이 {worst:.1e}, 평균 차이 {mean:.1e}')
        self.assertLess(worst, 6e-5)
        self.assertLess(abs(mean), 2e-6)

    def test_1(self):
        self.check(1, 1000)

    def test_2(self):
        self.check(2, 1000)

    def test_3(self):
        self.check(3, 3000)

    def test_4a(self):
        self.check(4, 4000, 1)

    def test_4b(self):
        self.check(4, 4000, 2)

    def test_4c(self):
        self.check(4, 4000, 3)


if __name__ == '__main__':
    unittest.main()
