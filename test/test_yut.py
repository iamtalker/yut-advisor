"""solve.cpp와 따로 짠 규칙으로 풀이를 검산한다. 길을 칸 번호 목록으로 직접 적어 옮긴다."""
import array
import itertools
import random
import unittest
from pathlib import Path

ROOT = Path(__file__).parent.parent
OUT = 30
EDGE = list(range(1, 21)) + [OUT] * 6
FROM_MO = [21, 22, 23, 24, 25, 15, 16, 17, 18, 19, 20] + [OUT] * 6
FROM_DWIT = [26, 27, 23, 28, 29, 20] + [OUT] * 6
FROM_BANG = [28, 29, 20] + [OUT] * 6


def ahead(at):
    """그 칸에서 앞으로 밟을 칸들."""
    if at == 5 or at in (21, 22):
        return FROM_MO[FROM_MO.index(at) + 1:] if at != 5 else FROM_MO
    if at == 10 or at in (26, 27):
        return FROM_DWIT[FROM_DWIT.index(at) + 1:] if at != 10 else FROM_DWIT
    if at == 23:
        return FROM_BANG
    if at in (24, 25):
        return FROM_MO[FROM_MO.index(at) + 1:]
    if at in (28, 29):
        return FROM_DWIT[FROM_DWIT.index(at) + 1:]
    return EDGE[at:]


def chances(flat):
    p = {n: len(list(itertools.combinations(range(4), n))) * flat ** n * (1 - flat) ** (4 - n) for n in range(5)}
    p[5] = p.pop(0)  # 배가 하나도 없으면 모
    return p


def value(v, index, me, op, p, count):
    """지금 던질 사람이 이길 확률을 표 v의 값으로 한 번 더 계산한다."""
    size, total = len(index), 0
    for r, pr in p.items():
        best = 0
        for at in set(me) - {OUT}:
            to = ahead(at)[r - 1]
            if at == 0:
                mine = list(me)
                mine[mine.index(0)] = to
            else:
                mine = [to if x == at else x for x in me]
            caught = to != OUT and to in op
            theirs = tuple(sorted(0 if caught and x == to else x for x in op))
            mine = tuple(sorted(mine))
            if all(x == OUT for x in mine):
                w = 1
            elif caught or r in (4, 5):
                w = v[index[mine] * size + index[theirs]]
            else:
                w = 1 - v[index[theirs] * size + index[mine]]
            best = max(best, w)
        total += pr * best
    return total


class Yut(unittest.TestCase):
    def test_table_satisfies_rules(self):
        sets = list(itertools.combinations_with_replacement(range(31), 2))
        index = {s: i for i, s in enumerate(sets)}
        v = array.array('f')
        with open(ROOT / 'work/value.bin', 'rb') as f:
            v.frombytes(f.read())
        self.assertEqual(len(v), len(sets) ** 2)
        rng, p, n = random.Random(1), chances(0.54), 0
        while n < 20000:
            me, op = rng.choice(sets), rng.choice(sets)
            if me == (OUT, OUT) or op == (OUT, OUT) or set(me) & set(op) - {0, OUT}:
                continue
            n += 1
            self.assertAlmostEqual(value(v, index, me, op, p, 2), v[index[me] * len(sets) + index[op]], delta=1e-5)

    def test_routes(self):
        self.assertEqual(ahead(5)[2], 23)
        self.assertEqual(ahead(5)[5], 15)
        self.assertEqual(ahead(22)[1], 24)
        self.assertEqual(ahead(27)[1], 28)
        self.assertEqual(ahead(23)[2], 20)
        self.assertEqual(ahead(19)[1], OUT)


if __name__ == '__main__':
    unittest.main()
