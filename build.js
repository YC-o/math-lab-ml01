import { build } from "esbuild";
import { mkdirSync, readFileSync, writeFileSync } from "node:fs";
const js = await build({
  entryPoints: ["src/ui.ts"],
  bundle: true,
  write: false,
  target: "es2020",
});
const read = (name) => readFileSync("src/" + name, "utf8");
mkdirSync("dist", { recursive: true });
writeFileSync(
  "dist/index.html",
  read("screen.html")
    .replace("/*STYLE*/", () => read("style.css"))
    .replace("/*APP*/", () => js.outputFiles[0].text),
);
