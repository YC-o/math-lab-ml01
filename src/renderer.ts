import type { Curve } from "./manager.ts";
import { features, value, type Point } from "./math.ts";
import { coord, fmt } from "./teaching.ts";
export class View {
  w = 480;
  h = 430;
  scale = 44;
  x = 0;
  y = 0.75;
  reset() {
    this.scale = 44;
    this.x = 0;
    this.y = 0.75;
  }
  move(from: Point, to: Point, factor = 1) {
    const s = Math.max(0.05, Math.min(5000, this.scale * factor));
    this.x += (from.x - this.w / 2) / this.scale - (to.x - this.w / 2) / s;
    this.y -= (from.y - this.h / 2) / this.scale - (to.y - this.h / 2) / s;
    this.scale = s;
  }
}
export function draw(
  canvas: HTMLCanvasElement,
  v: View,
  all: Curve[],
  pair: Curve[],
  points: Point[],
) {
  const c = canvas.getContext("2d")!;
  const w = v.w,
    h = v.h,
    s = v.scale;
  if (canvas.width !== w * 2 || canvas.height !== h * 2) {
    canvas.width = w * 2;
    canvas.height = h * 2;
  }
  c.setTransform(2, 0, 0, 2, 0, 0);
  c.clearRect(0, 0, w, h);
  const ox = w / 2 - v.x * s,
    oy = h / 2 + v.y * s;
  const X = (x: number) => ox + x * s,
    Y = (y: number) => oy - y * s;
  function line(x: number, y: number, a: number, b: number) {
    c.beginPath();
    c.moveTo(x, y);
    c.lineTo(a, b);
    c.stroke();
  }
  const base = 10 ** Math.floor(Math.log10(42 / s));
  const u = [1, 2, 5, 10].map((n) => base * n).find((n) => n * s >= 41)!;
  c.font = "14px Arial";
  c.fillStyle = "#687184";
  c.textAlign = "center";
  c.textBaseline = "middle";
  for (const vertical of [true, false]) {
    const o = vertical ? ox : oy,
      end = vertical ? w : h;
    for (
      let i = Math.ceil((-2 * o) / (s * u));
      i <= ((end - o) * 2) / (s * u);
      i++
    ) {
      const d = o + (i * u * s) / 2;
      c.strokeStyle = i % 2 ? "#f0f2f7" : "#e1e5ed";
      c.lineWidth = 1;
      if (vertical) line(d, 0, d, h);
      else line(0, d, w, d);
      if (i % 2 || !i || d < 11 || d > end - 21) continue;
      if (vertical)
        c.fillText(
          fmt((i * u) / 2),
          d,
          Math.max(12, Math.min(h - 12, oy + 16)),
        );
      else
        c.fillText(
          fmt((-i * u) / 2),
          Math.max(18, Math.min(w - 20, ox - 17)),
          d,
        );
    }
  }
  const ink = "#343c50";
  c.strokeStyle = ink;
  c.fillStyle = ink;
  c.lineWidth = 1.4;
  line(0, oy, w, oy);
  line(ox, h, ox, 0);
  for (const [x, y, d] of [
    [w - 4, oy, 0],
    [ox, 4, -Math.PI / 2],
  ]) {
    c.save();
    c.translate(x, y);
    c.rotate(d);
    c.beginPath();
    c.moveTo(0, 0);
    c.lineTo(-9, -4);
    c.lineTo(-9, 4);
    c.fill();
    c.restore();
  }
  c.fillText("0", ox - 13, oy + 16);
  c.font = "italic 18px Georgia";
  c.fillText("x", w - 14, oy - 15);
  c.fillText("y", ox + 16, 16);
  const at = (p: Point) => [X(p.x), Y(p.y)];
  const focus = pair.map((f) => ({ f, ...features(f) }));
  c.setLineDash([6, 6]);
  c.lineWidth = 1.7;
  for (const { f, vertex, asym } of focus) {
    c.strokeStyle = f.color + "";
    if (vertex.length) line(X(vertex[0].x), 0, X(vertex[0].x), h);
    if (asym) {
      line(ox, 0, ox, h);
      line(0, oy, w, oy);
    }
  }
  c.setLineDash([]);
  for (const f of all) {
    if (!f.visible) continue;
    c.strokeStyle = f.color;
    c.lineWidth = pair.includes(f) ? 3.4 : 2.4;
    c.lineJoin = "round";
    if (f.kind === "inv") {
      // 两支分别裁剪到可见范围。用几何间隔采样，靠近渐近线时自动加密。
      for (const sign of [-1, 1]) {
        const k = sign * f.p[0] * s * s;
        const near = k > 0 ? oy : h - oy;
        const far = k > 0 ? oy - h : -oy;
        if (k && near <= 0) continue;
        const min = Math.max(
          sign > 0 ? -ox : ox - w,
          k ? Math.abs(k) / near : 6,
        );
        const max = Math.min(
          sign > 0 ? w - ox : ox,
          k && far > 0 ? Math.abs(k) / far : Infinity,
        );
        if (min >= max) continue;
        c.beginPath();
        for (let d = min; ;) {
          const y = k / d;
          c.lineTo(ox + sign * d, oy - y);
          if (d >= max) break;
          // 相邻弦段的纵向误差控制在约 0.25 像素以内
          const next = d + d / Math.sqrt(Math.max(1, Math.abs(y)));
          if (next <= d) break;
          d = Math.min(max, next);
        }
        c.stroke();
      }
    } else {
      // 二次贝塞尔曲线可以精确表示抛物线。仅绘制可见区内的弧段。
      const a = f.kind === "quad" ? f.p[0] : 0;
      const atX = (x: number) => Y(value(f, (x - ox) / s));
      const cuts = [0, w];
      if (a) {
        const vx = X(-f.p[1] / (2 * a));
        const vy = atX(vx);
        for (const edge of [-4, h + 4]) {
          const offset = Math.sqrt(((vy - edge) * s) / a);
          for (const x of [vx - offset, vx + offset])
            if (x > 0 && x < w) cuts.push(x);
        }
        cuts.sort((x, y) => x - y);
      }
      c.beginPath();
      for (let i = 1; i < cuts.length; i++) {
        const l = cuts[i - 1],
          r = cuts[i],
          mid = (l + r) / 2;
        const y0 = atX(l),
          y1 = atX(r),
          ym = atX(mid);
        if (a && (ym < -4 || ym > h + 4)) continue;
        c.moveTo(l, y0);
        if (a) c.quadraticCurveTo(mid, 2 * ym - (y0 + y1) / 2, r, y1);
        else c.lineTo(r, y1);
      }
      c.stroke();
    }
  }
  function dot(p: Point, color: string, r: number, fill = "white") {
    const [x, y] = at(p);
    c.beginPath();
    c.arc(x, y, r, 0, Math.PI * 2);
    c.fillStyle = fill;
    c.fill();
    c.strokeStyle = color;
    c.lineWidth = 2.3;
    c.stroke();
  }
  for (const { f, axis, vertex } of focus) {
    axis.forEach((p) => dot(p, f.color, 4));
    vertex.forEach((p) => dot(p, "white", 6, f.color));
    if (f.kind === "inv" && !f.p[0]) dot({ x: 0, y: 0 }, f.color, 5);
  }
  c.font = "600 15px Arial";
  points.forEach((p, i) => {
    const [x, y] = at(p);
    if (x < 0 || x > w || y < 0 || y > h) return;
    dot(p, "white", 7, ink);
    const label = "ABC"[i] + "  " + coord(p, 2);
    const width = c.measureText(label).width + 18;
    const left = Math.max(
      4,
      Math.min(w - width - 4, x + (x < w / 2 ? -width - 10 : 10)),
    );
    const top = y < 42 || (x > w / 2 && y < h - 45) ? y + 10 : y - 39;
    c.beginPath();
    c.roundRect(left, top, width, 28, 8);
    c.fillStyle = "white";
    c.fill();
    c.lineWidth = 1;
    c.strokeStyle = "#d2d8e4";
    c.stroke();
    c.fillStyle = ink;
    c.fillText(label, left + width / 2, top + 15);
  });
}
