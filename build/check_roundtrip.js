#!/usr/bin/env node
// 校验 txt <-> JSON 往返无损：数据行一一对应、字段完全一致（注释行忽略）。
// 用法: node build/check_roundtrip.js
const fs = require('fs');
const path = require('path');
const root = __dirname.replace(/[\\/]build$/, '');
const P = (...a) => path.join(root, ...a);

function dataLines(p) {
  return fs.readFileSync(p, 'utf8').replace(/^\uFEFF/, '').split(/\r?\n/)
    .map(l => l.trim()).filter(l => l && !l.startsWith('#'));
}
function bankToLines(doc) {
  return doc.questions.map(q =>
    [q.type, [q.stem].concat(q.aliases || []).filter(Boolean).join(';;'),
     (q.options || []).join(';'), q.answer, q.explanation || ''].join('|'));
}
function pointsToLines(doc) {
  return doc.points.map(p =>
    [p.topic, (p.aliases || []).join(';'), p.category || '', p.detail].join('|'));
}

let bad = 0;
function cmp(name, got, want) {
  if (got.length !== want.length) {
    console.log('FAIL', name, 'length', got.length, '!=', want.length); bad++; return;
  }
  for (let i = 0; i < got.length; i++) {
    if (got[i] !== want[i]) {
      console.log('FAIL', name, 'line', i, '\n  got :', got[i].slice(0, 100), '\n  want:', want[i].slice(0, 100));
      bad++;
    }
  }
  if (!bad) console.log('PASS', name, got.length, '行一致');
}

cmp('题库 txt <-> json',
  dataLines(P('knowledge', 'questions', 'daofa_bank.txt')),
  bankToLines(JSON.parse(fs.readFileSync(P('knowledge', 'questions', 'daofa_bank.json'), 'utf8'))));
cmp('知识点 txt <-> json',
  dataLines(P('knowledge', 'points', 'daofa_points.txt')),
  pointsToLines(JSON.parse(fs.readFileSync(P('knowledge', 'points', 'daofa_points.json'), 'utf8'))));

console.log(bad ? ('\n' + bad + ' 处不一致') : '\n往返无损');
process.exit(bad ? 1 : 0);
