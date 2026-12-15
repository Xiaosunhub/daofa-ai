// Validates daofa_bank.txt: field shape, answer legality, and stem-key collisions.
// The normalization here MIRRORS the C++ engine in daofa_ai.h (kbNormalizeStem):
//   kbNormalizeCore(keepAlnum=false) -> remove particles -> remove tails -> remove 的有/的是.
// Keeping them in sync is essential: a mismatch let a real C++ ambiguity slip through.

const fs = require('fs');
const p = require('path').join(__dirname, '..', 'knowledge', 'questions', 'daofa_bank.txt');

// Junk code points (mirrors kbIsJunk with keepAlnum=false).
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
  if ((cp >= 'A'.charCodeAt(0) && cp <= 'Z'.charCodeAt(0)) ||
      (cp >= 'a'.charCodeAt(0) && cp <= 'z'.charCodeAt(0)) ||
      (cp >= '0'.charCodeAt(0) && cp <= '9'.charCodeAt(0))) return true;
  return JUNK.has(cp);
}
function normalizeCore(s) {
  return [...s].filter(ch => !isJunk(ch.codePointAt(0))).join('');
}
const PARTICLES = ['____', '什么', '怎么', '怎样', '如何', '为何', '为什么', '为啥', '哪些', '多少', '几'];
const TAILS = ['是否正确', '是不是', '对吗', '错吗', '吗', '呢', '对', '错'];
function stemKey(s) {
  // leading numbering / question-type prefixes (matches C++ kbSplitStemAndOptions callers roughly)
  s = s.replace(/^\s*第\s*\d+\s*题\s*[:：.、]?\s*/, '');
  s = s.replace(/^\s*[（(]?\s*\d+\s*[)）]?\s*[.、．:：,，]?\s*/, '');
  s = s.replace(/^\s*(单项选择|多项选择|选择题|单选题|多选题|判断题|填空题|简答题|小题|题目|问题|请回答|请问)\s*[:：,，.、]?\s*/, '');
  let k = normalizeCore(s);
  for (const w of PARTICLES) { let pos; while ((pos = k.indexOf(w)) !== -1) k = k.slice(0, pos) + k.slice(pos + w.length); }
  for (const w of TAILS) if (k.length >= w.length && k.endsWith(w)) { k = k.slice(0, -w.length); }
  if (k.endsWith('的有')) k = k.slice(0, -2);
  if (k.endsWith('的是')) k = k.slice(0, -2);
  return k;
}
function splitAliases(stem) { return stem.split(';;').map(s => stemKey(s)).filter(Boolean); }

const lines = fs.readFileSync(p, 'utf8').split(/\r?\n/);
const entries = [], errors = [];
lines.forEach((line, i) => {
  if (!line.trim() || line.trimStart().startsWith('#')) return;
  const f = line.split('|');
  const at = `L${i + 1}`;
  if (f.length !== 5) { errors.push(`${at} 字段数=${f.length}（应为 5）: ${line.slice(0, 60)}`); return; }
  const [type, stem, optRaw, answer, note] = f;
  if (!'CMJFS'.includes(type)) { errors.push(`${at} 未知题型 ${type}`); return; }
  const opts = optRaw ? optRaw.split(';').map(s => s.trim()).filter(Boolean) : [];
  if ((type === 'C' || type === 'M') && (opts.length < 2 || opts.length > 6)) errors.push(`${at} 选项数 ${opts.length}`);
  if ((type === 'J' || type === 'F' || type === 'S') && opts.length) errors.push(`${at} 非选择题却带选项`);
  if (type === 'C' && !/^[A-F]$/.test(answer)) errors.push(`${at} 单选答案非法: ${answer}`);
  if (type === 'M' && !/^[A-F]{2,6}$/.test(answer)) errors.push(`${at} 多选答案非法: ${answer}`);
  if (type === 'J' && !['对', '错'].includes(answer)) errors.push(`${at} 判断答案非法: ${answer}`);
  if ((type === 'F' || type === 'S') && !answer.trim()) errors.push(`${at} 答案为空`);
  if ((type === 'C' || type === 'M')) {
    for (const ch of answer) {
      const idx = ch.charCodeAt(0) - 65;
      if (idx >= opts.length) errors.push(`${at} 答案字母 ${ch} 超出选项范围(${opts.length})`);
    }
  }
  if (!stem.trim()) errors.push(`${at} 题干为空`);
  entries.push({ at, type, stem, opts, answer, note, keys: splitAliases(stem) });
});

function answerText(e) {
  if (e.type === 'C' || e.type === 'M') return [...e.answer].map(ch => e.opts[ch.charCodeAt(0) - 65]).join('、');
  return e.answer;
}
const byKey = new Map();
for (const e of entries) for (const k of e.keys) {
  if (!byKey.has(k)) byKey.set(k, []);
  byKey.get(k).push(e);
}
const collisions = [], dupExact = [];
for (const [k, list] of byKey) {
  if (list.length < 2) continue;
  const answers = new Set(list.map(answerText));
  if (answers.size > 1) collisions.push({ k, list });
  else dupExact.push(k);
}
const typeCount = {};
for (const e of entries) typeCount[e.type] = (typeCount[e.type] || 0) + 1;
console.log('entries:', entries.length, 'by type:', JSON.stringify(typeCount));
console.log('errors:', errors.length);
errors.slice(0, 30).forEach(e => console.log('  !', e));
console.log('answer-changing collisions:', collisions.length);
collisions.slice(0, 30).forEach(c => console.log('  X', JSON.stringify(c.k), '=>', c.list.map(e => `${e.at}/${e.type}/${e.answer}`).join(' , ')));
console.log('harmless duplicate keys (same answer):', dupExact.length);
dupExact.slice(0, 20).forEach(k => console.log('  ~', JSON.stringify(k)));
process.exit(errors.length || collisions.length ? 1 : 0);
