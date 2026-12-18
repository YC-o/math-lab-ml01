export const keys = { line: ["k", "b"], quad: ["a", "b", "c"], inv: ["k"] };
export type Kind = keyof typeof keys;
export type Curve = {
  id: number;
  kind: Kind;
  p: number[];
  visible: boolean;
  color: string;
};
const palette = [
  "#5353e7",
  "#f05b32",
  "#009c80",
  "#b449b2",
  "#b17b00",
  "#1988cd",
];
export const steps = [1, 0.1, 0.01];
export const valid = (v: number) =>
  Number.isFinite(v) && Math.abs(v) <= 1e6 && Number(v.toFixed(6)) === v;

export class Manager {
  curves: Curve[] = [];
  serial = 0;
  active!: Curve;
  // 手选后固定分析对象。自动模式优先分析当前可见函数。
  pair: number[] = [];
  step = [1, 1, 1];
  add(
    kind: Kind,
    p = kind === "quad" ? [1, 0, 0] : kind === "line" ? [1, 1] : [2],
  ) {
    const id = ++this.serial;
    this.active = {
      id,
      kind,
      p,
      visible: true,
      color: palette[id - 1] ?? `hsl(${(id * 137.508) % 360} 65% 41%)`,
    };
    this.curves.push(this.active);
    this.pair = [];
    return this.active;
  }
  remove(f: Curve) {
    this.curves = this.curves.filter((g) => g !== f);
    if (this.active === f) this.active = this.curves[0];
    if (this.pair.includes(f.id)) this.pair = [];
  }
  focus() {
    const list = this.curves.filter((f) => f.visible);
    const fixed = this.pair.map((id) => list.find((f) => f.id === id));
    if (fixed.length === 2 && fixed.every(Boolean)) return fixed as Curve[];
    const first = this.active?.visible ? this.active : list[0];
    return first ? [first, ...list.filter((f) => f !== first).slice(0, 1)] : [];
  }
  turn(i: number, n: number) {
    const p = this.active?.p;
    if (!p || i >= p.length) return false;
    const v = +(p[i] + n * steps[this.step[i]]).toFixed(6);
    if (!valid(v)) return false;
    p[i] = v;
    return true;
  }
}
