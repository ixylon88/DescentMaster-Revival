"use strict";

// Asset-free test: WEAPONS.md remains the single source of truth, while the
// deterministic 78-column ASCII copy preserves every table cell.
const assert = require("node:assert/strict");
const fs = require("node:fs");
const path = require("node:path");
const {renderWeaponsText} = require("../tools/render_weapons_text.js");

const root = path.resolve(__dirname, "..");
const md = fs.readFileSync(path.join(root, "WEAPONS.md"), "utf8");
const txt = fs.readFileSync(path.join(root, "WEAPONS.txt"), "utf8");
const output = renderWeaponsText(md, 78);
assert.equal(txt, output.text, "Regenerate WEAPONS.txt from WEAPONS.md");
assert.ok(txt.length > 50000);
assert.ok(output.entryCount >= 300, "The weapon and history tables must not be lost");
assert.ok(output.tableCount >= 10);

const lines = txt.trimEnd().split("\n");
assert.ok(lines.every(s => s.length <= 78), "Every DOS line must fit 78 columns");
assert.ok(lines.every(s => /^[\x00-\x7f]*$/.test(s)), "7-bit ASCII only");
assert.ok(!txt.includes("\r"), "Repository text uses LF; packaging creates CRLF");
assert.ok(!/^\s*\|.*\|\s*$/m.test(txt), "No raw Markdown tables");
assert.ok(!/^#{1,6} /m.test(txt), "No Markdown headings");
assert.ok(!txt.includes("```") && !txt.includes("$$"), "No Markdown code/math markers");
assert.ok(!txt.includes("\\text{"), "D2 formula must be readable in DOS");

const tableRowCount = md.split("\n").filter(line => /^\| /.test(line) &&
  !/^\|\s*:?-{2,}/.test(line) && !/^\|\s*(Raw|Projectile|Original reference|Edition|Table|Version|Name|File|Rohwert)/i.test(line)).length;
assert.ok(tableRowCount >= output.entryCount - output.tableCount,
  "Most Markdown table data rows must appear in the plain text");

for (const fact of [
  "D1 Registered", "D1 Shareware", "D2 Registered", "D2 Demo",
  "Boss mega missile", "Robot gauss bullet", "Green plasma ball",
  "Raw values 4+ : projectile ID = raw value + 26",
  "not configured in Demo; configured in Registered",
  "Original Descent Master 2.0 names",
  "What changed between D1 Shareware Demo 1.4 and D1 Registered?"
]) {
  assert.ok(txt.includes(fact), "Missing source detail: " + fact);
}

// Deliberately change prose without regenerating to verify stale output fails.
assert.notEqual(renderWeaponsText(md.replace("Independent, read-only",
  "Updated, read-only"), 78).text, txt);

console.log("PASS: WEAPONS.txt is complete, synchronized, ASCII and <=78 columns");
