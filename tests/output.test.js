import { execFileSync } from "node:child_process";
import { mkdtemp, rm } from "node:fs/promises";
import { tmpdir } from "node:os";
import { join } from "node:path";
import test from "node:test";

test("GPIO18 starts low, switches mode and counts only rising edges", async (t) => {
  const dir = await mkdtemp(join(tmpdir(), "stamp-output-"));
  t.after(() => rm(dir, { recursive: true, force: true }));
  const src = "projects/stamp-p4x-hello";
  const binary = join(dir, "output");
  execFileSync("cc", [
    "-std=c11", "-Wall", "-Wextra", "-Werror", "-I", src,
    "tests/output.c", join(src, "output.c"), "-o", binary,
  ]);
  execFileSync(binary);
});
