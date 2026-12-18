import test from "node:test";
import assert from "node:assert/strict";
import { analyze, features, value } from "../src/math.ts";
import { teach } from "../src/teaching.ts";
import { Manager } from "../src/manager.ts";
import { View } from "../src/renderer.ts";
const line = (...p) => ({ kind: "line", p });
const quad = (...p) => ({ kind: "quad", p });
const inv = (k) => ({ kind: "inv", p: [k] });
const zero = line(0, 0);
const cases = [
  ["斜率相同", line(1, 2), line(1, 3), [], "parallel"],
  ["相同直线", line(1, 2), line(1, 2), [], "same"],
  ["一次相交", line(2, 1), line(1, 3), [2]],
  ["退化为常数", quad(0, 0, 0), zero, [], "same"],
  ["退化为直线", quad(0, 1, 0), line(1, 1), [], "parallel"],
  ["两个根", quad(0.5, 0, -2), line(0.5, 1), [-2, 3]],
  ["小数相切", quad(0.1, 0.6, 0.9), zero, [-3], "tangent"],
  ["接近相切", quad(1, 2, 0.999999), zero, [-1.001, -0.999]],
  ["没有实根", quad(1, 2, 1.000001), zero, []],
  ["同开口仅一交点", quad(1, 0, 1), quad(1, 1, 0), [1]],
  ["抛物线相切", quad(2, 2, 1), quad(1, 0, 0), [-1], "tangent"],
  ["反比例相同", inv(2), inv(2), [], "same"],
  ["反比例不同", inv(-1), inv(1), []],
  ["零分子与横轴", inv(0), zero, [], "same"],
  ["排除原点", inv(0), line(1, 0), []],
  ["排除无效重根", inv(0), quad(1, 0, 0), []],
  ["一根无效", inv(0), quad(1, 1, 0), [-1]],
  ["水平线与反比例", inv(4), line(0, 2), [2]],
  ["反比例与正比例", inv(4), line(1, 0), [-2, 2]],
  ["反比例相切", inv(1), line(-1, 2), [1], "tangent"],
  ["三实根", inv(-6), quad(1, 0, -7), [-3, 1, 2]],
  ["三次一实根", inv(8), quad(1, 0, 0), [2]],
  ["一交一切", inv(-2), quad(1, 0, -3), [-2, 1], "tangent"],
  ["三重根", inv(1), quad(1, -3, 3), [1], "tangent"],
  ["小根", inv(0.000001), quad(1, 0, 0), [0.01]],
  ["负首项", inv(6), quad(-1, 0, 7), [-3, 1, 2]],
];
for (const [label, f, g, xs, flag] of cases)
  test(label, () => {
    for (const r of [analyze(f, g), analyze(g, f)]) {
      assert.equal(r.points.length, xs.length);
      for (const k of ["parallel", "same", "tangent"])
        assert.equal(r[k], flag === k);
      r.points.forEach(({ x, y }, i) => {
        assert.ok(Math.abs(x - xs[i]) < 1e-9);
        assert.ok(
          Math.abs(value(f, x) - y) < 1e-8 && Math.abs(value(g, x) - y) < 1e-8,
        );
      });
    }
  });
test("特殊点", () => {
  assert.ok(Number.isNaN(value(inv(0), 0)));
  assert.equal(features(inv(0)).asym, false);
  assert.equal(features(inv(-1)).asym, true);
  const r = features(quad(1, -2, 1));
  assert.deepEqual(r.vertex, [{ x: 1, y: 0 }]);
  assert.equal(r.axis.length, 2);
});
test("教学结论随系数变化", () => {
  const f = quad(1, 0, 0),
    g = line(2, -1);
  assert.match(teach([f, g]).title, /相切/);
  g.p[1] = 1;
  assert.match(teach([f, g]).details, / = 8/);
});
test("参数独立与固定分析", () => {
  const m = new Manager(),
    a = m.add("line"),
    b = m.add("quad"),
    c = m.add("inv");
  m.pair = [a.id, b.id];
  assert.deepEqual(m.focus(), [a, b]);
  assert.equal(m.turn(1, 1), false);
  m.turn(0, 1);
  assert.equal(c.p[0], 2.1);
  assert.equal(a.p[0], 1);
  m.remove(b);
  assert.deepEqual(m.focus(), [c, a]);
});
test("缩放中心固定", () => {
  const v = new View(),
    p = { x: 90, y: 90 };
  const x = () => v.x + (p.x - v.w / 2) / v.scale;
  const before = x();
  v.move(p, p, 2);
  assert.equal(before, x());
});
