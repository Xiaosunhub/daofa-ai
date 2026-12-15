// 校验知识点库格式：主题|别名(;分隔)|分类|详细解析
const fs = require('fs');
const path = require('path');
const file = path.join(__dirname, '..', 'knowledge', 'points', 'daofa_points.txt');
const lines = fs.readFileSync(file, 'utf8').split(/\r?\n/);
let errors = 0, count = 0;
const topics = new Map();
function norm(s) { return s.replace(/[\s，。！？；：、""''（）()【】]/g, ''); }
lines.forEach((line, i) => {
  const ln = i + 1;
  const t = line.trim();
  if (!t || t.startsWith('#')) return;
  const f = t.split('|');
  if (f.length < 4) { console.log(`L${ln} 字段数=${f.length} 应为4: ${t.slice(0, 40)}`); errors++; return; }
  const [topic, aliases, category, detail] = f.map(x => x.trim());
  if (!topic) { console.log(`L${ln} 主题为空`); errors++; }
  if (!detail) { console.log(`L${ln} 解析为空: ${topic}`); errors++; }
  if (detail.length < 40) { console.log(`L${ln} 解析过短(${detail.length}字): ${topic}`); errors++; }
  if (f.length > 4) { console.log(`L${ln} 含多余竖线: ${topic}`); errors++; }
  const key = norm(topic);
  if (topics.has(key)) { console.log(`L${ln} 主题重复: ${topic} (与 L${topics.get(key)})`); errors++; }
  else topics.set(key, ln);
  count++;
});
console.log(`\n知识点: ${count} 条, 错误: ${errors}`);
process.exit(errors ? 1 : 0);
