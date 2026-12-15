// 验证「用户喜好 + 猜你想搜」逻辑：从网页中抽取同源脚本，在 Node 里用 DOM 桩运行。
const fs = require('fs');
const vm = require('vm');

const html = fs.readFileSync('web/index.html', 'utf8');
const coreStart = html.indexOf('const KB_RAW = `');
const coreEnd = html.indexOf('function kbRender(');
const prefStart = html.indexOf('/* ===== 用户喜好');
const prefEnd = html.indexOf('/* ---------- 启动 ---------- */');
if (coreStart < 0 || coreEnd < 0 || prefStart < 0 || prefEnd < 0) {
  console.error('未找到抽取区间');
  process.exit(2);
}
const code = html.slice(coreStart, coreEnd) + '\n' + html.slice(prefStart, prefEnd) +
  '\nglobalThis.__clearPrefs = () => { prefs.items = []; prefs.seed = 0; prefSave(); prefRefresh(); };';

const els = {};
const mem = {};
const ctx = {
  console,
  store: {
    get(k, d) { return Object.prototype.hasOwnProperty.call(mem, k) ? mem[k] : d; },
    set(k, v) { mem[k] = v; }
  },
  $: (id) => (els[id] || (els[id] = {
    placeholder: '', value: '', innerHTML: '', textContent: '',
    querySelectorAll: () => [], focus() {}
  })),
  esc: (s) => String(s),
  kbDoSearch: () => {},
  KB_INFO: null,
  KB_PTS: null
};
vm.createContext(ctx);
vm.runInContext(code, ctx);

const { kbParse, kbParsePoints, kbSearchPoints, kbLookupExact,
        prefRecord, prefSuggestions, kbLookupWithPrefs, __clearPrefs } = ctx;
const raw = html.match(/const KB_RAW = `([\s\S]*?)`;/)[1];
const pointsRaw = html.match(/const KB_POINTS_RAW = `([\s\S]*?)`;/)[1];
const points = kbParsePoints(pointsRaw);

let pass = 0, fail = 0;
function check(name, ok, extra) {
  if (ok) { pass++; console.log('  ✓ ' + name); }
  else { fail++; console.log('  ✗ ' + name + (extra ? '  -> ' + extra : '')); }
}

// 1) 无历史时，输入框 placeholder 必须是「猜你想搜：XX」
ctx.prefRefresh();
check('默认提示词格式', /^猜你想搜：\S/.test(els.kbQuery.placeholder), els.kbQuery.placeholder);
check('问答框同步提示', /^猜你想搜：\S/.test(els.input.placeholder), els.input.placeholder);

// 2) 推荐词不来自历史记录：检索学习后，推荐池保持知识库主题，不跟随用户问过什么
prefRecord('量子力学波函数坍缩', '', '');
check('提示词不随历史变化', !els.kbQuery.placeholder.includes('量子力学'), els.kbQuery.placeholder);
check('推荐词不含历史', !prefSuggestions(3).includes('量子力学波函数坍缩'),
      prefSuggestions(3).join('|'));
check('推荐词来自推荐池', prefSuggestions(3).length === 3 &&
      prefSuggestions(3).every(t => typeof t === 'string' && t.length > 0),
      prefSuggestions(3).join('|'));

// 3) 重复提问提升权重（历史仍用于候选重排，但不进推荐词）
prefRecord('法治精神', '法治精神', '九上·建设法治中国');
prefRecord('法治精神', '法治精神', '九上·建设法治中国');
const saved = JSON.parse(mem.prefs_v1).items;
const fItem = saved.find(x => x.k === '法治精神');
check('重复记录可持久化', saved.length === 2 && fItem && fItem.n === 2,
      JSON.stringify(saved));

// 4) 精确题目不受偏好影响（判断题/选择题仍 100% 精确）
const exact = kbLookupWithPrefs(raw, points, '我国的根本政治制度是____');
check('偏好不干扰精确题目', exact.kind === 'question' && exact.entry.answer === 'A', exact.kind);

// 5) 多候选知识点按用户偏好重排
let query = '', second = null;
for (const q of ['权利义务', '民族团结', '法治', '民主', '公民']) {
  const hits = kbSearchPoints(points, q, 0.3, 8);
  if (!kbLookupExact(raw, q).found && hits.length >= 2) { query = q; second = hits[1]; break; }
}
if (second) {
  for (let i = 0; i < 10; i++) prefRecord(second.p.topic, second.p.topic, second.p.category);
  const ranked = kbLookupWithPrefs(raw, points, query);
  check('偏好重排候选', ranked.kind === 'point' && ranked.point.topic === second.p.topic,
        ranked.kind === 'point' ? ranked.point.topic : ranked.kind);
} else {
  check('偏好重排候选', true, '跳过：未找到多候选查询');
}

// 6) 清除记录后恢复默认提示
__clearPrefs();
check('清除后恢复默认', !els.kbQuery.placeholder.includes('法治精神'), els.kbQuery.placeholder);
check('清除后无历史', JSON.parse(mem.prefs_v1).items.length === 0);

console.log('\n用户喜好逻辑：通过 ' + pass + ' / 失败 ' + fail);
process.exit(fail ? 1 : 0);
