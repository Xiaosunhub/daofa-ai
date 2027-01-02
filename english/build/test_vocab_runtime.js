#!/usr/bin/env node
'use strict';
// 轻量 DOM Mock，验证 vocab.html 内嵌脚本可正常初始化与查词（无需浏览器）
const fs = require('fs');
const path = require('path');
const html = fs.readFileSync(path.resolve(__dirname, '..', 'vocab.html'), 'utf8');
const script = html.slice(html.indexOf('<script>') + 8, html.lastIndexOf('</script>'));

const els = {};
function el(sel) {
  if (!els[sel]) els[sel] = {
    innerHTML: '', textContent: '', value: '', style: {}, dataset: {},
    listeners: {}, classList: { toggle() {}, add() {}, remove() {} },
    addEventListener(ev, fn) { this.listeners[ev] = fn; },
    focus() {}, select() {}, click() {},
  };
  return els[sel];
}
global.document = {
  querySelector: el, querySelectorAll: () => [], addEventListener() {},
  documentElement: { dataset: {} },
  createElement: () => ({ click() {}, set href(v) {}, set download(v) {} }),
};
global.localStorage = { getItem: () => null, setItem() {} };
global.window = { speechSynthesis: null };
global.Blob = function () {};

let pass = 0, fail = 0;
function check(cond, name, info) {
  if (cond) { pass++; console.log('PASS  ' + name); }
  else { fail++; console.log('FAIL  ' + name + (info ? '  ' + info : '')); }
}

try {
  new Function(script)();
  check(true, 'init-no-error');
} catch (e) {
  check(false, 'init-no-error', String(e));
  process.exit(1);
}

check(el('#topStats').innerHTML.includes('371,957'), 'topStats-all-count');
check(el('#topStats').innerHTML.includes('43,852'), 'topStats-core-count');
check(el('#guessBox').innerHTML.includes('猜你想搜'), 'guess-box');
check(el('#browseLevels').innerHTML.includes('CET4'), 'browse-levels');
check(el('#affix') !== undefined, 'affix-panel');

// 模拟查词：CET4 核心词
function lookup(q) {
  el('#q').value = q;
  el('#q').listeners.keydown({ key: 'Enter', target: el('#q') });
  return el('#result').innerHTML;
}
check(lookup('abandon').includes('放弃'), 'lookup-abandon');
check(lookup('unhappiness').includes('苦恼'), 'lookup-core-derived');
check(lookup('antidisestablishmentarianism').includes('全英语词表') && lookup('antidisestablishmentarianism').includes('构词拆解'), 'lookup-all-word-affix');
check(lookup('running').includes('run'), 'lookup-running-morph');
check(lookup('能力').includes('ability') || lookup('能力').includes('匹配到'), 'lookup-chinese');
check(lookup('zzzzqqqq').includes('未收录'), 'lookup-unknown');
check(lookup('ubiquitous').includes('无所不在'), 'lookup-gre');

console.log(`\n结果：${pass} PASS / ${fail} FAIL`);
process.exit(fail ? 1 : 0);
