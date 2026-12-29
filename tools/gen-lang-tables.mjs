#!/usr/bin/env node
// ============================================================================
// gen-lang-tables.mjs —— 从语言键表/语言头生成两份产物(勿手改):
//   src/lang/lang.def      Windows 语言 DLL 导出表(纯 C 符号, 无修饰)
//   src/lang_builtin.h     exe 内置兜底文案表(zh_CN; 语言 DLL 缺失/损坏时用)
//
// 用法: node tools/gen-lang-tables.mjs   (在 mxl2jpg 目录或任意位置均可)
// 何时重跑: keys.h 增删键, 或 zh_CN.h 文案改动后。
// 纯 Node 内置模块, 无第三方依赖, Windows/macOS/Linux 通用。
// ============================================================================
import { readFileSync, writeFileSync } from 'node:fs';
import { fileURLToPath } from 'node:url';
import { dirname, join } from 'node:path';

const root = dirname(dirname(fileURLToPath(import.meta.url))); // tools/.. = mxl2jpg
const keysSrc = readFileSync(join(root, 'src/lang/keys.h'), 'utf8');

// ---- 解析 keys.h 的 X(KEY) 列表 ----
const keys = [];
const re = /^\s*X\(([A-Z0-9_]+)\)\s*\\?\s*$/gm;
let m;
while ((m = re.exec(keysSrc)) !== null) keys.push(m[1]);
if (keys.length === 0) { console.error('keys.h: no X(KEY) entries found'); process.exit(1); }

// ---- 生成 lang.def ----
const def = [
  '; mxl2jpg 语言动态库导出表 (由 tools/gen-lang-tables.mjs 生成, 勿手改)',
  'LIBRARY mxl2jpg_lang',
  'EXPORTS',
  '    mxlLangAbiVersion',
  '    mxlLangTable',
  ''
].join('\n');
writeFileSync(join(root, 'src/lang/lang.def'), def);

// ---- 从 zh_CN.h 提取每个键的文案(普通字符串字面量 或 R"MXL(...)MXL" 原始串) ----
// 普通字面量先把 C 转义解码成真实字符(\n -> 换行), 输出时统一用原始串,
// 避免转义二次处理出错; 原始串本身原样保留。
const zhSrc = readFileSync(join(root, 'src/lang/zh_CN.h'), 'utf8');
function unescapeC(s) {
  return s.replace(/\\(.)/g, (_, c) => {
    switch (c) {
      case 'n': return '\n';
      case 't': return '\t';
      case 'r': return '\r';
      case '"': return '"';
      case '\\': return '\\';
      default: return '\\' + c; // 未知转义原样保留
    }
  });
}
function extract(key) {
  // 原始字符串: #define KEY R"MXL( ... )MXL"
  const rawRe = new RegExp('#define\\s+' + key + '\\s+R"MXL\\(([\\s\\S]*?)\\)MXL"');
  let mm = zhSrc.match(rawRe);
  if (mm) return mm[1];
  // 普通字面量(单行或多行拼接 "..." \): 取 #define KEY 到下一个
  // #define/注释行之前的整块, 按顺序提取全部字符串字面量拼接。
  const startRe = new RegExp('#define\\s+' + key + '\\b');
  const sm = startRe.exec(zhSrc);
  if (!sm) return null;
  const rest = zhSrc.slice(sm.index + sm[0].length);
  const endIdx = rest.search(/^\s*(?:#define|\/\/)/m);
  const block = endIdx < 0 ? rest : rest.slice(0, endIdx);
  const parts = [...block.matchAll(/"((?:[^"\\]|\\.)*)"/g)].map(m => unescapeC(m[1]));
  return parts.length ? parts.join('') : null;
}

const lines = [
  '// 由 tools/gen-lang-tables.mjs 生成, 勿手改。',
  '// exe 内置兜底文案(简体中文): 语言动态库缺失/ABI 不符/缺键时逐键回退到这里。',
  '// 键顺序与 lang/keys.h 一致; 表以 {nullptr,nullptr} 结尾。',
  '#pragma once',
  '',
  '#include "lang/lang_abi.h"',
  '',
  'static const MxlLangEntry s_builtinLangTable[] = {'
];
let missing = [];
for (const k of keys) {
  const v = extract(k);
  if (v === null) { missing.push(k); continue; }
  if (v.includes(')BUILTIN"')) { console.error('key ' + k + ' conflicts with raw delimiter'); process.exit(1); }
  // C++ 原始字符串保持原样(含真实换行), 分隔符用 BUILTIN
  lines.push('    { "' + k + '", R"BUILTIN(' + v + ')BUILTIN" },');
}
lines.push('    { nullptr, nullptr }');
lines.push('};');
lines.push('');
lines.push('// 键顺序清单(与上表一致), 供运行时校验外部语言库的表序/键数');
lines.push('static const char *const s_builtinLangKeys[] = {');
for (const k of keys) lines.push('    "' + k + '",');
lines.push('};');
lines.push('');
if (missing.length) {
  console.error('zh_CN.h missing keys: ' + missing.join(', '));
  process.exit(1);
}
writeFileSync(join(root, 'src/lang_builtin.h'), lines.join('\n'));
console.log('generated: src/lang/lang.def, src/lang_builtin.h (' + keys.length + ' keys)');
