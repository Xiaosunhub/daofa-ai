#!/usr/bin/env node
// 给题库自动补「同义问法」别名：
//   题干归一化后以「是 / 有 / 为 / 包括」结尾时，去掉尾词得到的短问法
//   （例如「我国的根本政治制度是____」→ 别名「我国的根本政治制度」）
//   仅当该短问法不与任何已有键冲突时才写入 aliases，保证不改变任何答案。
// 幂等：重复运行不会重复添加。
// 用法: node build/add_aliases.js
const fs = require('fs');
const path = require('path');

const p = path.join(__dirname, '..', 'knowledge', 'questions', 'daofa_bank.json');
const doc = JSON.parse(fs.readFileSync(p, 'utf8'));
const questions = doc.questions || [];

// —— 与 check_bank.js / daofa_ai.h kbNormalizeStem 同源的归一化 ——
const JUNK = new Set([
  0xA0, 0x3000,
  0x21,0x22,0x23,0x24,0x25,0x26,0x27,0x28,0x29,0x2A,0x2B,0x2C,0x2D,0x2E,0x2F,
  0x3A,0x3B,0x3C,0x3D,0x3E,0x3F,0x40,0x5B,0x5C,0x5D,0x5E,0x5F,0x60,0x7B,0x7C,0x7D,0x7E,
  0x3002,0xFF0C,0x3001,0xFF1F,0xFF01,0xFF1B,0xFF1A,0x201C,0x201D,0x2018,0x2019,
  0xFF08,0xFF09,0x3010,0x3011,0x300A,0x300B,0x3008,0x3009,0x300C,0x300D,0x300E,0x300F,
  0x2026,0x2014,0xFF5E,0xB7,0x2013,0x2015
]);
function isJunk(cp) {
  if (cp <= 0x20) return true;
  if (cp === 0xA0 || cp === 0x3000) return true;
  if ((cp >= 65 && cp <= 90) || (cp >= 97 && cp <= 122) || (cp >= 48 && cp <= 57)) return true;
  return JUNK.has(cp);
}
function normalizeCore(s) { return [...s].filter(ch => !isJunk(ch.codePointAt(0))).join(''); }
const PARTICLES = ['____', '什么', '怎么', '怎样', '如何', '为何', '为什么', '为啥', '哪些', '多少', '几'];
const TAILS = ['是否正确', '是不是', '对吗', '错吗', '吗', '呢', '对', '错'];
function stemKey(s) {
  s = s.replace(/^\s*第\s*\d+\s*题\s*[:：.、]?\s*/, '');
  s = s.replace(/^\s*[（(]?\s*\d+\s*[)）]?\s*[.、．:：,，]?\s*/, '');
  s = s.replace(/^\s*(单项选择|多项选择|选择题|单选题|多选题|判断题|填空题|简答题|小题|题目|问题|请回答|请问)\s*[:：,，.、]?\s*/, '');
  let k = normalizeCore(s);
  for (const w of PARTICLES) { let pos; while ((pos = k.indexOf(w)) !== -1) k = k.slice(0, pos) + k.slice(pos + w.length); }
  for (const w of TAILS) if (k.length >= w.length && k.endsWith(w)) k = k.slice(0, -w.length);
  if (k.endsWith('的有')) k = k.slice(0, -2);
  if (k.endsWith('的是')) k = k.slice(0, -2);
  return k;
}
const SUFFIXES = ['包括', '是', '有', '为'];

// 已有全部键（题干 + 别名），以及每个键对应的答案签名
const keys = new Set();
const sig = new Map();
function register(k, q) {
  if (!k) return;
  keys.add(k);
  if (!sig.has(k)) sig.set(k, new Set());
  sig.get(k).add(q.type + '|' + q.answer);
}
for (const q of questions) {
  register(stemKey(q.stem), q);
  for (const a of (q.aliases || [])) register(stemKey(a), q);
}

let added = 0, skipped = 0;
for (const q of questions) {
  const k = stemKey(q.stem);
  let r = k;
  for (const w of SUFFIXES) {
    if (r.endsWith(w)) { r = r.slice(0, r.length - w.length); break; }
  }
  if (!r || r === k || r.length < 4) continue;
  // 截断后语义不完整的尾巴（如「…不包括」→「…不」「…主要是」→「…主要」）直接跳过
  if (/[不非无未没]$/.test(r) || r.endsWith('主要') || r.endsWith('要') || r.endsWith('的')) { skipped++; continue; }
  if (keys.has(r)) { skipped++; continue; }
  if (!Array.isArray(q.aliases)) q.aliases = [];
  if (q.aliases.includes(r)) continue;
  q.aliases.push(r);
  register(r, q);
  added++;
}

fs.writeFileSync(p, JSON.stringify(doc, null, 2) + '\n', 'utf8');
console.log('新增别名:', added, '| 因冲突跳过:', skipped, '| 带别名题目:', questions.filter(q => (q.aliases || []).length).length, '/', questions.length);
