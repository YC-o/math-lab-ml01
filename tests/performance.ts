import { draw, View } from "../src/renderer.ts";
import { Manager, type Kind } from "../src/manager.ts";
const canvas = document.createElement("canvas");
const v = new View();
for (const n of [10, 100, 500, 1000]) {
  const m = new Manager();
  for (let i = 0; i < n; i++) {
    const kind: Kind = i % 3 === 0 ? "line" : i % 3 === 1 ? "quad" : "inv";
    const f = m.add(kind);
    f.p[0] = +(Math.sin(i) * 3).toFixed(5);
    if (kind !== "inv") f.p[1] = +(Math.cos(i) * 3).toFixed(5);
  }
  const times = [];
  for (let i = 0; i < 13; i++) {
    v.x += 0.01;
    const start = performance.now();
    draw(canvas, v, m.curves, m.focus(), []);
    canvas.getContext("2d")!.getImageData(1, 1, 1, 1);
    if (i >= 2) times.push(performance.now() - start);
  }
  console.log(n, times.sort((a, b) => a - b)[5].toFixed(1));
}
