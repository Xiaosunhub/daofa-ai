#!/usr/bin/env node
// 把两个纯文本知识库转成结构化 JSON（权威数据源）：
//   knowledge/questions/daofa_bank.txt -> knowledge/questions/daofa_bank.json
//   knowledge/points/daofa_points.txt  -> knowledge/points/daofa_points.json
//
// txt 行格式（见各文件头注释）：
//   题库  题型|题干|选项|答案|解析        （选项用 ; 分隔；同义题干用 ;; 分隔）
//   知识点 主题|别名|分类|详细解析         （别名用 ; 分隔）
//
// JSON 结构：
//   bank.json  -> { meta:{...}, questions:[{type,stem,aliases,options,answer,explanation}, ...] }
//   points.json -> { meta:{...}, points:[{topic,aliases,category,detail}, ...] }
// 其中 stem 中的 ;; 同义题干被拆到 aliases 数组，stem 保留主题干。
//
// 用法: node build/txt_to_json.js
const fs = require('fs');
const path = require('path');

const root = __dirname.replace(/[\\/]build$/, '');
const bankTxt = path.join(root, 'knowledge', 'questions', 'daofa_bank.txt');
const bankJson = path.join(root, 'knowledge', 'questions', 'daofa_bank.json');
const pointsTxt = path.join(root, 'knowledge', 'points', 'daofa_points.txt');
const pointsJson = path.join(root, 'knowledge', 'points', 'daofa_points.json');

const TYPE_NAME = {
  C: '单选题', M: '多选题', J: '判断题', F: '填空题', S: '简答题'
};

function readLines(p) {
  return fs.readFileSync(p, 'utf8').replace(/^\uFEFF/, '').split(/\r?\n/);
}
function dataLines(p) {
  return readLines(p).map(l => l.trim()).filter(l => l && !l.startsWith('#'));
}

// ---------- 题库 ----------
const questions = [];
for (const line of dataLines(bankTxt)) {
  const f = line.split('|');
  if (f.length < 4) continue;
  const type = f[0].trim();
  const stemField = f[1].trim();
  const options = f[2].split(';').map(s => s.trim()).filter(Boolean);
  const answer = f[3].trim();
  const explanation = f.length > 4 ? f.slice(4).join('|').trim() : '';
  const stems = stemField.split(';;').map(s => s.trim()).filter(Boolean);
  questions.push({
    type,
    typeName: TYPE_NAME[type] || '题目',
    stem: stems[0] || stemField,
    aliases: stems.slice(1),
    options,
    answer,
    explanation
  });
}
const bankOut = {
  meta: {
    title: '道法智能体题库',
    description: '精确命中题库：题型|题干|选项|答案|解析。同义题干见 aliases。',
    version: 1,
    count: questions.length
  },
  questions
};
fs.writeFileSync(bankJson, JSON.stringify(bankOut, null, 2) + '\n', 'utf8');

// ---------- 知识点库 ----------
const points = [];
for (const line of dataLines(pointsTxt)) {
  const f = line.split('|');
  if (f.length < 4) continue;
  const topic = f[0].trim();
  const aliases = f[1].split(';').map(s => s.trim()).filter(Boolean);
  const category = f[2].trim();
  const detail = f.slice(3).join('|').trim();
  if (!topic || !detail) continue;
  points.push({ topic, aliases, category, detail });
}
const pointsOut = {
  meta: {
    title: '道法智能体知识点库',
    description: '模糊检索知识点：主题|别名|分类|详细解析。',
    version: 1,
    count: points.length
  },
  points
};
fs.writeFileSync(pointsJson, JSON.stringify(pointsOut, null, 2) + '\n', 'utf8');

const byType = {};
for (const q of questions) byType[q.type] = (byType[q.type] || 0) + 1;
console.log('已生成:', path.relative(root, bankJson), '-', questions.length, '题', JSON.stringify(byType));
console.log('已生成:', path.relative(root, pointsJson), '-', points.length, '条知识点');
