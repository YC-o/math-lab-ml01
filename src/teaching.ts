import type { Curve } from "./manager.ts";
import { analyze, features, poly, type Point } from "./math.ts";

export function fmt(n: number, digits = 4) {
  if (n !== 0 && (Math.abs(n) < 10 ** -digits || Math.abs(n) >= 1e8))
    return n.toExponential(3);
  return String(+n.toFixed(digits));
}
export const coord = (p: Point, d = 4) => `(${fmt(p.x, d)}, ${fmt(p.y, d)})`;
function expression(p: number[]) {
  let s = "";
  p.forEach((v, i) => {
    if (!v) return;
    const x = ["", "x", "x²", "x³"][p.length - 1 - i];
    s +=
      (s ? (v < 0 ? " − " : " + ") : v < 0 ? "−" : "") +
      (x && Math.abs(v) === 1 ? "" : Math.abs(v)) +
      x;
  });
  return s || "0";
}
export function formula(f: Curve) {
  return "y = " + (f.kind === "inv" ? f.p[0] + " / x" : expression(poly(f)));
}
export function describe(f: Curve) {
  const { axis, vertex, asym } = features(f);
  if (asym)
    return "x 不能为 0。两支曲线分别靠近渐近线 x = 0 和 y = 0，与两轴都没有交点。";
  if (f.kind === "inv") return "k = 0，图像是去掉原点的 x 轴，x 仍不能为 0。";
  const [a, b, c] = poly(f);
  const type = a
    ? `顶点 ${coord(vertex[0])}，对称轴 x = ${fmt(vertex[0].x)}，开口向${a > 0 ? "上" : "下"}。`
    : (f.kind === "quad" ? "a = 0，二次项消失。" : "") +
      (!b ? "这是水平直线。" : !c ? "这是正比例函数。" : `斜率为 ${b}。`);
  return (
    type +
    (!a && !b && !c
      ? "与 x 轴重合，经过原点。"
      : "与坐标轴的交点为 " + axis.map((p) => coord(p)).join("、") + "。")
  );
}
export function teach(pair: Curve[]) {
  const [f, g] = pair;
  if (!g)
    return {
      badge: "",
      title: f ? describe(f).split("。")[0] : "添加或显示函数，开始实验",
      details: f
        ? "再显示一个函数，就能比较它们的位置。"
        : "点击「添加函数」或列表中的眼睛。",
      points: [],
    };
  const { p, hole, delta, points, same, parallel, tangent } = analyze(f, g);
  let title = "",
    details = "两个函数的 y 相等时，就找到了公共点的横坐标。";
  if (hole) details += "只考虑 x ≠ 0，在这个范围内可以同乘 x 消去分母。";
  details += "\n整理得 " + expression(p) + " = 0。\n";
  if (same) {
    title = hole && f.kind !== g.kind ? "除原点外重合" : "两条图像重合";
    details += "在共同定义域内，每个 x 对应的两个 y 都相等。";
  } else if (parallel) {
    title = "两条直线平行";
    details += "斜率相同，纵截距不同，找不到使等式成立的 x。";
  } else {
    const count = points.length;
    title = !count
      ? "没有公共点"
      : tangent
        ? count === 2
          ? "一处相切，一处相交"
          : "两条曲线相切"
        : `相交于 ${count} 个点`;
    if (delta !== undefined) {
      const [a, b, c] = p;
      details += `把上式写成 Ax² + Bx + C = 0。\nΔ = B² − 4AC = (${b})² − 4 × (${a}) × (${c}) = ${fmt(delta, 12)}\nΔ > 0 有两个不同的根，Δ = 0 有两个相同的根，Δ < 0 没有实根。两个根相同且横坐标有效时，图像相切。`;
    } else if (p.length === 4)
      details +=
        "这个方程最高有 x³ 项。仪器用数值方法求出所有不同的实根。重复出现的根表示两条曲线在这里方向相同，即相切。";
    else if (p.length === 2)
      details +=
        "这是一个一元一次方程。两图的高度差在根的两侧变号，若根有效，图像在这里交叉。只有一个公共点不一定相切。";
    else details += "等式不能成立。";
    if (hole && p.at(-1) === 0) details += " 注意排除 x = 0。";
    if (points.some((r) => r.m === 3))
      details += " 三重根处相切，同时穿过对方。";
  }
  details +=
    "\n" +
    title +
    "。" +
    points
      .map(
        (r, i) =>
          "\n" + "ABC"[i] + "  " + coord(r, 6) + (r.m > 1 ? "  切点" : ""),
      )
      .join("");
  const badge = delta === undefined ? "" : "Δ = " + fmt(delta, 6);
  return { title, details, points, badge };
}
