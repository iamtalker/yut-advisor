// 말 두 개 윷놀이의 규칙과 풀이표 읽기. 칸 번호: 0 집, 1~20 바깥 길, 21~29 지름길, 30 난 말
const OUT = 30, NAMES = ['', '도', '개', '걸', '윷', '모'];
const NEXT = Array.from({ length: 31 }, (_, i) => Math.min(i + 1, OUT));
Object.assign(NEXT, { 20: OUT, 22: 23, 23: 28, 25: 15, 27: 23, 29: 20, 30: OUT });

function walk(from, n) {
  let at = from === 5 ? 21 : from === 10 ? 26 : NEXT[from];
  const throughMo = from === 5 || from === 21 || from === 22;
  for (let i = 1; i < n; i++) at = at === 23 && throughMo ? 24 : NEXT[at];
  return at;
}
function index([a, b]) { // 두 말의 위치를 표의 번호로. 작은 위치가 앞
  if (a > b) [a, b] = [b, a];
  return a * 31 - a * (a - 1) / 2 + (b - a);
}
const won = side => side[0] === OUT && side[1] === OUT;

// table: 지금 던질 사람이 이길 확률(0~65535). me가 r을 던졌을 때 둘 수 있는 수를 좋은 순서로 돌려준다
function options(table, me, op, r) {
  const list = [];
  [...new Set(me)].filter(at => at !== OUT).forEach(at => {
    const to = walk(at, r), mine = [...me];
    if (at === 0) mine[mine.indexOf(0)] = to; else mine.forEach((x, i) => { if (x === at) mine[i] = to; });
    const cap = to !== OUT && op.includes(to), theirs = op.map(x => cap && x === to ? 0 : x);
    const again = r >= 4 || cap, stack = to !== OUT && me.includes(to);
    const look = (a, b) => table[index(a) * 496 + index(b)] / 65535;
    list.push({ at, to, mine, theirs, cap, stack, again, win: won(mine) ? 1 : again ? look(mine, theirs) : 1 - look(theirs, mine) });
  });
  return list.sort((a, b) => b.win - a.win);
}
// 배가 나올 확률 f일 때 도, 개, 걸, 윷, 모의 확률
const odds = f => [4 * f * (1 - f) ** 3, 6 * f * f * (1 - f) ** 2, 4 * f ** 3 * (1 - f), f ** 4, (1 - f) ** 4];
/* 던진 결과 [도, 개, 걸, 윷, 모의 횟수]에서 배가 나올 확률을 어림한다. 네 가락이 서로 같고 따로 떨어진다고 본다.
 * 범위는 가락 하나하나를 센 윌슨 95% 구간이다. */
function sticks(c) {
  const n = 4 * c.reduce((a, b) => a + b, 0); if (!n) return null;
  const f = (c[0] + 2 * c[1] + 3 * c[2] + 4 * c[3]) / n, z = 1.96, d = 1 + z * z / n, mid = (f + z * z / 2 / n) / d, half = z * Math.sqrt(f * (1 - f) / n + z * z / 4 / n / n) / d;
  return { throws: n / 4, f, low: mid - half, high: mid + half };
}
if (typeof module !== 'undefined') module.exports = { walk, index, options, won, OUT, NAMES, odds, sticks };
