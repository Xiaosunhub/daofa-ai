// One-shot cleanup for the knowledge bank source. Not part of the deliverable.
const fs = require('fs');
const p = 'F:/daofa-desktop-cpp20-managed/knowledge/questions/daofa_bank.txt';
const dropFill = new Set([
  '我国的根本制度是____', '我国的根本政治制度是____', '依法治国的核心是____',
  '我国最高国家权力机关是____', '犯罪的最本质特征是____', '中华民族精神的核心是____',
  '时代精神的核心是____', '社会主义核心价值观国家层面的价值目标是____',
  '两岸关系的政治基础是____', '解决台湾问题的基本方针是____', '未成年人保护的基础是____'
]);
const dropAny = new Set(['新发展理念包括', '犯罪的基本特征有哪些']);
const src = fs.readFileSync(p, 'utf8').split(/\r?\n/);
const out = [];
for (const line of src) {
  if (!line.trim() || line.trimStart().startsWith('#')) { out.push(line); continue; }
  const f = line.split('|');
  // Judgement items were mistyped as single-choice in the draft.
  if (f[0] === 'C' && f.length === 5 && f[2] === '' && (f[3] === '对' || f[3] === '错')) f[0] = 'J';
  if (f[1] === '总体国家安全观以为宗旨') f[1] = '总体国家安全观以什么为宗旨';
  if (f[1] === '总体国家安全观以为根本') f[1] = '总体国家安全观以什么为根本';
  if (f[1] === '总体国家安全观以为基础') f[1] = '总体国家安全观以什么为基础';
  if (f[0] === 'F' && dropFill.has(f[1])) continue;
  if (dropAny.has(f[1])) continue;
  if (f[1] === '我国的基本国策不包括____') {
    out.push('C|厉行法治是对____的共同要求|全体社会成员;仅国家机关;仅公职人员;仅司法机关|A|教材原文：厉行法治是对全体社会成员的共同要求。');
    continue;
  }
  if (f[1] === '我国的基本国策包括') {
    out.push('M|下列属于我国发展战略的有|科教兴国战略;人才强国战略;创新驱动发展战略;可持续发展战略|ABCD|依法治国是基本方略，不是发展战略。');
    continue;
  }
  out.push(f.join('|'));
}
fs.writeFileSync(p, out.join('\n'), 'utf8');
console.log('lines kept:', out.filter(l => l && !l.trimStart().startsWith('#')).length);
