#!/usr/bin/env node
'use strict';
const fs = require('fs');
const path = require('path');
const root = path.resolve(__dirname, '..', '..');
const dir = path.join(root, 'english', 'knowledge', 'vocab');
const core = JSON.parse(fs.readFileSync(path.join(dir, 'english_vocab.json'), 'utf8'));
const all = JSON.parse(fs.readFileSync(path.join(dir, 'english_vocab_all.json'), 'utf8'));
const html = fs.readFileSync(path.join(root, 'english', 'vocab.html'), 'utf8');
const txt = fs.readFileSync(path.join(dir, 'english_vocab.txt'), 'utf8');

let pass = 0, fail = 0;
function check(cond, name, info) {
  if (cond) { pass++; console.log('PASS  ' + name); }
  else { fail++; console.log('FAIL  ' + name + (info ? '  ' + info : '')); }
}

check(core.meta.coreCount === core.words.length, 'meta-coreCount', `${core.meta.coreCount} vs ${core.words.length}`);
check(all.meta.count === all.words.length, 'meta-allWordCount', `${all.meta.count} vs ${all.words.length}`);
check(core.words.length >= 40000, 'core-scale', String(core.words.length));
check(all.words.length >= 370000, 'all-scale', String(all.words.length));

const wordRe = /^[a-z][a-z'-]{0,45}$/;
const coreSet = new Set();
let badWord = 0, badDef = 0;
for (const e of core.words) {
  if (!wordRe.test(e.w)) badWord++;
  if (!e.d || !e.d.trim()) badDef++;
  coreSet.add(e.w);
}
check(badWord === 0, 'core-word-format', String(badWord));
check(badDef === 0, 'core-definition', String(badDef));
check(coreSet.size === core.words.length, 'core-no-duplicate', `${coreSet.size} vs ${core.words.length}`);

const allSet = new Set(all.words);
check(allSet.size === all.words.length, 'all-no-duplicate', `${allSet.size} vs ${all.words.length}`);
check([...coreSet].every(w => allSet.has(w)), 'core-subset-of-all');

// 分级覆盖
const levels = core.meta.levels || {};
for (const lv of ['初中', '高中', 'CET4', 'CET6', '考研', 'IELTS', 'TOEFL', 'GRE', '柯林斯']) {
  check((levels[lv] || 0) > 1000, 'level-' + lv, String(levels[lv] || 0));
}
// 代表性词汇
const picks = ['abandon', 'ability', 'phenomenon', 'ubiquitous', 'the', 'international'];
for (const w of picks) {
  check(coreSet.has(w), 'word-' + w);
}

// txt 行数一致（不含注释）
const txtLines = txt.split(/\r?\n/).filter(l => l && l[0] !== '#');
check(txtLines.length === core.words.length, 'txt-sync', `${txtLines.length} vs ${core.words.length}`);

// HTML 内嵌数据与 JSON 一致
const m = html.match(/const VOCAB_DATA=(\{.*?\});\n\(function\(\)/s);
check(!!m, 'html-embedded-data');
if (m) {
  const data = JSON.parse(m[1]);
  check(data.core.length === core.words.length, 'html-core-sync', `${data.core.length} vs ${core.words.length}`);
  check(data.all.split('\n').length === all.words.length, 'html-all-sync');
  check(data.meta.coreCount === core.meta.coreCount, 'html-meta-sync');
  check(!html.includes('</script>') || html.indexOf('</script>') > html.indexOf('const VOCAB_DATA=') + m[1].length, 'html-script-safe');
  check(html.includes('英语全词库 · 单词智能体'), 'html-title');
  check(html.includes('data-theme'), 'html-theme');
  check(html.includes('speechSynthesis'), 'html-speak');
}
console.log(`\n结果：${pass} PASS / ${fail} FAIL`);
process.exit(fail ? 1 : 0);
