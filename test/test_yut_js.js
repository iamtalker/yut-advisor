// 웹페이지가 쓰는 규칙으로 표를 다시 계산해 본다: node test/test_yut_js.js
const assert = require('assert'), fs = require('fs'), path = require('path');
const { index, options, OUT, won } = require('../yut.js');
const buf = fs.readFileSync(path.join(__dirname, '../data/two.bin'));
const table = new Uint16Array(buf.buffer, buf.byteOffset, buf.length / 2);
assert.strictEqual(table.length, 496 * 496);
const sets = [];
for (let a = 0; a <= OUT; a++) for (let b = a; b <= OUT; b++) { assert.strictEqual(index([b, a]), sets.length); sets.push([a, b]); }
const f = 0.54, p = [0, 4 * f * (1 - f) ** 3, 6 * f * f * (1 - f) ** 2, 4 * f ** 3 * (1 - f), f ** 4, (1 - f) ** 4];
let n = 0, worst = 0;
for (const me of sets) for (const op of sets) {
  if (won(me) || won(op) || me.some(x => x && x !== OUT && op.includes(x))) continue;
  let v = 0;
  for (let r = 1; r <= 5; r++) v += p[r] * options(table, me, op, r)[0].win;
  worst = Math.max(worst, Math.abs(v - table[index(me) * 496 + index(op)] / 65535)); n++;
}
assert(worst < 5e-5, String(worst));
console.log(`상태 ${n}개 모두 맞음, 가장 큰 차이 ${worst.toExponential(1)}`);
