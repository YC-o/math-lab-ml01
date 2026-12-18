import type { View } from "./renderer.ts";
import type { Point } from "./math.ts";
export function graphInput(
  canvas: HTMLCanvasElement,
  v: View,
  redraw: () => void,
) {
  const fingers = new Map<number, Point>();
  function local(e: MouseEvent) {
    const r = canvas.getBoundingClientRect();
    return {
      x: ((e.clientX - r.left) * v.w) / r.width,
      y: ((e.clientY - r.top) * v.h) / r.height,
    };
  }
  function gesture() {
    const [a, b = a] = fingers.values();
    return {
      x: (a.x + b.x) / 2,
      y: (a.y + b.y) / 2,
      d: Math.hypot(a.x - b.x, a.y - b.y),
    };
  }
  canvas.onpointerdown = (e) => {
    if (fingers.size >= 2) return;
    canvas.setPointerCapture(e.pointerId);
    fingers.set(e.pointerId, local(e));
  };
  canvas.onpointermove = (e) => {
    if (!fingers.has(e.pointerId)) return;
    const before = gesture();
    fingers.set(e.pointerId, local(e));
    const after = gesture();
    v.move(before, after, before.d && after.d ? after.d / before.d : 1);
    redraw();
  };
  canvas.onlostpointercapture =
    canvas.onpointerup =
    canvas.onpointercancel =
      (e) => {
        fingers.delete(e.pointerId);
      };
  canvas.onwheel = (e) => {
    e.preventDefault();
    v.move(
      local(e),
      local(e),
      Math.exp(-e.deltaY * (e.deltaMode ? 0.04 : 0.0015)),
    );
    redraw();
  };
}
export function knobInput(
  el: HTMLButtonElement,
  turn: (n: number) => void,
  press: () => void,
) {
  let id = -1,
    angle = 0,
    amount = 0,
    moved = false,
    x = 0,
    y = 0,
    linear = false,
    rotation = 0;
  function polar(e: PointerEvent) {
    const r = el.getBoundingClientRect();
    return Math.atan2(
      e.clientY - r.top - r.height / 2,
      e.clientX - r.left - r.width / 2,
    );
  }
  function tick(n: number) {
    rotation += n * 15;
    el.style.setProperty("--deg", rotation + "deg");
    turn(n);
  }
  el.onpointerdown = (e) => {
    if (id !== -1 || el.disabled) return;
    id = e.pointerId;
    el.setPointerCapture(id);
    angle = polar(e);
    x = e.clientX;
    y = e.clientY;
    amount = 0;
    moved = false;
    const r = el.getBoundingClientRect();
    linear =
      Math.hypot(x - r.left - r.width / 2, y - r.top - r.height / 2) <
      r.width * 0.29;
  };
  el.onpointermove = (e) => {
    if (id !== e.pointerId) return;
    if (!moved && Math.hypot(e.clientX - x, e.clientY - y) < 4) return;
    moved = true;
    const a = polar(e),
      d = a - angle;
    amount += linear
      ? (y - e.clientY + e.clientX - x) / 10
      : (Math.atan2(Math.sin(d), Math.cos(d)) * 12) / Math.PI;
    angle = a;
    x = e.clientX;
    y = e.clientY;
    const n = Math.trunc(amount);
    if (n) {
      amount -= n;
      tick(n);
    }
  };
  el.onpointerup = (e) => {
    if (e.pointerId === id) {
      id = -1;
      if (!moved) press();
    }
  };
  el.onlostpointercapture = el.onpointercancel = (e) => {
    if (e.pointerId === id) id = -1;
  };
  el.onclick = (e) => {
    if (e.detail === 0) press();
  };
  el.onwheel = (e) => {
    if (!el.disabled) {
      e.preventDefault();
      tick(-Math.sign(e.deltaY));
    }
  };
  el.onkeydown = (e) => {
    if (e.key.startsWith("Arrow")) {
      e.preventDefault();
      tick(["ArrowRight", "ArrowUp"].includes(e.key) ? 1 : -1);
    }
  };
}
