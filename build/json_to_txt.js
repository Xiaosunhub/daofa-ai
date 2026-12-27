#!/usr/bin/env node
// JSON -> txt：把结构化 JSON 知识库转回等价的纯文本格式（兼容旧工具）。
//   knowledge/questions/daofa_bank.json -> daofa_bank.txt
//   knowledge/points/daofa_points.json  -> daofa_points.txt
// 转换规则与 build/txt_to_json.js 互逆；重写时按原位置保留 # 注释行（分节标题等），
// 做到真正无损往返。可用 build/check_roundtrip.js 验证。
//
// 用法: node build/json_to_txt.js
const fs = require('fs');
const path = require('path');

const root = __dirname.replace(/[\\/]build$/, '');
const bankJson = path.join(root, 'knowledge', 'questions', 'daofa_bank.json');
const bankTxt = path.join(root, 'knowledge', 'questions', 'daofa_bank.txt');
const pointsJson = path.join(root, 'knowledge', 'points', 'daofa_points.json');
const pointsTxt = path.join(root, 'knowledge', 'points', 'daofa_points.txt');

function readLines(p) {
  return fs.existsSync(p) ? fs.readFileSync(p, 'utf8').replace(/^\uFEFF/, '').split(/\r?\n/) : [];
}
// 收集原 txt 中的注释行，按「在第 n 条数据行之前出现」分块
function collectComments(lines) {
  const blocks = new Map();
  let idx = 0, pending = [];
  for (const line of lines) {
    const t = line.trim();
    if (t.startsWith('#') || !t) { pending.push(line); continue; }  // 注释与空行都按位置保留
    if (!blocks.has(idx)) blocks.set(idx, []);
    (blocks.get(idx) || []).push(...pending);
    pending = [];
    idx++;
  }
  if (pending.length) {
    if (!blocks.has(idx)) blocks.set(idx, []);
    blocks.get(idx).push(...pending);
  }
  return blocks;
}
function emit(linesOut, blocks, idx) {
  (blocks.get(idx) || []).forEach(c => linesOut.push(c));
}
// 写文件前去掉尾部空行：避免每运行一次就多累积一个空行
function writeLines(p, lines) {
  while (lines.length && String(lines[lines.length - 1]).trim() === '') lines.pop();
  fs.writeFileSync(p, lines.join('\n') + '\n', 'utf8');
}

// ---------- 题库 ----------
const bankBlocks = collectComments(readLines(bankTxt));
const bank = JSON.parse(fs.readFileSync(bankJson, 'utf8'));
const bankLines = [];
bank.questions.forEach((q, i) => {
  emit(bankLines, bankBlocks, i);
  bankLines.push([q.type,
    [q.stem].concat(q.aliases || []).filter(Boolean).join(';;'),
    (q.options || []).join(';'), q.answer, q.explanation || ''].join('|'));
});
emit(bankLines, bankBlocks, bank.questions.length);
writeLines(bankTxt, bankLines);

// ---------- 知识点 ----------
const pointBlocks = collectComments(readLines(pointsTxt));
const points = JSON.parse(fs.readFileSync(pointsJson, 'utf8'));
const pointLines = [];
points.points.forEach((p, i) => {
  emit(pointLines, pointBlocks, i);
  pointLines.push([p.topic, (p.aliases || []).join(';'), p.category || '', p.detail].join('|'));
});
emit(pointLines, pointBlocks, points.points.length);
writeLines(pointsTxt, pointLines);

console.log('已生成:', path.relative(root, bankTxt), '-', bank.questions.length, '题');
console.log('已生成:', path.relative(root, pointsTxt), '-', points.points.length, '条知识点');
