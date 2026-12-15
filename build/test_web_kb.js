// 从 web/index.html 抽取纯检索逻辑（不含 DOM 依赖），实跑验证。
const fs = require('fs');
const vm = require('vm');

const html = fs.readFileSync('web/index.html', 'utf8');
const start = html.indexOf('const KB_RAW = `');
const end = html.indexOf('function kbRender(');
let code = html.slice(start, end);

const ctx = { esc: (s) => String(s) };
vm.createContext(ctx);
vm.runInContext(code, ctx);

const { kbParse, kbParsePoints, kbLookup, kbSearchPoints, kbRemap,
        kbWantsParseOnly, kbStripParseIntent, kbLooksLikeQuestion, kbFormatBody } = ctx;

let pass = 0, fail = 0;
function check(name, cond, extra) {
  if (cond) { pass++; console.log('  ✓ ' + name); }
  else { fail++; console.log('  ✗ ' + name + (extra ? '  -> ' + extra : '')); }
}

const raw = html.match(/const KB_RAW = `([\s\S]*?)`;/)[1];
const pointsRaw = html.match(/const KB_POINTS_RAW = `([\s\S]*?)`;/)[1];
const parsed = kbParse(raw);
const points = kbParsePoints(pointsRaw);

// 期望数量从源数据文件动态读取，扩充题库时无需改测试
const countOf = p => fs.readFileSync(p, 'utf8').split(/\r?\n/)
  .filter(l => l.trim() && !l.trim().startsWith('#')).length;
const expectBank = countOf('knowledge/questions/daofa_bank.txt');
const expectPoints = countOf('knowledge/points/daofa_points.txt');
check(`加载 ${expectBank} 题`, parsed.count === expectBank, '实际 ' + parsed.count);
check(`加载 ${expectPoints} 知识点`, points.length === expectPoints, '实际 ' + points.length);

// 精确题目命中
let r = kbLookup(raw, points, '我国的根本制度是____');
check('精确命中题目', r.found && r.kind === 'question' && r.entry.answer === 'B');

// 选项乱序重映射
r = kbLookup(raw, points, '我国的根本政治制度是（ ） B. 社会主义制度 A. 人民代表大会制度 C. 基层群众自治制度 D. 民族区域自治制度');
check('选项颠倒重映射返回 A', r.found && kbRemap(r.entry, r.opts) === 'A');

// 判断题仍精确命中且不受模糊影响
r = kbLookup(raw, points, '宪法具有最高的法律效力，是其他法律的立法基础和立法依据。');
check('判断题精确命中', r.found && r.kind === 'question' && r.entry.answer === '对');

// 概念问法 -> 知识点模糊命中并带详细解析
r = kbLookup(raw, points, '请你谈谈对法治精神的理解');
check('概念命中知识点(解析)', r.found && r.kind === 'point' && r.point.topic.includes('法治精神') && r.point.detail.length > 60,
  r.found ? r.point.topic : '未命中');

// 别名命中
r = kbLookup(raw, points, '为什么说改革开放是强国之路');
check('别名命中(改革开放)', r.found && r.kind === 'point' && r.point.topic.includes('改革开放'), r.found ? r.point.topic : '未命中');

// kbSearch 多条候选按分数降序
const hits = kbSearchPoints(points, '民族团结', 0.30, 3);
let desc = hits.length > 0;
for (let i = 1; i < hits.length; i++) if (hits[i-1].score < hits[i].score) desc = false;
check('kbSearch 候选降序', desc, 'n=' + hits.length);

// 精确优先于模糊：问具体题目不能被知识点替代
r = kbLookup(raw, points, '我国的根本政治制度是____');
check('精确优先于模糊', r.found && r.kind === 'question' && !r.isPoint);

// 无关内容拒答
r = kbLookup(raw, points, '量子力学波函数坍缩');
check('无关内容拒答', !r.found);

// 输出意图：给题=答案→解析；要求解析=只给解析
check('解析意图识别', kbWantsParseOnly('解析：我国的根本政治制度是____'));
check('意图词剥离', kbStripParseIntent('解析：我国的根本政治制度是____') === '我国的根本政治制度是____');
check('开放题识别', kbLooksLikeQuestion('为什么说改革开放是强国之路'));
check('纯概念不识别为题目', !kbLooksLikeQuestion('法治精神'));

const qText = '我国的根本政治制度是（ ）A.人民代表大会制度 B.社会主义制度 C.基层群众自治制度 D.民族区域自治制度';
const qRes = kbLookup(raw, points, qText);
const qHtml = kbFormatBody(qRes, qText, { parseOnly: false, questionLike: true });
check('题目答案在前解析在后', qHtml.indexOf('答案：') >= 0 && qHtml.indexOf('答案：') < qHtml.indexOf('解析：'));
check('贴选项的选择题给 ABCD', Object.keys(qRes.opts).length === 4 && /[A-D]．/.test(qHtml));

// 下划线/只给题干、未提供选项的选择题：只给解析（详细），不给答案
const stemText = '我国的根本政治制度是____';
const stemRes = kbLookup(raw, points, stemText);
const stemHtml = kbFormatBody(stemRes, stemText, { parseOnly: false, questionLike: true });
check('下划线没选项只给详细解析', stemRes.found && !stemHtml.includes('答案：') &&
  !/[A-D]．/.test(stemHtml) && stemHtml.includes('解析：') &&
  !stemHtml.includes('单选题') && stemHtml.includes('>解析<') &&
  (stemHtml.includes('详细解析') || stemHtml.length > 150), stemHtml.slice(0, 80));

const parseText = '解析：我国的根本政治制度是____';
const pRes = kbLookup(raw, points, kbStripParseIntent(parseText));
const pHtml = kbFormatBody(pRes, parseText, { parseOnly: true, questionLike: false });
check('解析请求只给详细解析', pHtml.includes('解析：') && !pHtml.includes('答案：') &&
  pHtml.length > 100, pHtml.slice(0, 80));

const openText = '为什么说改革开放是强国之路';
const openHtml = kbFormatBody(kbLookup(raw, points, openText), openText,
  { parseOnly: false, questionLike: kbLooksLikeQuestion(openText) });
check('开放题答案在前', openHtml.indexOf('答案：') >= 0 && openHtml.indexOf('答案：') < openHtml.indexOf('解析：'));

const conceptHtml = kbFormatBody(kbLookup(raw, points, '法治精神'), '法治精神',
  { parseOnly: false, questionLike: false });
check('纯概念不给答案', !conceptHtml.includes('答案：') && conceptHtml.includes('知识点'));

// 题型输出规则：选择题才给 ABCD；填空（下划线）只给解析；判断题给对错
const fillText = '我国宪法的核心价值追求是____';
const fillRes = kbLookup(raw, points, fillText);
const fillHtml = kbFormatBody(fillRes, fillText, { parseOnly: false, questionLike: true });
check('填空只给详细解析不给答案', fillRes.found && fillRes.kind === 'question' && fillRes.entry.type === 'F' &&
  !fillHtml.includes('答案：') && fillHtml.includes('解析：') && fillHtml.length > 100, fillHtml.slice(0, 80));

const judgeText = '宪法具有最高的法律效力，是其他法律的立法基础和立法依据';
const judgeRes = kbLookup(raw, points, judgeText);
const judgeHtml = kbFormatBody(judgeRes, judgeText, { parseOnly: false, questionLike: true });
check('判断题给对错', judgeRes.found && judgeHtml.includes('答案：对') && judgeHtml.includes('解析：') &&
  !judgeHtml.includes('．'), judgeHtml.slice(0, 80));

const choiceHtml = qHtml;
check('选择题给 ABCD 选项', choiceHtml.includes('答案：') && /[A-D]．/.test(choiceHtml),
  choiceHtml.slice(0, 120));
console.log('\n网页检索逻辑：通过 ' + pass + ' / 失败 ' + fail);
process.exit(fail ? 1 : 0);
