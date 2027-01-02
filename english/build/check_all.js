#!/usr/bin/env node
// 英语知识库全链路校验：JSON / txt / 网页内嵌数据一致性 + 结构 + 输出规则
const fs = require('fs');
const path = require('path');
const root = path.dirname(__dirname);
const bankJson = JSON.parse(fs.readFileSync(path.join(root, 'knowledge/questions/english_bank.json'), 'utf8'));
const ptsJson = JSON.parse(fs.readFileSync(path.join(root, 'knowledge/points/english_points.json'), 'utf8'));
const bankTxtLines = fs.readFileSync(path.join(root, 'knowledge/questions/english_bank.txt'), 'utf8')
  .split(/\r?\n/).filter(l => l.trim() && !l.trim().startsWith('#'));
const ptsTxtLines = fs.readFileSync(path.join(root, 'knowledge/points/english_points.txt'), 'utf8')
  .split(/\r?\n/).filter(l => l.trim() && !l.trim().startsWith('#'));
const html = fs.readFileSync(path.join(root, 'index.html'), 'utf8');

function extract(name) {
  const m = html.match(new RegExp('const ' + name + ' = `([\\s\\S]*?)`;'));
  if (!m) throw new Error('网页缺少常量 ' + name);
  return new Function('return `' + m[1] + '`')();
}

function bankToLines(doc) {
  return doc.questions.map(q => [q.type, [q.stem].concat(q.aliases || []).filter(Boolean).join(';;'),
    (q.options || []).join(';'), q.answer, q.explanation || ''].join('|'));
}
function ptsToLines(doc) {
  return doc.points.map(p => [p.topic, (p.aliases || []).join(';'), p.category || '', p.detail].join('|'));
}

let fails = 0;
function check(name, cond, msg) {
  if (cond) console.log('PASS  ' + name);
  else { fails++; console.log('FAIL  ' + name + (msg ? '  ' + msg : '')); }
}

const bLines = bankToLines(bankJson);
const pLines = ptsToLines(ptsJson);
check('bank-txt-roundtrip', bLines.join('\n') === bankTxtLines.join('\n'));
check('points-txt-roundtrip', pLines.join('\n') === ptsTxtLines.join('\n'));
check('web-KB_RAW', extract('KB_RAW') === bLines.join('\n'));
check('web-KB_POINTS_RAW', extract('KB_POINTS_RAW') === pLines.join('\n'));
check('web-KB_BANK_JSON', JSON.parse(extract('KB_BANK_JSON')).questions.length === bankJson.questions.length);
check('web-KB_POINTS_JSON', JSON.parse(extract('KB_POINTS_JSON')).points.length === ptsJson.points.length);
check('web-title', html.includes('<title>英语智能体</title>'));
check('web-no-old-brand', !html.includes('道法'));

// 结构校验
const qs = bankJson.questions;
const ps = ptsJson.points;
check('bank-count-meta', bankJson.meta.count === qs.length);
check('points-count-meta', ptsJson.meta.count === ps.length);
check('unique-stems', new Set(qs.map(q => q.stem)).size === qs.length);
check('unique-topics', new Set(ps.map(p => p.topic)).size === ps.length);
check('C-options-4-and-answer', qs.filter(q => q.type === 'C').every(q => q.options.length === 4 && /^[ABCD]$/.test(q.answer)));
check('M-options-4-and-answer', qs.filter(q => q.type === 'M').every(q => q.options.length === 4 && q.answer.length >= 2 && /^[ABCD]+$/.test(q.answer)));
check('J-answer-valid', qs.filter(q => q.type === 'J').every(q => q.answer === '对' || q.answer === '错'));
check('F-S-explanation-has-answer', qs.filter(q => q.type === 'F' || q.type === 'S').every(q => q.explanation.includes('答案：') || q.explanation.includes('解析：')));
check('all-explanations-detailed', qs.every(q => q.explanation.length >= 20));
check('all-points-detailed', ps.every(p => p.detail.length >= 40));
check('all-stages-covered', ['小学', '初中', '高中', '大学'].every(s => ps.some(p => p.category.startsWith(s))));

// 题型覆盖与统计
const byType = {};
for (const q of qs) byType[q.type] = (byType[q.type] || 0) + 1;
const byStage = {};
for (const p of ps) { const s = p.category.split('·')[0]; byStage[s] = (byStage[s] || 0) + 1; }
console.log('\n题库:', qs.length, byType);
console.log('知识点:', ps.length, byStage);

console.log('\n失败数:', fails);
process.exit(fails ? 1 : 0);
