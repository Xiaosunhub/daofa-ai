#!/usr/bin/env node
// 把知识库注入 web/index.html。数据源优先用结构化 JSON，兼容旧 txt：
//   knowledge/questions/daofa_bank.json  (优先) / daofa_bank.txt (回退)
//   knowledge/points/daofa_points.json   (优先) / daofa_points.txt  (回退)
//
// 注入内容：
//   const KB_RAW = `...`;          <- 题库行格式（由 JSON 或 txt 得到）
//   const KB_POINTS_RAW = `...`;   <- 知识点行格式
//   const KB_BANK_JSON = `...`;    <- 题库 JSON 原文（供「下载 JSON」）
//   const KB_POINTS_JSON = `...`;  <- 知识点 JSON 原文
//
// 用法: node build/inject_kb.js
const fs = require('fs');
const path = require('path');

const root = __dirname.replace(/[\\/]build$/, '');
const bankDir = path.join(root, 'knowledge', 'questions');
const pointsDir = path.join(root, 'knowledge', 'points');
const bankJsonPath = path.join(bankDir, 'daofa_bank.json');
const bankTxtPath = path.join(bankDir, 'daofa_bank.txt');
const pointsJsonPath = path.join(pointsDir, 'daofa_points.json');
const pointsTxtPath = path.join(pointsDir, 'daofa_points.txt');
const htmlPath = path.join(root, 'web', 'index.html');

const esc = s => String(s).replace(/\\/g, '\\\\').replace(/`/g, '\\`').replace(/\$\{/g, '\\${');

// 题库 JSON -> 行格式：题型|题干(含;;同义)|选项|答案|解析
function bankJsonToLines(doc) {
  return doc.questions.map(q =>
    [q.type, [q.stem].concat(q.aliases || []).filter(Boolean).join(';;'),
     (q.options || []).join(';'), q.answer, q.explanation || ''].join('|')
  ).join('\n');
}
// 知识点 JSON -> 行格式：主题|别名|分类|详细解析
function pointsJsonToLines(doc) {
  return doc.points.map(p =>
    [p.topic, (p.aliases || []).join(';'), p.category || '', p.detail].join('|')
  ).join('\n');
}

function loadRaw(jsonPath, txtPath, toLines) {
  if (fs.existsSync(jsonPath)) {
    const text = fs.readFileSync(jsonPath, 'utf8');
    try {
      const doc = JSON.parse(text);
      return { raw: toLines(doc), json: text, src: path.basename(jsonPath), n: (doc.questions || doc.points || []).length };
    } catch (e) {
      console.error('JSON 解析失败，回退 txt：' + jsonPath + ' -> ' + e.message);
    }
  }
  return { raw: fs.readFileSync(txtPath, 'utf8'), json: '', src: path.basename(txtPath), n: null };
}

const bank = loadRaw(bankJsonPath, bankTxtPath, bankJsonToLines);
const points = loadRaw(pointsJsonPath, pointsTxtPath, pointsJsonToLines);

let html = fs.readFileSync(htmlPath, 'utf8');

function place(html, name, value) {
  const token = '/*__' + name + '__*/';
  if (html.includes(token)) return html.replace(token, value);
  const re = new RegExp('(const ' + name + ' = `)[\\s\\S]*?(`;)');
  if (re.test(html)) return html.replace(re, (m, a, b) => a + value + b);
  console.error('未找到 ' + name + ' 的占位符或已注入模板串。');
  process.exit(1);
}

html = place(html, 'KB_RAW', esc(bank.raw));
html = place(html, 'KB_POINTS_RAW', esc(points.raw));
html = place(html, 'KB_BANK_JSON', bank.json ? esc(bank.json.trim()) : '');
html = place(html, 'KB_POINTS_JSON', points.json ? esc(points.json.trim()) : '');
fs.writeFileSync(htmlPath, html, 'utf8');

const nBank = bank.raw.split(/\r?\n/).filter(l => l.trim() && !l.trim().startsWith('#')).length;
const nPts = points.raw.split(/\r?\n/).filter(l => l.trim() && !l.trim().startsWith('#')).length;
console.log('已注入 web/index.html：题目 ' + nBank + ' 行（源 ' + bank.src + '）+ 知识点 ' + nPts + ' 行（源 ' + points.src + '）');
