import {
  Manager,
  keys,
  steps,
  valid,
  type Kind,
  type Curve,
} from "./manager.ts";
import { formula, teach, describe } from "./teaching.ts";
import { graphInput, knobInput } from "./input.ts";
import { View, draw } from "./renderer.ts";

const icons = {
  plus: "M5 12h14M12 5v14",
  minus: "M5 12h14",
  close: "M6 6l12 12M6 18 18 6",
  reset:
    "M12 2v4m0 12v4M2 12h4m12 0h4M12 4a8 8 0 1 0 .01 0M12 10a2 2 0 1 0 .01 0",
  help: "M12 2a10 10 0 1 0 .01 0M9 9a3 3 0 1 1 4 3q-1 .5-1 2M12 17v.1",
  eye: "M2 12Q12-4 22 12Q12 28 2 12ZM12 9a3 3 0 1 0 .01 0",
  hidden: "M3 3l18 18M9 5q7-2 13 7l-3 4M5 8l-3 4q6 9 13 7",
  trash: "M4 6h16M9 6V3h6v3M6 6l1 15h10l1-15M10 10v7m4-7v7",
  bulb: "M9 18c0-5-4-4-4-10a7 7 0 0 1 14 0c0 6-4 5-4 10zM10 21h4M12 17v-6l-2-2m2 2 2-2",
  right: "M9 5l7 7-7 7",
};
const icon = (key: keyof typeof icons) =>
  `<svg viewBox="0 0 24 24" aria-hidden="true"><path d="${icons[key]}"/></svg>`;
const get = (id: string) => document.getElementById(id)!;
const sub = (id: number) => String(id).replace(/\d/g, (d) => "₀₁₂₃₄₅₆₇₈₉"[+d]);
const nameOf = (f: Curve) => "f" + sub(f.id);
const m = new Manager(),
  view = new View();
const canvas = document.querySelector("canvas")!,
  dialog = document.querySelector("dialog")!;
const content = get("content"),
  list = get("list");
const first = m.add("quad", [0.5, 0, -2]);
m.add("line", [0.5, 1]);
m.active = first;
for (const k of ["close", "plus", "minus", "reset", "help"] as const)
  get(k).innerHTML = icon(k);
get("add").innerHTML = icon("plus") + "添加函数";
function modal(title: string, html: string) {
  dialog.querySelector("strong")!.textContent = title;
  content.innerHTML = html;
  dialog.showModal();
  dialog.scrollTop = 0;
}
get("close").onclick = () => dialog.close();
dialog.onclick = (e) => {
  if (e.target !== dialog) return;
  const r = dialog.getBoundingClientRect();
  if (
    e.clientX < r.left ||
    e.clientX > r.right ||
    e.clientY < r.top ||
    e.clientY > r.bottom
  )
    dialog.close();
};
get("help").onclick = () =>
  modal(
    "操作说明",
    `
<p>拖动图纸平移，双指捏合或滚轮缩放。准星键恢复默认视野。</p>
<p>点公式或按右侧橙色键切换函数。眼睛控制显示，列表可以上下滑动。隐藏后仍可编辑。</p>
<p>沿旋钮边缘转动，或从中心向上拖动增加、向下拖动减少。也能用滚轮或方向键。轻按切换步长，点参数输入数值。</p>
<p>点底部结论选择分析对象。黑点是公共点，空心点是坐标轴交点，彩色实点是顶点，虚线是对称轴或渐近线。0 / x 的空心原点表示该点被排除。</p>
<p>坐标为近似值。刷新恢复初始实验。电量仅作示意。</p>`,
  );
function input(i: number) {
  const f = m.active;
  modal(
    "设置参数 " + keys[f.kind][i],
    `<form><input aria-label="系数" autocomplete="off" value="${f.p[i]}"><button type="button" id="sign">切换正负号　±</button><em></em><button class="primary">确定</button></form>`,
  );
  const field = content.querySelector("input")!;
  field.focus();
  field.select();
  get("sign").onclick = () => {
    field.value = field.value.startsWith("-")
      ? field.value.slice(1)
      : "-" + field.value;
  };
  content.querySelector("form")!.onsubmit = (e) => {
    e.preventDefault();
    const s = field.value.trim().replace("−", "-");
    if (
      !/^[+-]?(?:\d+\.?\d*|\.\d+)$/.test(s) ||
      !valid(+s) ||
      (s.split(".")[1] || "").length > 6
    ) {
      content.querySelector("em")!.textContent =
        "请输入 ±1000000 以内的数，最多六位小数";
      return;
    }
    f.p[i] = +s;
    dialog.close();
    update();
  };
}
get("add").onclick = () => {
  const options: [Kind, string, number[]][] = [
    ["line", "正比例函数", [1, 0]],
    ["line", "一次函数", [1, 1]],
    ["quad", "二次函数", [1, 0, 0]],
    ["inv", "反比例函数", [2]],
  ];
  modal(
    "添加函数",
    options
      .map(
        ([, label], i) =>
          `<button>${label}<b>${["y = kx", "y = kx + b", "y = ax² + bx + c", "y = k / x"][i]}</b></button>`,
      )
      .join(""),
  );
  content.querySelectorAll("button").forEach(
    (btn, i) =>
      (btn.onclick = () => {
        m.add(options[i][0], options[i][2]);
        dialog.close();
        rows(true);
      }),
  );
};
get("next").onclick = () => {
  if (!m.curves.length) return;
  m.active = m.curves[(m.curves.indexOf(m.active) + 1) % m.curves.length];
  rows(true);
};
function rows(reveal = false) {
  get("count").textContent = String(m.curves.length);
  const old = list.scrollTop;
  list.replaceChildren();
  for (const f of m.curves) {
    const row = document.createElement("div");
    row.style.setProperty("--color", f.color);
    row.className =
      "row" + (f === m.active ? " selected" : "") + (f.visible ? "" : " off");
    row.innerHTML = `<button title="${f.visible ? "隐藏" : "显示"} ${nameOf(f)}">${icon(f.visible ? "eye" : "hidden")}</button>
      <button class="edit"><b>${nameOf(f)}</b><span>${formula(f)}</span></button>
      <button title="删除 ${nameOf(f)}">${icon("trash")}</button>`;
    const [eye, edit, del] = row.querySelectorAll("button");
    eye.onclick = () => {
      f.visible = !f.visible;
      if (m.pair.includes(f.id)) m.pair = [];
      rows();
    };
    edit.onclick = () => {
      m.active = f;
      rows();
    };
    del.onclick = () => {
      m.remove(f);
      rows(true);
    };
    list.append(row);
  }
  list.scrollTop = old;
  if (reveal)
    list.querySelector(".selected")?.scrollIntoView({ block: "nearest" });
  update();
}
let pending = false;
function redraw() {
  if (pending) return;
  pending = true;
  requestAnimationFrame(() => {
    pending = false;
    const pair = m.focus();
    draw(canvas, view, m.curves, pair, teach(pair).points);
  });
}
graphInput(canvas, view, redraw);
new ResizeObserver(() => {
  view.h = Math.round((view.w * canvas.clientHeight) / canvas.clientWidth);
  redraw();
}).observe(canvas);
get("reset").onpointerup = get("reset").onclick = () => {
  view.reset();
  redraw();
};
for (const key of ["plus", "minus"])
  get(key).onclick = () => {
    const center = { x: view.w / 2, y: view.h / 2 };
    view.move(center, center, key === "plus" ? 1.3 : 1 / 1.3);
    redraw();
  };
for (let i = 0; i < 3; i++) {
  const dial = document.createElement("div"),
    knob = document.createElement("button"),
    param = document.createElement("button");
  dial.className = "dial";
  knob.className = "knob";
  dial.append(knob);
  get("knobs").append(dial);
  get("params").append(param);
  knobInput(
    knob,
    (n) => {
      if (m.turn(i, n)) update();
    },
    () => {
      m.step[i] = (m.step[i] + 1) % 3;
      update();
    },
  );
  param.onclick = () => input(i);
}
function update() {
  const f = m.active;
  const label = list.querySelector(".selected span");
  if (label) label.textContent = formula(f);
  get("params")
    .querySelectorAll("button")
    .forEach((el, i) => {
      const k = f && keys[f.kind][i];
      const knob = document.querySelectorAll<HTMLButtonElement>(".knob")[i];
      knob.disabled = el.disabled = !k;
      knob.title = k ? "旋钮 " + k + " · 转动调节，按下切换步长" : "未启用";
      el.style.setProperty("--color", f?.color || "");
      el.innerHTML = k
        ? `<b style="font-size:${Math.min(3.95, 33 / (String(f.p[i]).length + 2))}cqw"><i>${k}</i> = ${f.p[i]}</b><span>步长 ${steps[m.step[i]]}</span>`
        : "—";
    });
  const pair = m.focus();
  const result = teach(pair);
  get("conclusion").innerHTML =
    icon("bulb") +
    "<span>" +
    pair.map(nameOf).join(" 与 ") +
    (pair.length ? "　" : "") +
    result.title +
    "</span><b>" +
    result.badge +
    "</b>" +
    icon("right");
  redraw();
}
get("conclusion").onclick = () => {
  const pair = m.focus(),
    result = teach(pair);
  const options = pair
    .map(
      (f, i) =>
        `<select aria-label="分析函数 ${i + 1}">${m.curves
          .filter((g) => g.visible)
          .map(
            (g) =>
              `<option value="${g.id}" ${g === f ? "selected" : ""}>${nameOf(g)}　${formula(g)}</option>`,
          )
          .join("")}</select>`,
    )
    .join("");
  modal(
    "实验分析",
    (pair.length === 2
      ? options +
        `<button id="auto">${m.pair.length ? "恢复自动选择" : "自动选择中 · 更改选项可固定分析"}</button>`
      : "") +
      "<h3>" +
      result.title +
      "</h3><p>" +
      result.details +
      "</p>" +
      pair
        .map(
          (f) =>
            `<h3 style="color:${f.color}">${nameOf(f)}　${formula(f)}</h3><p>${describe(f)}</p>`,
        )
        .join(""),
  );
  if (pair.length !== 2) return;
  const selects = content.querySelectorAll("select");
  selects.forEach(
    (el, i) =>
      (el.onchange = () => {
        m.pair = Array.from(selects, (s) => +s.value);
        if (m.pair[0] === m.pair[1]) m.pair[1 - i] = pair[i].id;
        update();
        get("conclusion").click();
      }),
  );
  get("auto").onclick = () => {
    m.pair = [];
    update();
    get("conclusion").click();
  };
};
rows();
