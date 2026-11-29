"""One self-contained HTML page (no server, no external files) for the matrix data."""
import html
import json

import sources

STATUS_META = {
    # key: (label, icon, css colour token)
    'confirmed': ('bestätigt', '✔', '--st-confirmed'),
    'determined': ('ermittelt', '◐', '--st-determined'),
    'partial': ('teilweise', '◑', '--st-partial'),
    'reference': ('Vanilla-Referenz', '≈', '--st-reference'),
    'assumed': ('selbst gesetzt', '✎', '--st-assumed'),
    'upstream': ('upstream', '⬚', '--st-upstream'),
    'missing': ('offen / fehlt', '✖', '--st-missing'),
    'unknown': ('ungeprüft', '?', '--st-unknown'),
    'na': ('n/a', '–', '--st-na'),
    'info': ('Wert', 'ℹ', '--st-na'),
}

CSS = r"""
:root{--page:#f9f9f9;--surface:#ffffff;--surface-2:#f2f2f2;--line:#e3e3e3;--ink:#191919;--ink-2:#666666;--accent:#257de0;
--st-confirmed:#0aac23;--st-determined:#257de0;--st-partial:#fbb315;--st-reference:#6a4ce2;--st-assumed:#f18a59;
--st-upstream:#9dc8f7;--st-missing:#dc3c3d;--st-unknown:#b5b5b5;--st-na:#e6e6e6;--chip-ink:#ffffff;color-scheme:light}
@media (prefers-color-scheme:dark){:root:not([data-theme="light"]){--page:#0b0b0b;--surface:#191919;--surface-2:#222222;
--line:#333333;--ink:#efefef;--ink-2:#9c9c9c;--accent:#338ced;--st-confirmed:#0aac23;--st-determined:#338ced;
--st-partial:#fbb315;--st-reference:#9887ef;--st-assumed:#f18a59;--st-upstream:#1757ac;--st-missing:#dc3c3d;
--st-unknown:#5c5c5c;--st-na:#2c2c2c;color-scheme:dark}}
:root[data-theme="dark"]{--page:#0b0b0b;--surface:#191919;--surface-2:#222222;--line:#333333;--ink:#efefef;--ink-2:#9c9c9c;
--accent:#338ced;--st-confirmed:#0aac23;--st-determined:#338ced;--st-partial:#fbb315;--st-reference:#9887ef;
--st-assumed:#f18a59;--st-upstream:#1757ac;--st-missing:#dc3c3d;--st-unknown:#5c5c5c;--st-na:#2c2c2c;color-scheme:dark}
*{box-sizing:border-box}
body{margin:0;background:var(--page);color:var(--ink);font:14px/1.45 system-ui,-apple-system,"Segoe UI",Roboto,sans-serif}
header{padding:20px 24px 8px}
h1{font-size:22px;margin:0 0 4px}
h2{font-size:15px;margin:0 0 8px}
.meta{color:var(--ink-2);font-size:12.5px}
main{padding:8px 24px 40px;max-width:1700px}
.cards{display:grid;grid-template-columns:repeat(auto-fit,minmax(330px,1fr));gap:12px;margin:12px 0 16px}
.card{background:var(--surface);border:1px solid var(--line);border-radius:10px;padding:14px 16px}
.card .sub{color:var(--ink-2);font-size:12.5px;margin-bottom:10px}
.kpi{font-size:26px;font-weight:650;font-variant-numeric:tabular-nums}
.kpi small{font-size:12.5px;font-weight:400;color:var(--ink-2);margin-left:6px}
.bar{display:flex;gap:2px;height:12px;margin:4px 0 2px;border-radius:4px;overflow:hidden;background:var(--surface)}
.bar span{display:block;height:100%;min-width:2px;cursor:default}
.bar span:first-child{border-radius:4px 0 0 4px}.bar span:last-child{border-radius:0 4px 4px 0}
.arearow{display:grid;grid-template-columns:110px 1fr 70px;gap:8px;align-items:center;font-size:12.5px;margin:3px 0}
.arearow .n{color:var(--ink-2);text-align:right;font-variant-numeric:tabular-nums}
.arearow .an{display:flex;align-items:center;min-width:0}
.arearow .af{all:unset;cursor:pointer;color:var(--ink);overflow:hidden;text-overflow:ellipsis;white-space:nowrap;min-width:0}
.arearow .af:hover{text-decoration:underline}.arearow .af:focus-visible{outline:2px solid var(--accent);outline-offset:1px}
.arh{font-size:12px;color:var(--ink-2);margin:10px 0 2px;display:flex;align-items:center}
.legend{display:flex;flex-wrap:wrap;gap:6px 14px;font-size:12.5px;color:var(--ink-2);margin:6px 0 14px}
.legend i{display:inline-block;width:10px;height:10px;border-radius:3px;margin-right:5px;vertical-align:-1px}
.filters{position:sticky;top:0;z-index:5;background:var(--page);display:flex;flex-wrap:wrap;gap:8px;padding:10px 0;
border-bottom:1px solid var(--line);align-items:center}
.filters select,.filters input[type=search]{font:inherit;color:var(--ink);background:var(--surface);border:1px solid var(--line);
border-radius:6px;padding:5px 8px;max-width:100%}
.filters input[type=search]{flex:1 1 220px;min-width:160px}
.filters label{font-size:12.5px;color:var(--ink-2);display:flex;gap:4px;align-items:center}
.count{color:var(--ink-2);font-size:12.5px;margin-left:auto}
.tablewrap{overflow-x:auto;background:var(--surface);border:1px solid var(--line);border-radius:10px;margin-top:10px}
table{border-collapse:collapse;width:100%;min-width:760px}
th,td{text-align:left;padding:7px 10px;border-bottom:1px solid var(--line);vertical-align:top}
th{font-size:12px;color:var(--ink-2);font-weight:600;background:var(--surface-2);position:sticky;top:0}
tbody tr{cursor:pointer}tbody tr:hover{background:var(--surface-2)}
td.t .title{font-weight:560;word-break:break-word}
td.t .s{color:var(--ink-2);font-size:12px;max-width:640px;overflow:hidden;text-overflow:ellipsis;display:-webkit-box;
-webkit-line-clamp:2;-webkit-box-orient:vertical}
td.a{white-space:nowrap;color:var(--ink-2);font-size:12.5px}
.chip{display:inline-flex;gap:5px;align-items:center;font-size:12px;border-radius:999px;padding:1px 9px 1px 3px;
background:var(--surface-2);white-space:nowrap}
.chip b{display:inline-grid;place-items:center;width:17px;height:17px;border-radius:50%;font-size:10.5px;color:var(--chip-ink)}
.chip.na{opacity:.55}
.val{display:block;color:var(--ink-2);font-size:11.5px;margin-top:2px;max-width:260px;overflow:hidden;text-overflow:ellipsis;
white-space:nowrap}
.tag{display:inline-block;font-size:11px;color:var(--ink-2);border:1px solid var(--line);border-radius:4px;padding:0 5px;
margin:2px 4px 0 0}
.flag{color:var(--ink);border-color:var(--st-partial)}
.more{display:block;margin:12px auto;font:inherit;padding:6px 14px;border-radius:6px;border:1px solid var(--line);
background:var(--surface);color:var(--ink);cursor:pointer}
#drawer{position:fixed;top:0;right:0;bottom:0;width:min(720px,100%);background:var(--surface);border-left:1px solid var(--line);
box-shadow:-8px 0 30px rgba(0,0,0,.15);transform:translateX(105%);transition:transform .18s;z-index:20;overflow-y:auto;
padding:18px 20px 40px}
#drawer.open{transform:none}
#drawer .close{float:right;font:inherit;background:none;border:1px solid var(--line);color:var(--ink);border-radius:6px;
cursor:pointer;padding:3px 10px}
#drawer h3{margin:4px 0 2px;font-size:17px;word-break:break-word}
#drawer .id{font-family:ui-monospace,Menlo,Consolas,monospace;font-size:12px;color:var(--ink-2);word-break:break-all;
user-select:all}
.vc{border:1px solid var(--line);border-radius:8px;padding:10px 12px;margin:10px 0}
.kv{display:grid;grid-template-columns:150px 1fr;gap:3px 10px;font-size:12.5px;margin-top:6px}
.kv dt{color:var(--ink-2)}.kv dd{margin:0;word-break:break-word;white-space:pre-wrap}
pre{white-space:pre-wrap;word-break:break-word;font:12px/1.45 ui-monospace,Menlo,Consolas,monospace;background:var(--surface-2);
padding:8px 10px;border-radius:6px;margin:4px 0 0;max-height:380px;overflow:auto}
.warn{background:var(--surface);border:1px solid var(--st-partial);border-radius:8px;padding:8px 12px;font-size:12.5px;margin:8px 0}
#tip{position:fixed;pointer-events:none;background:var(--ink);color:var(--page);font-size:12px;padding:4px 8px;border-radius:5px;
z-index:30;display:none;max-width:min(360px,calc(100vw - 16px));overflow-wrap:break-word;left:8px;top:8px}
#tip.rich{padding:8px 10px;line-height:1.45;box-shadow:0 4px 18px rgba(0,0,0,.25)}#tip.rich b{display:block;margin-bottom:2px}
.ib{all:unset;display:inline-grid;place-items:center;width:18px;height:18px;margin-left:3px;border-radius:50%;font-size:12.5px;
line-height:1;font-weight:400;color:var(--ink-2);cursor:help;vertical-align:-3px;flex:none}
.ib:hover,.ib[aria-expanded="true"]{color:var(--accent)}.ib:focus-visible{outline:2px solid var(--accent);outline-offset:1px}
@media (pointer:coarse){.ib{width:26px;height:26px;margin:-4px -2px -4px 0}}
.dc{padding:10px 12px;margin:10px 0}
.dch{display:flex;flex-wrap:wrap;align-items:center;gap:4px 6px}.dch h4{margin:0;font-size:13.5px;word-break:break-word}
.dchs{margin-left:auto;display:inline-flex;align-items:center;gap:2px}
.dc .sub{margin:4px 0 0}
#drawer .dsub{font-size:13px}#drawer .dsub p{margin:8px 0 4px}
.tabs{margin-top:12px}
.tablist{display:flex;gap:2px;border-bottom:1px solid var(--line);overflow-x:auto;scrollbar-width:thin}
.tablist [role=tab]{font:inherit;font-size:13px;background:none;border:0;border-bottom:2px solid transparent;color:var(--ink-2);
padding:7px 11px;cursor:pointer;white-space:nowrap;margin-bottom:-1px;flex:none}
.tablist [role=tab]:hover{color:var(--ink)}
.tablist [role=tab][aria-selected="true"]{color:var(--ink);border-bottom-color:var(--accent);font-weight:600}
.tablist [role=tab]:focus-visible{outline:2px solid var(--accent);outline-offset:-2px}
.tablist .cnt{display:inline-block;margin-left:5px;font-size:11px;font-weight:400;color:var(--ink-2);background:var(--surface-2);
border-radius:999px;padding:0 6px}
.tabpanel:focus-visible{outline:2px solid var(--accent);outline-offset:2px}
.kvh{font-size:12.5px;color:var(--ink-2);margin-top:8px;display:flex;align-items:center}
.sig{font-size:12.5px;margin:4px 0;display:flex;flex-wrap:wrap;align-items:center;gap:2px 4px}
.sig .k{color:var(--ink-2);display:inline-flex;align-items:center;margin-right:2px}.sig .tag{margin:0}
.sig .eff{color:var(--ink-2);font-size:12px}
.tag.src{color:var(--ink)}
.kv dt{display:flex;align-items:flex-start}
tbody tr:focus-visible{outline:2px solid var(--accent);outline-offset:-2px}
.legend span{display:inline-flex;align-items:center}.legend .lh{color:var(--ink);font-weight:600}
.legend i{flex:none}
.filters .fi{display:inline-flex;align-items:center;max-width:100%;min-width:0}
.filters .fi.grow{flex:1 1 220px}.filters .fi.grow input{flex:1;min-width:0}
th .ib{vertical-align:-4px}
.howto{margin:12px 0 0;padding:10px 16px}
.howto summary{cursor:pointer;font-weight:600;font-size:14px}
.howto h4{font-size:13px;margin:12px 0 4px}.howto p{font-size:13px;margin:8px 0}
.howto ul.hl{list-style:none;padding:0;margin:0}
.howto ul.hl li{display:grid;grid-template-columns:minmax(120px,max-content) 1fr;gap:4px 10px;align-items:baseline;margin:5px 0;
font-size:12.5px}
.howto ul.hl li span{color:var(--ink-2)}
.yaml{position:relative}.yaml button{position:absolute;top:6px;right:6px;font:inherit;font-size:11.5px;border-radius:5px;
border:1px solid var(--line);background:var(--surface);color:var(--ink);cursor:pointer}
@media (max-width:640px){header,main{padding-left:16px;padding-right:16px}.kv{grid-template-columns:1fr}
.arearow{grid-template-columns:110px 1fr 56px}.howto ul.hl li{grid-template-columns:1fr;gap:2px}
#drawer{padding:14px 16px 40px}.dchs{margin-left:0}}
"""

JS = r"""
const D = JSON.parse(document.getElementById('data').textContent);
const SM = JSON.parse(document.getElementById('smeta').textContent);
const STIER = JSON.parse(document.getElementById('stiers').textContent);
const G = D.glossary || {};
const PROGRESS = ['confirmed','determined','partial','reference','assumed','upstream','missing','unknown'];
const $ = s => document.querySelector(s);
const esc = s => String(s ?? '').replace(/[&<>"']/g, c => ({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const VK = D.variants.map(v => v.key);
const gl = k => G[k] || null;

// ---- shared tooltip #tip: info buttons (anchored; hover, focus, click/tap; Escape closes) and hover tips that follow
// the mouse (hoverTip). tipMode: '' hidden, 'info' anchored to tipBtn, 'follow' follows the mouse, 'trend' (HIST_JS).
const tip = $('#tip');
let tipMode = '', tipBtn = null, tipPinned = false;
function hideTip() {
  tip.style.display = 'none'; tip.classList.remove('rich'); tipMode = ''; tipPinned = false;
  if (tipBtn) { tipBtn.removeAttribute('aria-describedby'); tipBtn.setAttribute('aria-expanded', 'false'); }
  tipBtn = null;
}
function placeTip(btn) {
  const r = btn.getBoundingClientRect(), w = tip.offsetWidth, h = tip.offsetHeight;
  let y = r.bottom + 6; if (y + h > innerHeight - 8 && r.top - h - 6 >= 8) y = r.top - h - 6;
  tip.style.left = Math.max(8, Math.min(r.left - 8, innerWidth - w - 8)) + 'px'; tip.style.top = Math.max(8, y) + 'px';
}
function showInfo(btn, pin) {
  const g = gl(btn.dataset.g); if (!g) return;
  if (tipBtn !== btn) hideTip();
  tip.innerHTML = `<b>${esc(g.t)}</b>${esc(g.d)}`; tip.classList.add('rich'); tip.style.display = 'block';
  tipMode = 'info'; tipBtn = btn; if (pin) tipPinned = true;
  btn.setAttribute('aria-describedby', 'tip'); btn.setAttribute('aria-expanded', 'true'); placeTip(btn);
}
// HTML of a small ⓘ button for a glossary key; '' for an unknown key
function info(key) {
  const g = gl(key); if (!g) return '';
  return `<button type="button" class="ib" data-g="${esc(key)}" aria-label="Erklärung: ${esc(g.t)}" aria-expanded="false">ⓘ</button>`;
}
const ibOf = e => e.target && e.target.closest ? e.target.closest('.ib') : null;
document.addEventListener('mouseover', e => { const b = ibOf(e); if (b && !tipPinned) showInfo(b, false); });
document.addEventListener('mouseout', e => { const b = ibOf(e);
  if (b && b === tipBtn && !tipPinned && !b.contains(e.relatedTarget) && document.activeElement !== b) hideTip(); });
document.addEventListener('focusin', e => { const b = ibOf(e); if (b) showInfo(b, false); });
document.addEventListener('focusout', e => { const b = ibOf(e); if (b && b === tipBtn && !tipPinned) hideTip(); });
// capture phase: an ⓘ click never reaches the row / summary / label / button around it
document.addEventListener('click', e => {
  const b = ibOf(e);
  if (b) { e.preventDefault(); e.stopPropagation(); if (b === tipBtn && tipPinned) hideTip(); else showInfo(b, true); return; }
  if (tipMode === 'info') hideTip();
}, true);
const retip = () => { if (tipMode === 'info' && tipBtn) { if (tipBtn.isConnected) placeTip(tipBtn); else hideTip(); } };
addEventListener('scroll', retip, true); addEventListener('resize', retip);
document.addEventListener('mousemove', e => { if (tipMode === 'follow') {
  tip.style.left = Math.max(8, Math.min(e.clientX + 12, innerWidth - tip.offsetWidth - 8)) + 'px'; tip.style.top = (e.clientY + 14) + 'px'; }});
function hoverTip(el, text) {
  el.addEventListener('mouseenter', () => { if (tipPinned) return; if (tipBtn) hideTip();
    tip.textContent = text; tip.classList.remove('rich'); tip.style.display = 'block'; tipMode = 'follow'; });
  el.addEventListener('mouseleave', () => { if (tipMode === 'follow') hideTip(); });
}
function chip(st, extra) { const m = SM[st] || [st, '?', '--st-unknown'];
  return `<span class="chip ${st==='na'?'na':''}"><b style="background:var(${m[2]});${st==='partial'?'color:#0b0b0b':''}">${m[1]}</b>${esc(m[0])}${extra||''}</span>`; }
function bar(counts, label) {
  const total = PROGRESS.reduce((a, k) => a + (counts[k] || 0), 0);
  const el = document.createElement('div'); el.className = 'bar';
  if (!total) { el.innerHTML = '<span style="flex:1;background:var(--st-na)"></span>'; hoverTip(el, label + ': keine bewertbaren Zeilen'); return el; }
  for (const k of PROGRESS) { const n = counts[k] || 0; if (!n) continue;
    const s = document.createElement('span'); s.style.flex = n; s.style.background = `var(${SM[k][2]})`;
    hoverTip(s, `${label}: ${SM[k][0]} ${n} (${(100*n/total).toFixed(1)} %)`); el.appendChild(s); }
  return el;
}

// ---- card(title, bodyHtml, {info, cls, sub, head}): title and sub are text (escaped), body and head are HTML
function card(title, body, o) {
  o = o || {};
  return `<section class="card dc${o.cls ? ' ' + esc(o.cls) : ''}"><div class="dch"><h4>${esc(title)}</h4>${o.info ? info(o.info) : ''}${o.head || ''}</div>`
    + (o.sub ? `<div class="sub">${esc(o.sub)}</div>` : '') + (body || '') + '</section>';
}

// ---- tabs: tabsHtml(id, [{key, label, html, count?}], ariaLabel?) + bindTabs(root); tabs without html are left out;
// the last tab per id is kept in localStorage (vm.tab.<id>)
function tabGet(id) { try { return localStorage.getItem('vm.tab.' + id); } catch (e) { return null; } }
function tabSet(id, k) { try { localStorage.setItem('vm.tab.' + id, k); } catch (e) {} }
const domId = s => String(s).replace(/[^A-Za-z0-9_-]/g, '_');
let tabSeq = 0;
function tabsHtml(id, tabs, label) {
  tabs = (tabs || []).filter(t => t && t.html);
  if (!tabs.length) return '';
  const mem = tabGet(id), act = tabs.some(t => t.key === mem) ? mem : tabs[0].key;
  const p = 'tb' + (++tabSeq) + '-' + domId(id);
  return `<div class="tabs" data-tabs="${esc(id)}"><div class="tablist" role="tablist"${label ? ` aria-label="${esc(label)}"` : ''}>`
    + tabs.map(t => { const on = t.key === act, k = domId(t.key);
        return `<button type="button" role="tab" id="${p}-t-${k}" aria-controls="${p}-p-${k}" aria-selected="${on}" tabindex="${on ? 0 : -1}" data-key="${esc(t.key)}">${esc(t.label)}${t.count != null && t.count !== '' ? `<span class="cnt">${esc(t.count)}</span>` : ''}</button>`; }).join('')
    + '</div>' + tabs.map(t => { const k = domId(t.key);
        return `<div class="tabpanel" role="tabpanel" id="${p}-p-${k}" aria-labelledby="${p}-t-${k}" tabindex="0"${t.key === act ? '' : ' hidden'}>${t.html}</div>`; }).join('')
    + '</div>';
}
function bindTabs(root) {
  if (!root) return;
  const boxes = (root.matches && root.matches('.tabs[data-tabs]') ? [root] : []).concat([...root.querySelectorAll('.tabs[data-tabs]')]);
  for (const box of boxes) {
    if (box.dataset.bound) continue; box.dataset.bound = '1';
    const list = [...box.children].find(x => x.classList.contains('tablist')); if (!list) continue;
    const tabs = [...list.querySelectorAll('[role=tab]')];
    const panels = [...box.children].filter(x => x.classList.contains('tabpanel'));
    const sel = (t, focus) => {
      for (const x of tabs) { const on = x === t; x.setAttribute('aria-selected', String(on)); x.tabIndex = on ? 0 : -1; }
      for (const p of panels) p.hidden = p.id !== t.getAttribute('aria-controls');
      tabSet(box.dataset.tabs, t.dataset.key); if (focus) t.focus();
    };
    list.addEventListener('click', e => { const t = e.target.closest('[role=tab]'); if (t && tabs.includes(t)) sel(t, false); });
    list.addEventListener('keydown', e => {
      const i = tabs.indexOf(document.activeElement); if (i < 0) return;
      let j = null;
      if (e.key === 'ArrowRight') j = (i + 1) % tabs.length; else if (e.key === 'ArrowLeft') j = (i - 1 + tabs.length) % tabs.length;
      else if (e.key === 'Home') j = 0; else if (e.key === 'End') j = tabs.length - 1;
      if (j !== null) { e.preventDefault(); sel(tabs[j], true); }
    });
  }
}

// ---- drawer: openDrawer({id, title, ident, meta, sub, tabs, afterRender}); title / ident are text, meta / sub HTML;
// id keys the remembered tab ('row' for matrix rows); afterRender(drawerEl) runs after the tabs are bound
let drawerReturn = null;
function closeDrawer() {
  const d = $('#drawer'); if (!d.classList.contains('open')) return;
  d.classList.remove('open'); if (tipMode === 'info') hideTip();
  const r = drawerReturn; drawerReturn = null;
  if (r && r.isConnected && r.focus) try { r.focus({preventScroll: true}); } catch (e) {}
}
function openDrawer(o) {
  o = o || {}; const d = $('#drawer');
  if (!d.classList.contains('open')) drawerReturn = document.activeElement;
  if (tipMode === 'info') hideTip();
  d.innerHTML = `<div class="dh"><button type="button" class="close">schließen</button>${o.ident ? `<div class="id">${esc(o.ident)}</div>` : ''}
    <h3 id="drawer-title">${esc(o.title || '')}</h3>${o.meta ? `<div class="meta">${o.meta}</div>` : ''}${o.sub ? `<div class="dsub">${o.sub}</div>` : ''}</div>`
    + (tabsHtml(o.id || 'drawer', o.tabs, 'Ansichten') || '<p class="meta">keine Angaben</p>');
  d.setAttribute('aria-labelledby', 'drawer-title');
  d.querySelector('.close').onclick = closeDrawer;
  bindTabs(d); d.classList.add('open'); d.scrollTop = 0;
  if (o.afterRender) try { o.afterRender(d); } catch (e) { console.error(e); }
  try { d.querySelector('.close').focus({preventScroll: true}); } catch (e) {}
}
// copy text to the clipboard; without clipboard access select the <pre> next to the button
function copyText(btn, text) {
  const mark = () => { const pre = btn.parentNode && btn.parentNode.querySelector('pre'); if (!pre) return;
    const rg = document.createRange(); rg.selectNodeContents(pre); const s = getSelection(); s.removeAllRanges(); s.addRange(rg);
    btn.textContent = 'markiert: Strg+C'; };
  try { if (navigator.clipboard && navigator.clipboard.writeText) {
    navigator.clipboard.writeText(text).then(() => { btn.textContent = 'kopiert'; }, mark); return; } } catch (e) {}
  mark();
}
document.addEventListener('keydown', e => {
  if (e.key !== 'Escape') return;
  if (tipMode === 'info') { hideTip(); e.preventDefault(); return; }
  if (tipMode) hideTip();
  closeDrawer();
});

// ---- info placeholders in the static HTML (<span data-info="key">)
for (const el of document.querySelectorAll('[data-info]')) el.innerHTML = info(el.dataset.info);

// ---- "So liest du die Matrix"
(() => {
  const hb = $('#howto-body'); if (!hb) return;
  const li = (head, key) => `<li>${head}<span>${esc((gl(key) || {}).d || '')}</span></li>`;
  hb.innerHTML = `<p><b>Zeile</b> = ein Merkmal des Kerns (Regel-Methode, Datei, SQL-Update, Hotfix-Welle, Config-Schlüssel, Quest …).
    <b>Spalte</b> = eine Variante. <b>Zelle</b> = der Status dieses Merkmals in dieser Variante, darunter der Wert oder der Zustand pro Instanz.
    Die Karten oben zeigen den Fortschritt je Variante und Bereich; ein Klick auf einen Bereich filtert die Tabelle.</p>
    <h4>Status</h4><ul class="hl">${D.statuses.filter(k => SM[k]).map(k => li(chip(k), 'st.' + k)).join('')}</ul>
    <h4>Varianten</h4><ul class="hl">${D.variants.map(v => li(`<b>${esc(v.label)}</b>`, 'var.' + v.key)).join('')}</ul>
    <h4>Zeichen in einer Zelle</h4><ul class="hl"><li><b>🎮</b><span>im Spiel getestet (Eintrag in ${esc(D.verification_file || 'verification.yaml')})</span></li>
    <li><b>✋</b><span>Status manuell gesetzt in ${esc(D.verification_file || 'verification.yaml')}</span></li>
    <li><b>⚑</b><span>Hinweis der Erkennung, z. B. selbst gesetzte Teile, PTR oder nur ein Spielerbericht</span></li></ul>
    <h4>Details</h4><p>Ein Klick (oder Tab + Enter) auf eine Zeile öffnet rechts die Detailansicht mit den Reitern Übersicht, Quellen,
    Details, Verlauf und Eintrag; die Pfeiltasten wechseln den Reiter, Escape schließt. ⓘ erklärt einen Begriff: mit der Maus
    darüber, per Tastatur-Fokus oder durch Antippen.</p>`;
  const det = $('#howto');
  try { if (localStorage.getItem('vm.howto') === '1') det.open = true; } catch (e) {}
  det.addEventListener('toggle', () => { try { localStorage.setItem('vm.howto', det.open ? '1' : '0'); } catch (e) {} });
})();

// ---- cards
const cards = $('#cards');
for (const v of D.variants) {
  const sum = D.summary[v.key] || {};
  const tot = {}; let ingame = 0;
  for (const a in sum) { for (const k in sum[a]) { if (k === '_ingame') ingame += sum[a][k]; else tot[k] = (tot[k] || 0) + sum[a][k]; } }
  const assess = PROGRESS.reduce((a, k) => a + (tot[k] || 0), 0);
  const conf = (tot.confirmed || 0) + (tot.upstream || 0);
  const insts = D.instances.filter(i => i.variant === v.key);
  const c = document.createElement('div'); c.className = 'card'; c.dataset.variant = v.key;
  c.innerHTML = `<h2>${esc(v.label)}${info('var.' + v.key)}</h2><div class="sub">${v.planned ? 'geplant' : `Ruleset <b>${esc(v.ruleset)}</b> · Protokoll ${esc(v.protocol)}`}
    · ${insts.length ? insts.map(i => esc(i.name) + (i.realm ? ` (Realm ${esc(i.realm)})` : '')).join(', ') : 'keine Instanz'}
    ${v.note ? '<br>' + esc(v.note) : ''}</div>
    <div class="kpi">${assess ? (100 * conf / assess).toFixed(1) + ' %' : '–'}<small>bestätigt oder upstream, von ${assess} bewertbaren Zeilen${ingame ? ` · ${ingame}× im Spiel getestet` : ''}${info('ui.kpi')}</small></div>`;
  c.appendChild(bar(tot, v.label));
  let head = false;
  for (const a of D.areas) {
    const cnt = sum[a]; if (!cnt) continue;
    const n = PROGRESS.reduce((x, k) => x + (cnt[k] || 0), 0); if (!n) continue;
    if (!head) { head = true; const h = document.createElement('div'); h.className = 'arh'; h.innerHTML = 'Bereiche' + info('ui.areas'); c.appendChild(h); }
    const row = document.createElement('div'); row.className = 'arearow';
    row.innerHTML = `<span class="an"><button type="button" class="af" title="Tabelle filtern">${esc(a)}</button>${info('area.' + a)}</span><div></div><span class="n">${(cnt.confirmed||0)+(cnt.upstream||0)}/${n}</span>`;
    row.children[1].appendChild(bar(cnt, `${v.label} · ${a}`));
    row.querySelector('.af').onclick = () => { F.area.value = a; F.variant.value = v.key; apply(); $('#table').scrollIntoView({behavior:'smooth'}); };
    c.appendChild(row);
  }
  cards.appendChild(c);
}
$('#legend').innerHTML = `<span class="lh">Status${info('ui.legend')}</span>` + D.statuses.map(k => SM[k] ?
  `<span><i style="background:var(${SM[k][2]})"></i>${SM[k][1]} ${esc(SM[k][0])}${info('st.' + k)}</span>` : '').join('')
  + '<span>🎮 im Spiel getestet</span><span>✋ manuell</span><span>⚑ Hinweis</span>';
$('#thead').innerHTML = `<th scope="col">Merkmal${info('col.merkmal')}</th><th scope="col">Bereich${info('col.bereich')}</th>`
  + D.variants.map(v => `<th scope="col">${esc(v.label)}${info('var.' + v.key)}</th>`).join('');

// ---- filters
const F = { area: $('#f-area'), variant: $('#f-variant'), status: $('#f-status'), signal: $('#f-signal'), tag: $('#f-tag'),
            q: $('#f-q'), manual: $('#f-manual'), flags: $('#f-flags') };
F.area.innerHTML = '<option value="">alle Bereiche</option>' + D.areas.map(a => `<option>${esc(a)}</option>`).join('');
F.variant.innerHTML = '<option value="">jede Variante</option>' + D.variants.map(v => `<option value="${v.key}">${esc(v.label)}</option>`).join('');
F.status.innerHTML = '<option value="">jeder Status</option><option value="!done">nicht bestätigt</option>' +
  D.statuses.map(k => `<option value="${k}">${esc(SM[k][0])}</option>`).join('');
F.signal.innerHTML = '<option value="">jede Quelle</option>' + Object.entries(D.signals).map(([k, l]) => `<option value="${k}">${esc(l)}</option>`).join('');
const tagCount = {}; for (const r of D.rows) for (const t of r.tags) tagCount[t] = (tagCount[t] || 0) + 1;
F.tag.innerHTML = '<option value="">jedes Thema</option>' + Object.entries(tagCount).filter(e => e[1] > 1).sort((a, b) => b[1] - a[1])
  .slice(0, 150).map(([t, n]) => `<option value="${esc(t)}">${esc(t)} (${n})</option>`).join('');
for (const el of Object.values(F)) el.addEventListener(el.type === 'search' ? 'input' : 'change', () => apply());
$('#theme').onclick = () => { const r = document.documentElement; const dark = r.dataset.theme ? r.dataset.theme === 'dark' :
  matchMedia('(prefers-color-scheme: dark)').matches; r.dataset.theme = dark ? 'light' : 'dark'; };

let filtered = [], shown = 0;
function cellsOf(r) { return F.variant.value ? [[F.variant.value, r.cells[F.variant.value]]] : Object.entries(r.cells); }
function apply() {
  const q = F.q.value.trim().toLowerCase().split(/\s+/).filter(Boolean);
  filtered = D.rows.filter(r => {
    if (F.area.value && r.area !== F.area.value) return false;
    if (F.tag.value && !r.tags.includes(F.tag.value)) return false;
    const cs = cellsOf(r).filter(([k, c]) => c);
    if (F.variant.value && !cs.length) return false;
    if (F.status.value) { const ok = cs.some(([k, c]) => F.status.value === '!done' ? !['confirmed','na','info','upstream'].includes(c.status) : c.status === F.status.value);
      if (!ok) return false; }
    if (F.signal.value && !cs.some(([k, c]) => (c.signals || []).includes(F.signal.value))) return false;
    if (F.manual.checked && !cs.some(([k, c]) => c.auto === false)) return false;
    if (F.flags.checked && !cs.some(([k, c]) => (c.flags || []).length) && !r.tags.some(t => t === 'gemeinsam?' || t === 'DDL')) return false;
    if (q.length) { const hay = (r.id + ' ' + r.title + ' ' + r.sub + ' ' + r.tags.join(' ') + ' ' + (r.link || '') + ' ' +
        Object.values(r.cells).map(c => (c.value || '') + ' ' + (c.reason || '')).join(' ')).toLowerCase();
      if (!q.every(w => hay.includes(w))) return false; }
    return true;
  });
  shown = 0; $('#rows').innerHTML = ''; more();
  try { history.replaceState(null, '', '#' + new URLSearchParams(Object.fromEntries(Object.entries(F)
    .map(([k, el]) => [k, el.type === 'checkbox' ? (el.checked ? '1' : '') : el.value]).filter(e => e[1]))).toString()); } catch (e) {}
}
function more() {
  const tb = $('#rows'); const frag = document.createDocumentFragment();
  for (const r of filtered.slice(shown, shown + 300)) {
    const tr = document.createElement('tr'); tr.tabIndex = 0;
    tr.innerHTML = `<td class="t"><div class="title">${esc(r.title)}</div><div class="s">${esc(r.sub)}</div>
      ${r.tags.slice(0, 4).map(t => `<span class="tag ${t==='gemeinsam?'||t==='DDL'?'flag':''}">${esc(t)}</span>`).join('')}</td>
      <td class="a">${esc(r.area)}</td>` + VK.map(k => { const c = r.cells[k];
        if (!c) return '<td></td>';
        const flags = (c.flags || []).length ? ' ⚑' : ''; const ig = c.ingame ? ' 🎮' : ''; const man = c.auto === false ? ' ✋' : '';
        const inst = c.instances ? Object.values(c.instances)[0] : '';
        return `<td>${chip(c.status, ig + man + flags)}${c.value || inst ? `<span class="val">${esc(c.value || inst)}</span>` : ''}</td>`; }).join('');
    tr.onclick = () => openRow(r);
    tr.onkeydown = e => { if (e.target === tr && (e.key === 'Enter' || e.key === ' ')) { e.preventDefault(); openRow(r); } };
    frag.appendChild(tr);
  }
  tb.appendChild(frag); shown = Math.min(shown + 300, filtered.length);
  $('#count').textContent = `${filtered.length} von ${D.rows.length} Zeilen`;
  $('#more').style.display = shown < filtered.length ? 'block' : 'none';
  $('#more').textContent = `weitere ${Math.min(300, filtered.length - shown)} anzeigen`;
}
$('#more').onclick = more;

// ---- matrix row drawer
const empty = v => v === undefined || v === null || v === '' || (Array.isArray(v) && !v.length);
function fmtv(v) {
  if (v === true) return 'ja'; if (v === false) return 'nein';
  if (Array.isArray(v) && v.every(x => x === null || typeof x !== 'object')) return v.join('\n');
  if (v && typeof v === 'object') return JSON.stringify(v, null, 1);
  return String(v);
}
// kv({label: value}, {label: glossary key}) -> <dl>; empty values are left out
function kv(obj, inf) {
  const es = Object.entries(obj || {}).filter(e => !empty(e[1]));
  if (!es.length) return '';
  return '<dl class="kv">' + es.map(([k, v]) => `<dt>${esc(k)}${inf && inf[k] ? info(inf[k]) : ''}</dt><dd>${esc(fmtv(v))}</dd>`).join('') + '</dl>';
}
function fmtIngame(g) {
  if (empty(g) || g === false) return ''; if (g === true) return 'ja';
  if (typeof g === 'object' && !Array.isArray(g)) return [g.date, g.by, g.result, g.note].filter(x => !empty(x)).join(' · ') || 'ja';
  return fmtv(g);
}
const stLabel = s => (SM[s] || [s])[0];
const rowCells = r => D.variants.map(v => [v, (r.cells || {})[v.key]]).filter(x => x[1]);
function ovTab(r) {
  return rowCells(r).map(([v, c]) => card(v.label, kv({
      Erkennung: c.auto === false ? 'manuell (' + (D.verification_file || 'verification.yaml') + ')'
        + (c.auto_status ? ' · automatisch erkannt wäre: ' + stLabel(c.auto_status) : '') : 'automatisch erkannt',
      Begründung: c.reason, Wert: c.value, Hinweise: c.flags, Notiz: c.note, 'im Spiel getestet': fmtIngame(c.ingame)},
      {Erkennung: 'ui.auto', Begründung: 'ui.reason', Hinweise: 'ui.flags', 'im Spiel getestet': 'ui.ingame'}),
    {info: 'var.' + v.key, head: `<span class="dchs">${chip(c.status, c.ingame ? ' 🎮' : '')}${info('st.' + c.status)}</span>`})).join('');
}
const TIERS = ['client', 'community', 'report', 'reference', 'upstream', 'assumed'];
const TIER_EFFECT = {client: () => 'belegt allein: bestätigt',
  community: n => n >= 2 ? 'zwei unabhängige Quellen: bestätigt' : 'eine Quelle: ermittelt',
  report: () => 'nur beobachtet: ermittelt', reference: () => 'keine Forever-Evidenz', upstream: () => 'TrinityCore-Verhalten',
  assumed: () => 'als selbst gesetzt markiert'};
function sigHtml(sig) {
  const by = {}; for (const s of sig || []) { const t = STIER[s] || 'other'; (by[t] = by[t] || []).push(s); }
  const order = TIERS.filter(t => by[t]).concat(Object.keys(by).filter(t => !TIERS.includes(t)));
  return order.map(t => `<div class="sig"><span class="k">${esc((gl('tier.' + t) || {t}).t)}${info('tier.' + t)}</span>
    ${by[t].map(s => `<span class="tag src">${esc(D.signals[s] || s)}</span>`).join('')}
    ${TIER_EFFECT[t] ? `<span class="eff">→ ${esc(TIER_EFFECT[t](by[t].length))}</span>` : ''}</div>`).join('');
}
function srcTab(r) {
  return rowCells(r).map(([v, c]) => {
    const sig = c.signals || [];
    const inst = c.instances && typeof c.instances === 'object' && Object.keys(c.instances).length ? c.instances : null;
    if (!c.source && !sig.length && empty(c.evidence) && !c.file && !fmtIngame(c.ingame) && !inst) return '';
    const body = kv({Quelle: c.source, Bewertung: c.reason}, {Bewertung: 'ui.reason'})
      + (sig.length ? `<div class="kvh">Quellen-Signale${info('ui.signals')}</div>` + sigHtml(sig) : '')
      + kv({Belege: c.evidence, Datei: c.file, 'im Spiel getestet': fmtIngame(c.ingame)}, {Belege: 'ui.evidence', 'im Spiel getestet': 'ui.ingame'})
      + (inst ? `<div class="kvh">Instanzen${info('ui.instances')}</div>` + kv(inst) : '');
    return card(v.label, body, {info: 'var.' + v.key, head: `<span class="dchs">${chip(c.status)}${info('st.' + c.status)}</span>`});
  }).join('');
}
function detTab(r) {
  const det = Object.entries(r.details || {}).filter(e => !empty(e[1]));
  if (!det.length) return '';
  const long = v => { const s = fmtv(v); return s.length > 120 || s.includes('\n'); };
  const sh = det.filter(e => !long(e[1])), lg = det.filter(e => long(e[1]));
  let h = sh.length ? card('Allgemein', kv(Object.fromEntries(sh)), {info: 'ui.details'}) : '';
  lg.forEach(([k, v], i) => { h += card(k, `<pre>${esc(fmtv(v))}</pre>`, {info: !sh.length && !i ? 'ui.details' : ''}); });
  return h;
}
// extra drawer tabs for matrix rows: ROW_TABS[key] = {label, html: r => html ('' hides the tab), count?: r => n};
// shown between Details and Eintrag (HIST_JS adds 'verlauf')
const ROW_TABS = {};
function openRow(r) {
  const yaml = `${r.id}:\n` + D.variants.filter(v => !v.planned).map(v => `  ${v.key}:\n    status: ${((r.cells || {})[v.key] || {}).status || 'unknown'}\n    source: ""\n    # ingame: {date: ${new Date().toISOString().slice(0,10)}, by: , result: ok}`).join('\n');
  const extra = Object.entries(ROW_TABS).map(([key, t]) => {
    try { return {key, label: t.label || key, html: t.html(r) || '', count: t.count ? t.count(r) : undefined}; }
    catch (e) { console.error(e); return null; } }).filter(Boolean);
  const ndet = Object.values(r.details || {}).filter(v => !empty(v)).length;
  const tags = r.tags || [];
  openDrawer({id: 'row', ident: r.id, title: r.title,
    meta: esc(r.area) + info('area.' + r.area) + (r.link ? ' · ' + esc(r.link) : ''),
    sub: (r.sub ? `<p>${esc(r.sub)}</p>` : '') + (tags.length ? '<div>' + tags.map(t => `<span class="tag ${t==='gemeinsam?'||t==='DDL'?'flag':''}">${esc(t)}</span>`).join('') + '</div>' : ''),
    tabs: [{key: 'overview', label: 'Übersicht', html: ovTab(r)}, {key: 'sources', label: 'Quellen', html: srcTab(r)},
           {key: 'details', label: 'Details', html: detTab(r), count: ndet || undefined}].concat(extra,
           [{key: 'entry', label: 'Eintrag', html: card('Eintrag für ' + (D.verification_file || 'verification.yaml'),
              `<div class="yaml"><button type="button" class="copy">kopieren</button><pre>${esc(yaml)}</pre></div>`, {info: 'ui.yaml'})}]),
    afterRender: d => { const b = d.querySelector('.yaml .copy'); if (b) b.onclick = () => copyText(b, yaml); }});
}

// restore filters from the URL hash
try { const p = new URLSearchParams(location.hash.slice(1)); for (const [k, el] of Object.entries(F)) { const v = p.get(k);
  if (v !== null) { if (el.type === 'checkbox') el.checked = v === '1'; else el.value = v; } } } catch (e) {}
apply();
"""


# ------------------------------------------------------------------------------------------- history: trend + changes
HIST_CSS = r"""
.trend{margin:6px 0 8px;position:relative}
.trend svg{display:block;width:100%;height:64px;overflow:visible}
.trend .ax{fill:var(--ink-2);font-size:10.5px;font-variant-numeric:tabular-nums}
.trend .grid{stroke:var(--line);stroke-width:1}
.trend .ln{fill:none;stroke:var(--ink-2);stroke-width:2;stroke-linejoin:round;stroke-linecap:round}
.trend .pt{fill:var(--accent);stroke:var(--surface);stroke-width:2}
.trend .hx{stroke:var(--ink-2);stroke-width:1;stroke-dasharray:2 2}
.trend .hp{fill:var(--surface);stroke:var(--ink);stroke-width:2}
.trend .note{font-size:12px;color:var(--ink-2)}
#changes{margin:0 0 14px}
#changes .sum{color:var(--ink-2);font-size:12.5px;margin-bottom:6px}
#changes details{border-top:1px solid var(--line);padding:6px 0}
#changes summary{cursor:pointer;font-size:13px;font-weight:560}
#changes summary span{font-weight:400;color:var(--ink-2);margin-left:6px}
#changes ul{list-style:none;margin:6px 0 0;padding:0}
#changes li{margin:0}
#changes .ch{display:flex;flex-wrap:wrap;gap:4px 8px;align-items:center;width:100%;padding:4px 6px;border-radius:6px;
font-size:12.5px;cursor:pointer}
#changes .ch:hover,#changes .ch:focus-visible{background:var(--surface-2);outline:none}
#changes .ch[aria-disabled="true"]{cursor:default;opacity:.75}
#changes .ch .t{font-weight:560;word-break:break-word;min-width:0}
#changes .ch .k{color:var(--ink-2)}
#changes .ch .v{color:var(--ink-2);max-width:100%;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
.chl{margin-top:6px}.chl>div{display:flex;flex-wrap:wrap;gap:4px 8px;align-items:center;padding:4px 0;font-size:12.5px;
border-top:1px solid var(--line)}.chl>div:first-child{border-top:0}
.chl .k{color:var(--ink-2)}.chl .v{color:var(--ink-2);max-width:100%;overflow-wrap:anywhere}
"""

HIST_JS = r"""
(() => {
const H = D.history || {enabled: false, trend: [], changes: []};
const VL = Object.fromEntries(D.variants.map(v => [v.key, v.label]));
const pct = x => (100 * x).toFixed(1) + ' %';
const day = u => u ? u.replace('T', ' ').replace('Z', ' UTC') : '';
const sha = c => (c || '').split(' ')[0];

// ---- trend chart per variant card: (confirmed+upstream)/assessable per snapshot of the same mode
function trend(card, vk) {
  const pts = H.trend.map(t => ({t, k: (t.kpi || {})[vk]})).filter(p => p.k && p.k[1] > 0)
    .map(p => ({utc: p.t.utc, commit: p.t.commit, dirty: p.t.dirty, v: p.k[0] / p.k[1], n: p.k}));
  const box = document.createElement('div'); box.className = 'trend';
  const kpi = card.querySelector('.kpi'); if (kpi) kpi.after(box); else card.appendChild(box);
  if (!H.enabled) { box.innerHTML = '<div class="note">Verlauf abgeschaltet (--no-history).</div>'; return; }
  if (pts.length < 2) { box.innerHTML = `<div class="note">${pts.length ? 'Erster Lauf dieses Modus: der Trend beginnt jetzt.' : 'Keine bewertbaren Zeilen.'}</div>`; return; }
  const draw = () => {
    const W = Math.max(box.clientWidth, 160), Ht = 64, L = 46, R = 8, T = 6, B = 6;
    let lo = Math.min(...pts.map(p => p.v)), hi = Math.max(...pts.map(p => p.v));
    if (hi - lo < 0.01) { const m = (hi + lo) / 2; lo = Math.max(0, m - 0.005); hi = Math.min(1, lo + 0.01); }
    const last = pts.length - 1;
    const x = i => L + (W - L - R) * i / last, y = v => T + (Ht - T - B) * (1 - (v - lo) / (hi - lo));
    const d = pts.map((p, i) => (i ? 'L' : 'M') + x(i).toFixed(1) + ' ' + y(p.v).toFixed(1)).join(' ');
    box.innerHTML = `<svg viewBox="0 0 ${W} ${Ht}" role="img" aria-label="Trend ${esc(VL[vk])}: ${pct(pts[0].v)} bis ${pct(pts[last].v)} über ${pts.length} Läufe">
      <line class="grid" x1="${L}" x2="${W - R}" y1="${y(hi)}" y2="${y(hi)}"/><line class="grid" x1="${L}" x2="${W - R}" y1="${y(lo)}" y2="${y(lo)}"/>
      <text class="ax" x="${L - 6}" y="${y(hi) + 4}" text-anchor="end">${pct(hi)}</text>
      <text class="ax" x="${L - 6}" y="${y(lo) + 2}" text-anchor="end">${pct(lo)}</text>
      <path class="ln" d="${d}"/><circle class="pt" r="4.5" cx="${x(last)}" cy="${y(pts[last].v)}"/>
      <line class="hx" y1="${T}" y2="${Ht - B}" style="display:none"/><circle class="hp" r="4" style="display:none"/>
      <rect x="0" y="0" width="${W}" height="${Ht}" fill="transparent"/></svg>`;
    const svg = box.querySelector('svg'), hx = svg.querySelector('.hx'), hp = svg.querySelector('.hp');
    const show = e => { const r = svg.getBoundingClientRect(); const px = (e.clientX - r.left) * W / r.width;
      const i = Math.max(0, Math.min(last, Math.round((px - L) / ((W - L - R) / last)))); const p = pts[i];
      hx.setAttribute('x1', x(i)); hx.setAttribute('x2', x(i)); hx.style.display = '';
      hp.setAttribute('cx', x(i)); hp.setAttribute('cy', y(p.v)); hp.style.display = '';
      if (tipPinned) return; if (tipBtn) hideTip();
      tip.textContent = `${day(p.utc)} · ${sha(p.commit)}${p.dirty ? ' (lokal geändert)' : ''} · ${pct(p.v)} (${p.n[0]}/${p.n[1]})`;
      tip.classList.remove('rich'); tip.style.display = 'block'; tipMode = 'trend';
      tip.style.left = Math.min(e.clientX + 12, innerWidth - tip.offsetWidth - 8) + 'px'; tip.style.top = (e.clientY + 14) + 'px'; };
    svg.addEventListener('mousemove', show); svg.addEventListener('mouseenter', show);
    svg.addEventListener('mouseleave', () => { if (tipMode === 'trend') hideTip(); hx.style.display = 'none'; hp.style.display = 'none'; });
  };
  draw(); let w = box.clientWidth;
  if (window.ResizeObserver) new ResizeObserver(() => { if (box.clientWidth !== w) { w = box.clientWidth; draw(); } }).observe(box);
}
for (const c of document.querySelectorAll('#cards .card[data-variant]')) trend(c, c.dataset.variant);

// ---- "Seit dem letzten Lauf"
const byId = Object.fromEntries(D.rows.map(r => [r.id, r]));
const CH = {}; for (const c of H.changes) (CH[c.id] = CH[c.id] || []).push(c);
const KIND = {status: 'Status', new: 'neu', removed: 'entfernt', value: 'Wert'};
const dash = '<span class="k">–</span>';
function what(c) {
  if (c.kind === 'status') return `<span class="k">${esc(VL[c.variant] || c.variant)}:</span> ${c.old ? chip(c.old) : dash} → ${c.new ? chip(c.new) : dash}`;
  if (c.kind === 'new') return '<span class="k">neu:</span> ' + Object.entries(c.new || {}).filter(e => e[1] !== 'na')
    .map(([k, s]) => chip(s, ' · ' + esc(VL[k] || k))).join(' ');
  if (c.kind === 'removed') return '<span class="k">entfernt (war: ' + esc(Object.entries(c.old || {}).filter(e => e[1] !== 'na')
    .map(([k, s]) => (VL[k] || k) + ' ' + (SM[s] || [s])[0]).join(', ')) + ')</span>';
  const t = (c.old ?? '–') + ' → ' + (c.new ?? '–');
  return `<span class="k">${esc(VL[c.variant] || c.variant)}:</span> <span class="v" title="${esc(t)}">${esc(t)}</span>`;
}
const sec = $('#changes');
const title = `<h2>Seit dem letzten Lauf${info('ui.changes')}</h2>`;
if (!H.enabled) sec.innerHTML = title + '<div class="sum">Verlauf abgeschaltet (--no-history).</div>';
else if (!H.previous) sec.innerHTML = title + `<div class="sum">Erster Lauf im Modus <b>${esc(H.mode)}</b>: noch kein früherer Lauf zum Vergleichen. Der Trend beginnt jetzt.</div>`;
else {
  const P = H.previous; const total = H.total_changes ?? H.changes.length;
  const h = title + `<div class="sum">verglichen mit dem Lauf vom ${esc(day(P.utc))} · ${esc(P.branch || '')} ${esc(P.commit || '')}${P.dirty ? ' (lokal geändert)' : ''} · Modus ${esc(H.mode)} · `;
  if (!total) sec.innerHTML = h + '<b>keine Änderungen</b>.</div>';
  else {
    sec.innerHTML = h + `<b>${total}</b> Änderung${total === 1 ? '' : 'en'}${H.truncated ? ` (die ersten ${H.changes.length} gezeigt)` : ''}</div>`;
    const groups = {}; for (const c of H.changes) (groups[c.area] = groups[c.area] || []).push(c);
    const order = D.areas.filter(a => groups[a]).concat(Object.keys(groups).filter(a => !D.areas.includes(a)));
    const LIM = 100;
    for (const a of order) {
      const list = groups[a]; const n = {}; for (const c of list) n[c.kind] = (n[c.kind] || 0) + 1;
      const det = document.createElement('details'); det.open = H.changes.length <= 40 || order.length === 1;
      det.innerHTML = `<summary>${esc(a)}<span>${list.length} · ${Object.entries(n).map(([k, x]) => x + '× ' + KIND[k]).join(', ')}</span></summary><ul></ul>`;
      const ul = det.querySelector('ul'); const mb = document.createElement('button'); mb.className = 'more'; let done = 0;
      const add = () => {
        for (const c of list.slice(done, done + LIM)) {
          const li = document.createElement('li'); const r = byId[c.id];
          li.innerHTML = `<div class="ch" role="button" tabindex="${r ? 0 : -1}" ${r ? '' : 'aria-disabled="true"'} title="${esc(c.id)}"><span class="t">${esc(r ? r.title : c.id)}</span>${what(c)}</div>`;
          if (r) { const b = li.firstChild; b.onclick = () => openRow(r);
            b.onkeydown = e => { if (e.key === 'Enter' || e.key === ' ') { e.preventDefault(); openRow(r); } }; }
          ul.appendChild(li);
        }
        done = Math.min(done + LIM, list.length); mb.style.display = done < list.length ? '' : 'none';
        mb.textContent = `weitere ${Math.min(LIM, list.length - done)} von ${list.length - done} anzeigen`;
      };
      mb.onclick = add; det.appendChild(mb); add(); sec.appendChild(det);
    }
  }
}

// ---- drawer: the row's changes since the last run as the tab "Verlauf" (hidden when the row has none)
ROW_TABS.verlauf = {label: 'Verlauf', count: r => (CH[r.id] || []).length || undefined,
  html: r => { const cs = CH[r.id]; if (!cs || !cs.length) return ''; const P = H.previous || {};
    return card('Seit dem letzten Lauf', '<div class="chl">' + cs.map(c => `<div>${what(c)}</div>`).join('') + '</div>', {info: 'ui.history',
      sub: P.utc ? `verglichen mit dem Lauf vom ${day(P.utc)} · ${sha(P.commit)}${P.dirty ? ' (lokal geändert)' : ''}` : ''}); }};
})();
"""


# ------------------------------------------------------------------------- Forever-Daten: saved forever_data checks
FD_CSS = r"""
#fdata{margin:0 0 14px}
#fdata>h2{display:flex;align-items:center}
#fdata .sum{color:var(--ink-2);font-size:12.5px;margin-bottom:8px}
#fdata .howfd{font-size:12.5px;margin:0 0 10px;color:var(--ink)}
#fdata .howfd b{font-weight:600}
#fdata code{font:11.5px ui-monospace,Menlo,Consolas,monospace;background:var(--surface-2);border-radius:4px;padding:1px 5px;
word-break:break-all}
#fdata .fdcards,#fdata .fdgrid{display:grid;grid-template-columns:repeat(auto-fit,minmax(260px,1fr));gap:10px;margin:8px 0 12px}
#fdata .fdcards .dc,#fdata .fdgrid .dc{margin:0;min-width:0}
#fdata .fdn{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:6px;margin:8px 0}
#fdata .fdn div{background:var(--surface-2);border-radius:6px;padding:5px 7px;min-width:0}
#fdata .fdn dt{font-size:11.5px;color:var(--ink-2);display:flex;align-items:center}
#fdata .fdn dd{margin:0;font-size:18px;font-weight:650;font-variant-numeric:tabular-nums}
#fdata .fdn dd small{display:block;font-size:11px;font-weight:400;color:var(--ink-2)}
#fdata .fdline{font-size:12px;color:var(--ink-2);margin:4px 0;display:flex;flex-wrap:wrap;align-items:center;gap:2px 6px}
#fdata .old{color:var(--st-missing);font-weight:600}
#fdata .vbar{display:flex;gap:2px;height:12px;border-radius:4px;overflow:hidden;margin:6px 0 4px;background:var(--surface-2)}
#fdata .vbar span{display:block;height:100%;min-width:2px}
#fdata .vleg{list-style:none;margin:0;padding:0;font-size:12px;display:grid;gap:1px}
#fdata .vleg li{display:flex;align-items:center;gap:5px;min-width:0}
#fdata .vleg i{flex:none;width:10px;height:10px;border-radius:3px}
#fdata .vleg b{margin-left:auto;font-weight:600;font-variant-numeric:tabular-nums}
#fdata .spark{display:inline-block;vertical-align:middle}
#fdata .spark polyline{fill:none;stroke:var(--ink-2);stroke-width:1.5;stroke-linejoin:round}
#fdata .spark circle{fill:var(--accent)}
#fdata .acts{display:flex;flex-wrap:wrap;gap:6px;margin-top:8px}
#fdata .btn{font:inherit;font-size:12px;border-radius:6px;border:1px solid var(--line);background:var(--surface);color:var(--ink);
cursor:pointer;padding:3px 9px}
#fdata .btn:hover{background:var(--surface-2)}
#fdata .btn:focus-visible,#fdata .fdrow:focus-visible,#fdata summary:focus-visible{outline:2px solid var(--accent);outline-offset:1px}
#fdata .btn[aria-pressed="true"]{border-color:var(--accent);color:var(--accent);font-weight:600}
#fdata .fdw{overflow-x:auto;max-width:100%}
#fdata table{min-width:0;width:100%}
#fdata th,#fdata td{padding:5px 8px;font-size:12.5px}
#fdata th{position:static}
#fdata tbody tr{cursor:default}
#fdata td.n,#fdata th.n{text-align:right;font-variant-numeric:tabular-nums;white-space:nowrap}
#fdata td .lk{display:block;font-size:11px;color:var(--ink-2)}
#fdata .note{font-size:12px;color:var(--ink-2);margin:6px 0 0;display:flex;align-items:flex-start;gap:2px}
#fdata ul.combo{list-style:none;margin:6px 0 0;padding:0;font-size:12.5px}
#fdata ul.combo li{display:flex;gap:8px;padding:2px 0;border-bottom:1px solid var(--line)}
#fdata ul.combo li b{margin-left:auto;font-variant-numeric:tabular-nums}
#fdata details.fdg{border-top:1px solid var(--line);padding:6px 0}
#fdata details.fdg summary{cursor:pointer;font-size:13px;font-weight:600;display:flex;flex-wrap:wrap;align-items:center;gap:2px 6px}
#fdata details.fdg summary .k{font-weight:400;color:var(--ink-2);font-size:12px}
#fdata details.fdg summary .ex{font-weight:400;color:var(--ink-2);font-size:11.5px;flex-basis:100%}
#fdata .fdlist{display:grid;gap:3px;margin:6px 0 0}
#fdata .fdrow{all:unset;box-sizing:border-box;display:flex;flex-wrap:wrap;align-items:center;gap:3px 8px;padding:6px 8px;
border-radius:6px;border:1px solid var(--line);cursor:pointer;font-size:12.5px;min-width:0;overflow-wrap:anywhere}
#fdata .fdrow:hover{background:var(--surface-2)}
#fdata .fdrow .t{font-weight:600;min-width:0}
#fdata .fdrow .fl{color:var(--ink-2);font-size:12px}
#fdata .fdrow .vv{flex-basis:100%;color:var(--ink-2);font-size:12px;min-width:0}
#fdata .fdrow .vv b{color:var(--ink);font-weight:560}
#fdata .fdrow .sbs{flex-basis:100%;display:flex;flex-wrap:wrap;gap:3px}
.sb{display:inline-flex;align-items:center;gap:3px;font-size:11.5px;border:1px solid var(--line);border-radius:4px;padding:0 5px;
color:var(--ink);background:var(--surface);white-space:nowrap}
.sb .sy{font-weight:700}
.sb.s-confirms{border-color:var(--st-confirmed)}.sb.s-confirms .sy{color:var(--st-confirmed)}
.sb.s-contradicts{border-color:var(--st-missing);border-style:dashed}.sb.s-contradicts .sy{color:var(--st-missing)}
.sb.s-no_data{color:var(--ink-2);border-style:dotted}
.sb.s-lookup{color:var(--ink-2);font-style:italic}
.sb .ne{font-style:normal;color:var(--ink-2)}
.sr{position:absolute;width:1px;height:1px;padding:0;margin:-1px;overflow:hidden;clip:rect(0,0,0,0);white-space:nowrap;border:0}
.vchip{display:inline-flex;gap:5px;align-items:center;font-size:12px;border-radius:999px;padding:1px 9px 1px 3px;
background:var(--surface-2);white-space:nowrap}
.vchip b{display:inline-grid;place-items:center;width:17px;height:17px;border-radius:50%;font-size:10.5px;color:var(--chip-ink)}
.fdk{display:grid;grid-template-columns:150px 1fr;gap:4px 10px;font-size:12.5px;margin:6px 0 0}
.fdk dt{color:var(--ink-2);display:flex;align-items:flex-start}.fdk dd{margin:0;min-width:0;overflow-wrap:anywhere}
.fdk pre{margin:0}
.fdtodo{margin:6px 0 0;padding-left:18px;font-size:12.5px}.fdtodo li{margin:3px 0}
.fdcmd p{font-size:12.5px;margin:10px 0 2px;color:var(--ink-2)}
.fdcmd .yaml pre{padding-right:78px}
@media (max-width:640px){#fdata .fdn{grid-template-columns:1fr 1fr 1fr}#fdata .fdn dd{font-size:16px}
.fdk{grid-template-columns:1fr;gap:0 10px}.fdk dd{margin-bottom:5px}}
"""

FD_JS = r"""
(() => {
const FD = D.forever_data || {enabled: false};
const H = D.history || {trend: []};
const sec = $('#fdata');
const title = `<h2>Forever-Daten${info('area.Forever-Daten')}</h2>`;
if (!FD.enabled) { sec.innerHTML = title + '<div class="sum">abgeschaltet (--no-forever-data).</div>'; return; }
// entity verdicts of tools/forever_data/check.py -> matrix status colours (its status_suggestion); order = check.py PRIORITY
const VS = {missing_in_ours: 'missing', ours_outside_interval: 'missing', ours_differs: 'missing', de_missing_in_ours: 'missing',
  de_differs: 'missing', de_objective_missing_in_ours: 'missing', de_objective_differs: 'missing', sources_disagree: 'unknown',
  only_in_ours: 'unknown', de_objective_no_source: 'missing', single_source: 'determined', low_samples: 'na',
  de_no_source: 'na', agree: 'confirmed', no_data: 'na'};
const VORDER = Object.keys(VS);
const vsort = o => Object.entries(o || {}).sort((a, b) => { const i = VORDER.indexOf(a[0]), j = VORDER.indexOf(b[0]);
  return (i < 0 ? 99 : i) - (j < 0 ? 99 : j); });
const vlab = v => (gl('v.' + v) || {}).t || v;
const vcol = v => (SM[VS[v] || 'na'] || SM.na)[2];
const vchip = v => { const m = SM[VS[v] || 'na'] || SM.na;
  return `<span class="vchip"><b style="background:var(${m[2]})" aria-hidden="true">${m[1]}</b>${esc(vlab(v))}</span>`; };
const SN = {foreverdb: 'ForeverDB', wowhead: 'Wowhead', client: 'Client', ours: 'unser Kern', questiedb: 'QuestieDB', warcraftdb: 'WarcraftDB'};
const sn = s => SN[s] || (gl('src.' + s) || {}).t || s;
const LOOKUP = ['questiedb', 'warcraftdb'], PRIMARY = ['foreverdb', 'wowhead', 'client'];
const NOUN = {quest: 'Quests', npc: 'NPCs', loot: 'NPCs mit gemessenem Loot', 'texts-de': 'Quests mit deutschem Text', gaps: 'fehlende IDs'};
const EK = {quest: 'Quest', npc: 'NPC', object: 'Objekt', item: 'Gegenstand'};
const EKS = {quest: 'Quests', npc: 'NPCs', object: 'Objekte', item: 'Gegenstände'};
const num = n => n == null ? '–' : Number(n).toLocaleString('de-DE');
const age = h => h == null ? '?' : h < 48 ? h.toFixed(1).replace('.', ',') + ' h' : (h / 24).toFixed(1).replace('.', ',') + ' Tage';
const sumv = o => Object.values(o || {}).reduce((a, n) => a + (Number(n) || 0), 0);
const byId = Object.fromEntries((D.rows || []).map(r => [r.id, r]));
const kinds = Object.values(FD.kinds || {});
const KB = Object.fromEntries(kinds.map(k => [k.kind, k]));
// a finding's values are JSON-ish strings (check.py _short): 'true'/'false' -> ja/nein, null -> –
const fv = x => x === undefined || x === null || x === '' ? '–' : x === 'true' || x === true ? 'ja' : x === 'false' || x === false ? 'nein' : String(x);
const groupOf = (k, f) => k.kind === 'gaps' ? 'exists:' + (f.ekind || '?') : String(f.field || '').startsWith('item:') ? 'item' : String(f.field || '');
const ginfo = g => g.startsWith('exists:') ? 'f.exists' : gl('f.' + g) ? 'f.' + g : '';
const glab = g => g.startsWith('exists:') ? 'existiert – ' + (EKS[g.slice(7)] || g.slice(7)) : (gl('f.' + g) || {}).t || g;
function srcsOf(f) {
  if (Array.isArray(f.sources) && f.sources.length) return f.sources;
  // older matrix.json without per-source data: rebuild what the old keys tell
  const ev = f.evidence || [], out = [];
  for (const s of PRIMARY) if (f[s] != null) out.push({src: s, value: f[s], state: ev.includes(s) ? 'confirms' : 'no_data'});
  if ('ours' in f) out.push({src: 'ours', value: f.ours, state: 'ours'});
  return out;
}
function expected(f) {
  if (f.suggested_chance != null) return f.suggested_chance + ' %';
  const ss = srcsOf(f), c = ss.find(s => s.state === 'confirms' && s.evidence !== false && PRIMARY.includes(s.src) && s.value != null);
  if (c) return c.value;
  for (const s of PRIMARY) { const x = ss.find(y => y.src === s && y.value != null); if (x) return x.value; }
  return null;
}
const STW = {confirms: 'bestätigt', contradicts: 'widerspricht', no_data: 'keine Daten', ours: 'unser Wert', lookup: 'nachgeschlagen'};
function badge(s) {
  let sy = '?', st = s.state, txt = STW[st] || st || '';
  if (st === 'confirms') sy = '✓'; else if (st === 'contradicts') sy = '✗'; else if (st === 'no_data') sy = '–';
  else if (st === 'lookup') { if (s.agrees === true) { sy = '≈'; txt = 'passt (nur Nachschlagen)'; } else if (s.agrees === false) { sy = '≠'; txt = 'passt nicht (nur Nachschlagen)'; } else { sy = '·'; txt = 'nachgeschlagen'; } }
  else if (st === 'ours') return '';
  const extra = (s.evidence === false ? ' <span class="ne">kein Beleg</span>' : '') + (s.matches_ours ? ' <span class="ne">= unser Wert</span>' : '');
  return `<span class="sb s-${esc(st)}" title="${esc(sn(s.src) + ': ' + txt)}"><span class="sy" aria-hidden="true">${sy}</span>${esc(sn(s.src))}<span class="sr"> ${esc(txt)}</span>${extra}</span>`;
}
function spark(kind) {
  const pts = (H.trend || []).map(t => (t.fd || {})[kind]).filter(x => x && x[0] != null).map(x => x[0]);
  if (pts.length < 2) return '';
  const W = 70, Ht = 18, lo = Math.min(...pts), hi = Math.max(...pts), d = hi - lo || 1;
  const xy = pts.map((v, i) => [(W - 4) * i / (pts.length - 1) + 2, Ht - 2 - (Ht - 4) * (v - lo) / d]);
  const dl = pts[pts.length - 1] - pts[pts.length - 2];
  return `<span class="fdline">Verlauf umsetzbar${info('fd.trend')} <svg class="spark" width="${W}" height="${Ht}" viewBox="0 0 ${W} ${Ht}" role="img" aria-label="umsetzbar über ${pts.length} Läufe: ${pts.join(', ')}"><polyline points="${xy.map(p => p.map(v => v.toFixed(1)).join(',')).join(' ')}"/><circle r="2.5" cx="${xy[xy.length - 1][0]}" cy="${xy[xy.length - 1][1]}"/></svg> ${dl ? (dl > 0 ? '+' : '−') + Math.abs(dl) : '±0'} seit dem letzten Lauf</span>`;
}
// stacked verdict bar (role=img with a text label) + legend with the counts in words
function vbar(counts, what) {
  const es = vsort(counts).filter(e => e[1] > 0), tot = es.reduce((a, e) => a + e[1], 0);
  if (!tot) return '<div class="fdline">keine Verdicts</div>';
  const lbl = what + ': ' + es.map(([v, n]) => vlab(v) + ' ' + n).join(', ');
  return `<div class="vbar" role="img" aria-label="${esc(lbl)}">` + es.map(([v, n]) =>
      `<span data-tip="${esc(vlab(v) + ': ' + num(n) + ' (' + (100 * n / tot).toFixed(1).replace('.', ',') + ' %)')}" style="flex:${n};background:var(${vcol(v)})"></span>`).join('') + '</div>'
    + '<ul class="vleg">' + es.map(([v, n]) => `<li><i style="background:var(${vcol(v)})" aria-hidden="true"></i>${esc(vlab(v))}${info('v.' + v)}<b>${num(n)}</b></li>`).join('') + '</ul>';
}
const dlh = rows => '<dl class="fdk">' + rows.filter(r => r && !empty(r[1])).map(([k, v, ik]) => `<dt>${esc(k)}${ik ? info(ik) : ''}</dt><dd>${v}</dd>`).join('') + '</dl>';
const pv = x => { const s = fv(x); return s.length > 70 || s.includes('\n') ? `<pre>${esc(s)}</pre>` : esc(s); };

// ---------------- header + one card per kind
let h = title + `<div class="sum">gespeicherte Prüfungen aus <b>${esc(FD.dir)}</b>/check (nur gelesen, nie neu geprüft) · Warnung ab ${esc(FD.max_age_days)} Tagen Alter</div>
<p class="howfd">So liest du diesen Abschnitt: Eine <b>Entität</b>${info('fd.entity')} ist ein geprüftes Ding (eine Quest, ein NPC, eine fehlende ID).
Für jedes geprüfte Feld einer Entität gibt es einen <b>Befund</b>${info('fd.finding')}: unser Wert gegen ForeverDB, Wowhead Forever und den Client.
<b>Umsetzbar</b>${info('fd.actionable')} sind die Befunde, bei denen unser Wert fehlt oder abweicht und genug Forever-Quellen dasselbe sagen – ein Hinweis zum Prüfen, kein bestätigter Fehler.
Ein Klick auf einen Befund unten zeigt, welche Quelle was gesagt hat.</p><div class="fdcards">`;
for (const k of kinds) {
  if (k.error || k.exists === false) {
    h += card(k.label || k.kind, `<p class="note">${esc(k.error || 'Datei fehlt')}</p><div class="fdline">neu erzeugen${info('fd.check')}</div><code>${esc(k.rerun || '')}</code>`, {cls: 'fdk-' + domId(k.kind)});
    continue;
  }
  const nf = sumv(k.finding_verdicts);
  const body = `<dl class="fdn"><div><dt>Entitäten${info('fd.entity')}</dt><dd>${num(k.entities)}<small>${esc(NOUN[k.kind] || '')}</small></dd></div>
    <div><dt>Befunde${info('fd.finding')}</dt><dd>${num(nf || null)}<small>geprüfte Felder</small></dd></div>
    <div><dt>umsetzbar${info('fd.actionable')}</dt><dd>${num(k.actionable)}<small>bei ${num(k.actionable_entities)} Entitäten</small></dd></div></dl>
    <div class="fdline">Urteil je Entität${info('fd.verdicts')}</div>${vbar(k.entity_verdicts, k.label + ', Entitäten')}
    ${spark(k.kind)}
    <div class="fdline${k.stale ? ' old' : ''}">Prüfung ${age(k.age_hours)} alt${k.stale ? ' ⚠ veraltet' : ''}${info('fd.age')}${k.generated ? ' · ' + esc(String(k.generated).slice(0, 16).replace('T', ' ')) : ''}</div>
    <div class="acts"><button type="button" class="btn" data-go="${esc(k.kind)}">Befunde ansehen</button>${byId['fdata.' + k.kind] ? `<button type="button" class="btn" data-row="fdata.${esc(k.kind)}">Matrix-Zeile öffnen</button>` : ''}</div>
    <div class="fdline">neu prüfen${info('fd.check')} <code>${esc(k.rerun || '')}</code></div>`
    + (k.kind === 'gaps' ? `<p class="note">Quest- und NPC-Lücken sind dieselben Fälle wie „existiert – fehlt bei uns“ unter Quests bzw. NPCs.${info('fd.gaps_overlap')}</p>` : '');
  h += card(k.label || k.kind, body, {cls: 'fdk-' + domId(k.kind)});
}
h += '</div>';

// ---------------- per kind: source support, evidence combos, grouped findings
function supTable(sup, lookups) {
  const srcs = PRIMARY.concat(LOOKUP).filter(s => sup && sup[s]);
  if (!srcs.length) return '<p class="note">keine Angaben (keine Befunde oder ältere matrix.json ohne Quellen-Daten)</p>';
  return '<div class="fdw"><table><thead><tr><th>Quelle</th><th class="n">bestätigt</th><th class="n">widerspricht</th><th class="n">keine Daten</th></tr></thead><tbody>'
    + srcs.map(s => { const r = sup[s] || {}, lk = LOOKUP.includes(s);
        return `<tr><td>${esc(sn(s))}${info('src.' + s)}${lk ? '<span class="lk">nur Nachschlagen: passt / passt nicht</span>' : ''}</td><td class="n">${num(r.confirms || 0)}</td><td class="n">${num(r.contradicts || 0)}</td><td class="n">${num(r.no_data || 0)}</td></tr>`; }).join('')
    + '</tbody></table></div>'
    + (lookups && lookups.length ? '' : '<p class="note">QuestieDB / WarcraftDB waren bei dieser Prüfung nicht geladen.</p>');
}
function supCard(k) {
  const a = k.source_support, all = k.source_support_all;
  if (!a && !all) return card('Welche Quelle bestätigt was', '<p class="note">keine Angaben (ältere matrix.json ohne Quellen-Daten)</p>', {info: 'fd.support'});
  const id = 'fds-' + domId(k.kind);
  return card('Welche Quelle bestätigt was', `<div class="acts" role="group" aria-label="Befunde wählen">
      <button type="button" class="btn" aria-pressed="true" data-sup="${id}" data-v="a">umsetzbare Befunde (${num(k.actionable)})</button>
      <button type="button" class="btn" aria-pressed="false" data-sup="${id}" data-v="all">alle Befunde (${num(sumv(k.finding_verdicts))})</button></div>
    <div id="${id}-a">${supTable(a, k.lookups_loaded)}</div><div id="${id}-all" hidden>${supTable(all, k.lookups_loaded)}</div>
    <p class="note">Unser Kern ist nicht aufgeführt: er ist der geprüfte Wert, keine Quelle.</p>
    <p class="note">QuestieDB und WarcraftDB zählen nie als Beleg: sie werden nur nachgeschlagen und machen keinen Befund umsetzbar.${info('fd.lookup')}</p>`, {info: 'fd.support'});
}
function comboCard(k) {
  const es = Object.entries(k.evidence_combos || {}).sort((a, b) => b[1] - a[1]);
  if (!es.length) return card('Belegt durch', `<p class="note">${k.evidence_combos ? 'keine umsetzbaren Befunde' : 'keine Angaben (ältere matrix.json)'}</p>`, {info: 'fd.combos'});
  return card('Belegt durch', '<ul class="combo">' + es.map(([c, n]) =>
    `<li><span>${c === '(keine)' ? 'ohne Beleg' : esc(c.split('+').map(sn).join(' + '))}</span><b>${num(n)}</b></li>`).join('') + '</ul>'
    + '<p class="note">So viele umsetzbare Befunde stützen sich auf genau diese Quellen.</p>', {info: 'fd.combos'});
}
function groupsOf(k) {
  const top = k.top || [], g = new Map();
  top.forEach((f, i) => { const key = groupOf(k, f); if (!g.has(key)) g.set(key, []); g.get(key).push(i); });
  const det = k.actionable_by_field_detail || {}, abf = k.actionable_by_field || {};
  const order = Object.keys(det).length ? Object.keys(det) : Object.keys(abf);
  const keys = [...g.keys()].sort((a, b) => { const i = order.indexOf(a), j = order.indexOf(b);
    return (i < 0 ? 999 : i) - (j < 0 ? 999 : j) || g.get(b).length - g.get(a).length; });
  // groups only in the counts (findings beyond the top list); gaps group by entity kind, their counts have field 'exists' only
  if (k.kind !== 'gaps') for (const key of order) if (!g.has(key)) keys.push(key);
  return keys.map(key => { const d = det[key] || {}; return {key, idx: g.get(key) || [], n: d.n != null ? d.n : abf[key] != null ? abf[key] : (g.get(key) || []).length, ids: d.ids || []}; });
}
function findCard(k) {
  const top = k.top || [], na = k.actionable || 0, more = `<code>./trinity-cli data check show ${esc(k.kind)} --actionable</code>`;
  let head;
  if (!na) head = 'keine umsetzbaren Befunde.';
  else if (top.length < na) head = `zeigt ${num(top.length)} von ${num(na)} umsetzbaren Befunden (die übrigen: ${more})`;
  else head = `alle ${num(na)} umsetzbaren Befunde, nach Feld gruppiert (auch im Terminal: ${more})`;
  let b = `<p class="note">${head}${info('fd.top')}</p>`;
  if (na) b += `<p class="note">Zeichen: ✓ bestätigt, ✗ widerspricht, – keine Daten, ≈ / ≠ Nachschlage-Quelle passt / passt nicht.${info('fd.badges')}</p>`;
  for (const g of groupsOf(k)) {
    const ik = ginfo(g.key);
    b += `<details class="fdg" data-k="${esc(k.kind)}" data-g="${esc(g.key)}"><summary>${esc(glab(g.key))}${ik ? info(ik) : ''}<span class="k">${num(g.n)} umsetzbar${g.idx.length < g.n ? ', ' + num(g.idx.length) + ' hier' : ''}</span>`
      + (g.ids.length ? `<span class="ex">z. B. ${esc(g.ids.join(', '))}</span>` : '') + '</summary><div class="fdlist"></div></details>';
  }
  return card('Umsetzbare Befunde nach Feld', b, {info: 'fd.actionable'});
}
function allCard(k) {
  if (!k.finding_verdicts || !sumv(k.finding_verdicts)) return '';
  return card('Alle Befunde nach Verdict', vbar(k.finding_verdicts, k.label + ', Befunde')
    + '<p class="note">Jeder geprüfte Feldvergleich; nur die umsetzbaren stehen in der Liste.</p>', {info: 'fd.verdicts'});
}
const CL = {both: 'in ForeverDB und Wowhead', foreverdb_forever_ids: 'ForeverDB-IDs mit Forever-Beleg', wowhead_pages: 'gecrawlte Wowhead-Seiten',
  ours_has: 'bei uns vorhanden', questiedb_trace_ids: 'QuestieDB-Spuren', questiedb_only_missing: 'nur QuestieDB kennt sie (kein Beleg)', warcraftdb_records: 'WarcraftDB-Einträge'};
function gapsCard(k) {
  const tq = new Set(((KB.quest || {}).top || []).filter(f => f.field === 'exists').map(f => String(f.id)));
  const tn = new Set(((KB.npc || {}).top || []).filter(f => f.field === 'exists').map(f => String(f.id)));
  const top = k.top || [], cnt = {}, ov = {quest: 0, npc: 0};
  for (const f of top) { cnt[f.ekind] = (cnt[f.ekind] || 0) + 1;
    if (f.ekind === 'quest' && tq.has(String(f.id))) ov.quest++; if (f.ekind === 'npc' && tn.has(String(f.id))) ov.npc++; }
  let b = '<ul class="combo">' + ['quest', 'npc', 'object', 'item'].filter(e => cnt[e]).map(e =>
    `<li><span>${esc(EKS[e])}: ${num(cnt[e])} umsetzbare Lücken${e === 'quest' || e === 'npc' ? `, davon ${num(ov[e])} auch unter ${e === 'quest' ? 'Quests' : 'NPCs'} „existiert“` : ', nur hier'}</span></li>`).join('') + '</ul>';
  b += '<p class="note">Quest- und NPC-Lücken sind dieselbe Arbeit wie die „existiert“-Befunde der Quests bzw. NPCs: nur einmal bearbeiten.</p>';
  const c = k.counts || {}, eks = Object.keys(c).filter(e => c[e] && typeof c[e] === 'object');
  if (eks.length) {
    const cols = Object.keys(CL).filter(x => eks.some(e => typeof c[e][x] === 'number'));
    b += '<div class="fdline">Zahlen der Lückenprüfung</div><div class="fdw"><table><thead><tr><th>Art</th>' + cols.map(x => `<th class="n">${esc(CL[x])}</th>`).join('') + '</tr></thead><tbody>'
      + eks.map(e => `<tr><td>${esc(EKS[e] || e)}</td>` + cols.map(x => `<td class="n">${num(c[e][x])}</td>`).join('') + '</tr>').join('') + '</tbody></table></div>';
  }
  return card('Lücken und „existiert“', b, {info: 'fd.gaps_overlap'});
}
function noSourceCard(k) {
  const ns = k.nosource_top || [];
  if (!ns.length) return '';
  let b = `<p class="note">${num(k.nosource || ns.length)} Befunde ohne verwendbare Quelle${ns.length < (k.nosource || 0) ? ', ' + num(ns.length) + ' hier' : ''}: die Lücke ist bekannt, aber nicht umsetzbar (zuerst eine Quelle beschaffen, nie selbst übersetzen). Ein „abgeleiteter Hinweis“ stammt aus unserer eigenen DB und ist keine Quelle.</p>`;
  b += '<div class="fdw"><table><thead><tr><th>Entität</th><th>Feld</th><th>englischer Text</th><th>Notiz</th><th>abgeleiteter Hinweis</th></tr></thead><tbody>'
    + ns.map(f => `<tr><td>${esc(EK[f.ekind] || f.ekind || '')} ${esc(f.id)}${f.name ? ' · ' + esc(f.name) : ''}</td><td>${esc(f.field || '')}</td><td>${esc(f.en || '')}</td><td>${esc(f.note || '')}</td><td>${esc(f.suggested_de || '')}</td></tr>`).join('')
    + '</tbody></table></div>';
  return `<details class="fdg"><summary>${esc(gl('v.de_objective_no_source') ? gl('v.de_objective_no_source').t : 'ohne Quelle')}${info('v.de_objective_no_source')}<span class="k">${num(k.nosource || ns.length)} nicht umsetzbar</span></summary>${b}</details>`;
}
const okKinds = kinds.filter(k => !k.error && k.exists !== false);
const panels = okKinds.map(k => ({key: k.kind, label: k.label || k.kind, count: k.actionable,
  html: (k.warnings || []).map(w => `<div class="warn">⚠ ${esc(w)}</div>`).join('')
    + `<div class="fdgrid">${supCard(k)}${comboCard(k)}${allCard(k)}</div>` + (k.kind === 'gaps' ? gapsCard(k) : '') + findCard(k) + noSourceCard(k)}));
h += tabsHtml('fdkind', panels, 'Forever-Daten nach Art');
sec.innerHTML = h;
bindTabs(sec);
for (const s of sec.querySelectorAll('.vbar span[data-tip]')) hoverTip(s, s.dataset.tip);

// ---------------- rows: rendered when a field group is opened, 25 at a time
const LIM = 25;
function rowHtml(k, f, i) {
  const ss = srcsOf(f), ex = expected(f);
  const ours = fv('ours' in f ? f.ours : (ss.find(s => s.src === 'ours') || {}).value);
  return `<button type="button" class="fdrow" data-k="${esc(k.kind)}" data-i="${i}"><span class="t">${esc(EK[f.ekind] || f.ekind || '')} ${esc(f.id)}${f.name ? ' · ' + esc(f.name) : ''}</span>`
    + `<span class="fl">${esc(f.field || '')}</span>${vchip(f.verdict)}${f.verified ? chip(f.verified, ' ✋' + (f.ingame ? ' 🎮' : '')) : ''}`
    + `<span class="vv">bei uns: <b>${esc(ours)}</b> → erwartet: <b>${esc(fv(ex))}</b></span>`
    + `<span class="sbs">${ss.map(badge).join('')}</span></button>`;
}
function fill(det, n) {
  const k = KB[det.dataset.k], list = det.querySelector('.fdlist'); if (!k || !list) return;
  const g = groupsOf(k).find(x => x.key === det.dataset.g); if (!g) return;
  const done = list.querySelectorAll('.fdrow').length, add = g.idx.slice(done, done + n);
  const old = list.querySelector('.more'); if (old) old.remove();
  list.insertAdjacentHTML('beforeend', add.map(i => rowHtml(k, k.top[i], i)).join(''));
  const left = g.idx.length - done - add.length;
  if (left > 0) list.insertAdjacentHTML('beforeend', `<button type="button" class="more btn">weitere ${Math.min(LIM, left)} von ${left} zeigen</button>`);
  if (!g.idx.length && !done) list.innerHTML = `<p class="note">nicht in der Liste dieser Seite (sie trägt nur ${num((k.top || []).length)} Befunde): ${esc('./trinity-cli data check show ' + k.kind + ' --actionable')}</p>`;
}
for (const det of sec.querySelectorAll('details.fdg')) det.addEventListener('toggle', () => { if (det.open && !det.querySelector('.fdrow, .note')) fill(det, LIM); });

// ---------------- finding drawer
function todo(k, f) {
  const ek = f.ekind, out = [], v = f.verdict, fld = String(f.field || '');
  if (fld === 'exists' && v === 'missing_in_ours') {
    if (ek === 'quest') out.push('Die Quest fehlt bei uns oder ist nicht aktiv (kein quest_template_classic_level). Quellen ansehen (Tab „Befehl“), dann Quest, Questgeber/-ender und Stufe in sql/custom/world nachtragen (AGENTS.md Abschnitt 3: zwei Forever-Quellen müssen übereinstimmen).');
    else if (ek === 'npc') out.push('Der NPC fehlt bei uns (kein creature_template). Werte und Spawns aus den Quellen prüfen und in sql/custom/world nachtragen.');
    else if (ek === 'object') out.push('Das Objekt fehlt bei uns (kein gameobject_template). Daten aus Client und Quellen prüfen, dann in sql/custom/world nachtragen.');
    else if (ek === 'item') out.push('Der Gegenstand fehlt in ItemSparse und hotfixes.item_sparse. Werte nur aus Client-Daten oder einem offiziellen DBCache.bin übernehmen, nie raten.');
    else out.push('Die ID fehlt bei uns: Quellen prüfen und nachtragen.');
  } else if (fld === 'exists' && v === 'ours_differs') out.push('Wir haben die ID aktiv, die Quellen sagen „nicht in Forever“. Erst klären, ob sie wirklich fehlt (PTR, Ereignis, Phase), bevor etwas abgeschaltet wird.');
  else if (v === 'ours_outside_interval') out.push(`Unsere Drop-Chance liegt außerhalb der gemessenen Forever-Raten${f.suggested_chance != null ? ' (Vorschlag ' + f.suggested_chance + ' %)' : ''}. Prüfen, ob der Gegenstand über eine Referenz oder Gruppe kommt (eine Änderung dort trifft viele NPCs), dann ein UPDATE, das auf den alten Wert prüft.`);
  else if (v === 'de_missing_in_ours' || v === 'de_differs' || v === 'de_objective_missing_in_ours' || v === 'de_objective_differs') out.push(`Den deutschen Text von de.wowhead.com/forever oder aus Client/DBCache übernehmen, nie selbst übersetzen${f.note ? ' (Ziel: ' + f.note + ')' : ''}.`);
  else if (v === 'de_objective_no_source') out.push(`Uns fehlt der deutsche Text dieses Questziels, es gibt aber keine verwendbare Quelle (siehe Notiz). Erst de.wowhead.com/forever crawlen oder einen deutschen DBCache/Client prüfen, nie selbst übersetzen${f.suggested_de ? '. Abgeleiteter Hinweis (gleicher englischer Text bei uns, keine Quelle): „' + f.suggested_de + '“' : ''}.`);
  else if (v === 'missing_in_ours') out.push('Unser Wert fehlt: den Wert der Quellen in sql/custom/world nachtragen.');
  else if (v === 'ours_differs') out.push('Unser Wert weicht ab: Quellen vergleichen, dann ein UPDATE, das auf den alten Wert prüft, in sql/custom/world.');
  else out.push('Kein Änderungsbefund: nur ansehen.');
  if (srcsOf(f).some(s => s.matches_ours)) out.push('Achtung: eine Belegquelle nennt genau unseren Wert. Der Befund beruht dann praktisch nur auf der anderen Quelle – besonders gründlich prüfen.');
  out.push('„Umsetzbar“ ist ein Hinweis zum Prüfen, kein bestätigter Fehler. Nach dem Test im Spiel den Eintrag (Tab „Befehl“, Verifikations-Vorlage) in doc/matrix/verification.yaml übernehmen.');
  return '<ol class="fdtodo">' + out.map(x => `<li>${esc(x)}</li>`).join('') + '</ol>';
}
function srcCards(f) {
  const ev = f.evidence || [], ord = PRIMARY.concat(['ours'], LOOKUP);
  const ss = srcsOf(f).slice().sort((a, b) => ord.indexOf(a.src) - ord.indexOf(b.src));
  if (!ss.length) return '<p class="meta">keine Angaben</p>';
  return ss.map(s => {
    const lk = LOOKUP.includes(s.src) || s.state === 'lookup';
    const evtxt = s.src === 'ours' ? '' : lk ? 'nein (nur Nachschlagen)' : s.evidence === false ? 'nein' : ev.includes(s.src) ? 'ja' : s.state === 'confirms' ? 'ja' : 'nein';
    const stxt = s.state === 'lookup' ? (s.agrees === true ? 'nachgeschlagen, passt zum erwarteten Wert' : s.agrees === false ? 'nachgeschlagen, passt nicht' : 'nachgeschlagen')
      : s.state === 'confirms' ? 'bestätigt den erwarteten Wert' : s.state === 'contradicts' ? 'widerspricht dem erwarteten Wert' : s.state === 'no_data' ? 'keine Daten' : s.state === 'ours' ? 'unser Wert (wird geprüft)' : (s.state || '');
    const body = dlh([['Wert', pv(s.value)], ['Zustand', esc(stxt)], ['zählt als Beleg', esc(evtxt), 'fd.ev_flag'],
      s.matches_ours ? ['gleich unserem Wert', 'ja', 'fd.matches_ours'] : null,
      s.agrees != null ? ['passt zum erwarteten Wert', s.agrees ? 'ja' : 'nein', 'fd.lookup'] : null,
      s.layer ? ['Ebene', esc(s.layer), 'fd.layer'] : null]);
    return card(sn(s.src), body, {info: 'src.' + s.src, head: `<span class="dchs">${badge(s)}</span>`});
  }).join('');
}
function cmdsOf(k, f) {
  const out = [], ek = k.kind === 'loot' ? 'npc' : k.kind === 'texts-de' ? 'quest' : k.kind === 'gaps' ? f.ekind : k.kind;
  if (['quest', 'npc', 'object'].includes(ek)) out.push(['Alle Quellen zu dieser Entität (inkl. QuestieDB/WarcraftDB):', `./trinity-cli data check sources ${ek} ${f.id} --text`]);
  if (f.cmd) out.push(['Die gespeicherte Prüfung neu für diese ID ausführen:', f.cmd]);
  out.push(['Den gespeicherten Befund im Terminal zeigen:', `./trinity-cli data check show ${k.kind} ${f.id} --text`]);
  out.push(['Verifikations-Vorlage für doc/matrix/verification.yaml (nach dem Test im Spiel):', `./trinity-cli data check show ${k.kind} ${f.id} --actionable --verification-stub --text`]);
  return out;
}
function openFinding(kind, i) {
  const k = KB[kind], f = k && (k.top || [])[i]; if (!f) return;
  const g = groupOf(k, f), ik = ginfo(g), ss = srcsOf(f), ex = expected(f), cmds = cmdsOf(k, f);
  const combo = (f.evidence || []).map(sn).join(' + ');
  const ov = card('Befund', dlh([['Art', esc(k.label || k.kind)], ['Entität', esc((EK[f.ekind] || f.ekind || '') + ' ' + f.id + (f.name ? ' · ' + f.name : ''))],
      ['Feld', esc(f.field || '') + (glab(g) !== f.field ? ' · ' + esc(glab(g)) : ''), ik], ['Verdict', vchip(f.verdict) + info('v.' + f.verdict)],
      ['umsetzbar', 'ja' + (combo ? ', belegt durch ' + esc(combo) : ''), 'fd.actionable'],
      ['bei uns', pv('ours' in f ? f.ours : (ss.find(s => s.src === 'ours') || {}).value), 'src.ours'], ['erwartet', pv(ex), 'fd.expected'],
      ['Quellen', ss.map(badge).join(' '), 'fd.badges'], ['Hinweis', f.note ? esc(f.note) : ''],
      ['geprüft', f.verified ? chip(f.verified, ' ✋' + (f.ingame ? ' 🎮' : '')) : '']]))
    + card('Was tun', todo(k, f));
  const cm = '<div class="fdcmd">' + cmds.map(([t, c], j) => `<p>${esc(t)}</p><div class="yaml"><button type="button" class="copy" data-c="${j}">kopieren</button><pre>${esc(c)}</pre></div>`).join('')
    + (['quest', 'npc', 'object'].includes(k.kind === 'gaps' ? f.ekind : 'quest') ? '' : '<p>Für Gegenstände gibt es kein „check sources“; die Lücke zeigt „check show gaps“.</p>') + '</div>';
  openDrawer({id: 'fdfinding', ident: f.vid || ('fdata.' + kind + '.' + f.id), title: `${EK[f.ekind] || f.ekind || ''} ${f.id}${f.name ? ' · ' + f.name : ''}`,
    meta: esc(k.label || kind) + ' · ' + esc(glab(g)) + (ik ? info(ik) : '') + ' · ' + vchip(f.verdict),
    tabs: [{key: 'ov', label: 'Übersicht', html: ov}, {key: 'src', label: 'Quellen', html: srcCards(f), count: ss.filter(s => s.src !== 'ours').length},
           {key: 'cmd', label: 'Befehl', html: card('Befehle', cm, {info: 'fd.check'})}],
    afterRender: d => { for (const b of d.querySelectorAll('.fdcmd .copy')) b.onclick = () => copyText(b, cmds[+b.dataset.c][1]); }});
}

// ---------------- events (delegated)
sec.addEventListener('click', e => {
  const t = e.target.closest ? e.target.closest('button') : null; if (!t || !sec.contains(t)) return;
  if (t.classList.contains('fdrow')) { openFinding(t.dataset.k, +t.dataset.i); return; }
  if (t.classList.contains('more') && t.closest('details.fdg')) { const det = t.closest('details.fdg'); const nx = det.querySelectorAll('.fdrow').length; fill(det, LIM);
    const r = det.querySelectorAll('.fdrow')[nx]; if (r) r.focus(); return; }
  if (t.dataset.go) { const tab = sec.querySelector(`.tabs[data-tabs="fdkind"] [role=tab][data-key="${CSS.escape(t.dataset.go)}"]`);
    if (tab) { tab.click(); tab.scrollIntoView({block: 'start', behavior: 'smooth'}); tab.focus({preventScroll: true}); } return; }
  if (t.dataset.row) { const r = byId[t.dataset.row]; if (r) openRow(r); return; }
  if (t.dataset.sup) { const id = t.dataset.sup;
    for (const b of sec.querySelectorAll(`[data-sup="${id}"]`)) b.setAttribute('aria-pressed', String(b === t));
    const a = document.getElementById(id + '-a'), all = document.getElementById(id + '-all');
    if (a && all) { a.hidden = t.dataset.v !== 'a'; all.hidden = t.dataset.v === 'a'; } }
});
})();
"""


def page(d):
    data = json.dumps(d, ensure_ascii=False).replace('</', '<\\/')
    smeta = json.dumps(STATUS_META, ensure_ascii=False)
    stiers = json.dumps({k: tier for k, _, _, tier in sources.SIGNALS}, ensure_ascii=False).replace('</', '<\\/')
    g = d.get('git') or {}
    warn = ''.join('<div class="warn">⚠ %s</div>' % html.escape(w) for w in d.get('warnings') or [])
    caches = ', '.join('%s (Build %s, %s Einträge)' % (html.escape(c['path']), c.get('build', '?'), c.get('entries', c.get('error')))
                       for c in d.get('caches') or [])
    head = ('Branch <b>%s</b> · %s%s · erzeugt %s · %d Zeilen · %d manuelle Einträge aus %s%s' % (
        html.escape(g.get('branch', '')), html.escape(g.get('commit', '')), ' (mit lokalen Änderungen)' if g.get('dirty') else '',
        html.escape(d['generated']), len(d['rows']), d.get('manual_entries', 0), html.escape(d.get('verification_file', '')),
        ('<br>DBCache: ' + caches) if caches else ''))
    return """<!doctype html>
<html lang="de"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Varianten-Matrix</title><style>%s%s%s</style></head>
<body>
<header><h1>Varianten-Matrix</h1><div class="meta">%s</div>%s</header>
<main>
<details class="card howto" id="howto"><summary>So liest du die Matrix</summary><div id="howto-body"></div></details>
<div class="cards" id="cards"></div>
<section id="changes" class="card" aria-label="Seit dem letzten Lauf"></section>
<section id="fdata" class="card" aria-label="Forever-Daten"></section>
<div class="legend" id="legend"></div>
<div class="filters">
  <span class="fi"><select id="f-area" aria-label="Bereich"></select><span data-info="ui.f.area"></span></span>
  <span class="fi"><select id="f-variant" aria-label="Variante"></select><span data-info="ui.f.variant"></span></span>
  <span class="fi"><select id="f-status" aria-label="Status"></select><span data-info="ui.f.status"></span></span>
  <span class="fi"><select id="f-signal" aria-label="Quelle"></select><span data-info="ui.f.signal"></span></span>
  <span class="fi"><select id="f-tag" aria-label="Thema"></select><span data-info="ui.f.tag"></span></span>
  <span class="fi grow"><input type="search" id="f-q" aria-label="Suche" placeholder="Suche: ID, Titel, Datei, Wert …"><span data-info="ui.f.q"></span></span>
  <span class="fi"><label><input type="checkbox" id="f-manual"> nur manuell</label><span data-info="ui.f.manual"></span></span>
  <span class="fi"><label><input type="checkbox" id="f-flags"> nur mit Hinweis ⚑</label><span data-info="ui.f.flags"></span></span>
  <button id="theme" class="more" style="margin:0" title="hell/dunkel" aria-label="hell/dunkel umschalten">◐</button>
  <span class="count" id="count"></span>
</div>
<div class="tablewrap" id="table"><table><thead><tr id="thead"><th>Merkmal</th><th>Bereich</th>%s</tr></thead><tbody id="rows"></tbody></table></div>
<button class="more" id="more"></button>
</main>
<aside id="drawer" role="dialog" aria-label="Details"></aside><div id="tip" role="tooltip"></div>
<script type="application/json" id="data">%s</script>
<script type="application/json" id="smeta">%s</script>
<script type="application/json" id="stiers">%s</script>
<script>%s</script>
<script>%s</script>
<script>%s</script>
</body></html>""" % (CSS, HIST_CSS, FD_CSS, head, warn, ''.join('<th>%s</th>' % html.escape(v['label']) for v in d['variants']),
                     data, smeta.replace('</', '<\\/'), stiers, JS, HIST_JS, FD_JS)
