// 우리 집 윷의 확률을 어림하는 칸: node test/test_sticks.js
const assert = require('assert'), fs = require('fs'), { odds, sticks } = require('../yut.js');
for (const f of [.3, .5, .54, .8]) {
  const p = odds(f); assert(Math.abs(p.reduce((a, b) => a + b) - 1) < 1e-12);
  assert(Math.abs(sticks(p.map(v => v * 1e6)).f - f) < 1e-9); // 확률대로 나오면 그 확률을 되찾는다
}
// 열여섯 가지를 하나하나 센 것과 같다
const by = [0, 0, 0, 0, 0]; for (let m = 0; m < 16; m++) { const k = [0, 1, 2, 3].filter(i => m >> i & 1).length; by[(k + 4) % 5] += .54 ** k * .46 ** (4 - k); }
odds(.54).forEach((v, i) => assert(Math.abs(v - by[i]) < 1e-12));
assert.strictEqual(sticks([0, 0, 0, 0, 0]), null);
const all = sticks([0, 0, 0, 0, 3]); assert(all.f === 0 && all.low >= -1e-12 && all.high < .3); // 모만 나와도 범위가 0 아래로 가지 않는다
// 95% 범위가 정말 95%쯤 맞는지 던져 본다
let s = 7; const rnd = () => (s = (s * 48271) % 2147483647) / 2147483647; let hit = 0; const R = 4000;
for (let r = 0; r < R; r++) { const c = [0, 0, 0, 0, 0]; for (let t = 0; t < 30; t++) { let k = 0; for (let i = 0; i < 4; i++) k += rnd() < .54; c[(k + 4) % 5]++; } const q = sticks(c); hit += q.low <= .54 && .54 <= q.high; }
assert(hit / R > .935 && hit / R < .965, String(hit / R));
// 글에 적은 150번: 범위의 반쪽이 4%포인트가 되는 때
const half = n => { const q = sticks(odds(.52).map(v => v * n)); return (q.high - q.low) / 2; }; assert(half(140) > .04 && half(160) < .04, `${half(140)} ${half(160)}`);
assert(fs.readFileSync(__dirname + '/../index.html', 'utf8').includes('150번쯤'));
console.log('윷가락 어림 맞음, 95% 범위에 든 비율', (hit / R).toFixed(3));
