import type { Curve } from "./manager.ts";
export type Point = { x: number; y: number };
type Root = { x: number; m: number };
export function value(f: Curve, x: number) {
  const [a, b, c] = f.p;
  return f.kind === "inv"
    ? x === 0
      ? NaN
      : a / x
    : f.kind === "quad"
      ? (a * x + b) * x + c
      : a * x + b;
}
export function poly(f: Curve) {
  const [a, b, c] = f.p;
  return f.kind === "quad"
    ? [a, b, c]
    : f.kind === "line"
      ? [0, a, b]
      : [0, 0, 0];
}
// 输入最多六位小数。判别式使用整数，避免浮点误差改变根的个数。
const scale = 1e6;
const fixed = (n: number) => BigInt(Math.round(n * scale));
const ratio = (a: bigint, b: bigint) => Number(a) / Number(b);
const root = (x: number, m = 1): Root => ({ x, m });
function quadratic(a: bigint, b: bigint, c: bigint) {
  const d = b * b - 4n * a * c;
  if (d < 0n) return [];
  if (d === 0n) return [root(ratio(-b, 2n * a), 2)];
  // 避免相近数相减，用根的乘积求另一个根。
  const q = -0.5 * (Number(b) + (b < 0n ? -1 : 1) * Math.sqrt(Number(d)));
  return [root(q / Number(a)), root(Number(c) / q)];
}
function cubic(a: bigint, b: bigint, c: bigint, d: bigint) {
  const disc =
    b * b * c * c -
    4n * a * c * c * c -
    4n * b * b * b * d -
    27n * a * a * d * d +
    18n * a * b * c * d;
  if (!disc) {
    const h = b * b - 3n * a * c;
    if (!h) return [root(ratio(-b, 3n * a), 3)];
    return [
      root(ratio(9n * a * d - b * c, 2n * h), 2),
      root(ratio(4n * a * b * c - 9n * a * a * d - b * b * b, a * h)),
    ];
  }
  // 三个不同实根时用两个极值点分段。每段内恰有一个变号点。
  const bound = 1 + Math.max(...[b, c, d].map((v) => Math.abs(ratio(v, a))));
  const cuts =
    disc > 0n
      ? quadratic(3n * a, 2n * b, c)
          .map((r) => r.x)
          .sort((x, y) => x - y)
      : [];
  const limits = [-bound, ...cuts, bound];
  const [A, B, C, D] = [a, b, c, d].map(Number);
  return limits.slice(1).map((hi, i) => {
    let lo = limits[i];
    for (let j = 0; j < 160; j++) {
      const x = (lo + hi) / 2;
      if (x === lo || x === hi) break;
      const y = ((A * x + B) * x + C) * x + D;
      if (!y) return root(x);
      if (y > 0 === (i % 2 === 0 ? A > 0 : A < 0)) hi = x;
      else lo = x;
    }
    return root((lo + hi) / 2);
  });
}
function solve(p: bigint[]) {
  const [a, b, c] = p;
  switch (p.length) {
    case 4:
      return cubic(a, b, c, p[3]);
    case 3:
      return quadratic(a, b, c);
    case 2:
      return [root(ratio(-b, a))];
    default:
      return [];
  }
}
function trim(p: bigint[]) {
  while (p.length && p[0] === 0n) p.shift();
  return p;
}
export function analyze(f: Curve, g: Curve) {
  const hole = f.kind === "inv" || g.kind === "inv";
  const inv = [f, g].find((t) => t.kind === "inv" && t.p[0] !== 0);
  const pf = poly(f),
    pg = poly(g);
  let p = pf.map((v, i) => fixed(v) - fixed(pg[i]));
  if (inv) {
    const other = inv === f ? g : f;
    p =
      other.kind === "inv"
        ? [fixed(f.p[0]) - fixed(g.p[0])]
        : [...poly(other).map(fixed), -fixed(inv.p[0])];
  }
  trim(p);
  if (p[0] < 0n) p = p.map((v) => -v);
  const delta =
    p.length === 3
      ? Number(p[1] ** 2n - 4n * p[0] * p[2]) / scale ** 2
      : undefined;
  const points = solve(p)
    .filter((r) => !hole || r.x !== 0)
    .sort((a, b) => a.x - b.x)
    .map((r) => ({ ...r, y: value(inv ?? (pf[0] && !pg[0] ? g : f), r.x) }));
  const same = !p.length;
  const parallel = !hole && !pf[0] && !pg[0] && p.length === 1;
  const tangent = points.some((r) => r.m > 1);
  return {
    p: p.map((v) => Number(v) / scale),
    hole,
    delta,
    points,
    same,
    parallel,
    tangent,
  };
}
export function features(f: Curve) {
  const [a, b, c] = poly(f);
  const axis: Point[] = [],
    vertex: Point[] = [];
  if (f.kind !== "inv") {
    axis.push({ x: 0, y: c });
    for (const { x } of solve(trim([a, b, c].map(fixed))))
      if (x !== 0) axis.push({ x, y: 0 });
    if (a)
      vertex.push({
        x: -b / (2 * a),
        y:
          ratio(4n * fixed(a) * fixed(c) - fixed(b) ** 2n, 4n * fixed(a)) /
          scale,
      });
  }
  return { axis, vertex, asym: f.kind === "inv" && !!f.p[0] };
}
