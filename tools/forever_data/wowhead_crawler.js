/*
 * wowhead_crawler.js: polite in-browser crawler for Wowhead Forever pages (www.wowhead.com/forever/...).
 *
 * A PERSON runs it in their own, normal browser tab on https://www.wowhead.com/forever (paste into the developer
 * console, or inject the file). It fetches the pages of a todo list one by one with the tab's own cookies, slowly,
 * and saves them as downloads (gzip JSONL, one {"kind","id","status","html"} per line, file whf3_<time>.jsonl.gz).
 * `forever_data.py wh import` then moves the downloads into the crawl store.
 *
 * CAPTCHAs: Wowhead (AWS WAF) sometimes answers with a "Human Verification" page. The crawler then stops fetching,
 * saves what it has, opens that page in a second window ("whcap") and shows a red banner with the full CAPTCHA URL
 * (also in the console and in WHF.status().captcha = {since, url}): the popup may open as a hidden tab, so the person
 * opens that URL in any tab of the same browser and solves the CAPTCHA there (cookies are shared); the crawler
 * re-checks every 30 s and continues by itself. Nothing in here solves, skips or works
 * around a CAPTCHA, and an automated agent must never do it either.
 * Rate limits (HTTP 403 / 429 / 202): save, banner, pause 10 minutes, then continue 1.5 times slower.
 *
 * Todo: localStorage 'whf3_todo' = JSON array of [kind, "id"] (kind: quest, npc, object, item, quest_de, npc_de...).
 * It survives reloads; injecting this file again never resets it. Entries leave the todo only after their page is in
 * a download. Get a todo from `forever_data.py wh todo --kind quest --ids ... --format crawler`.
 *
 * Console API (window.WHF):
 *   WHF.load(pairs, {replace: false})  add [[kind, id], ...] to the todo (replace: true drops the old todo first)
 *   WHF.start()                        start / resume
 *   WHF.stop()                         stop after the current page and save the batch
 *   WHF.status()                       {running, todo, done, batch, ok, delay, state, last}
 *   WHF.flush()                        save the current batch now
 *   WHF.clear()                        empty the todo (asks for confirmation)
 */
(function () {
  'use strict';
  var KEY_TODO = 'whf3_todo';
  var KEY_STATS = 'whf3_stats';
  var BATCH = 10;              // pages per download
  var BASE_MIN = 7000;         // ms, never faster than this
  var BASE_MAX = 25000;        // ms, slowest base delay after rate limits
  var JITTER = 3000;           // ms, random extra delay per page
  var SPEEDUP_AFTER = 100;     // OK pages in a row before the base delay is lowered (x0.9, not below BASE_MIN)
  var CAPTCHA_RECHECK = 30000; // ms
  // the whcap popup may open as a hidden tab, so the banner and the console always name the URL as well
  var CAPTCHA_HELP = 'open this URL in any tab of the same browser and solve it there; cookies are shared, the ' +
    'crawler resumes within 30 s.';
  var RATE_PAUSE = 600000;     // ms (10 minutes)

  if (window.WHF && window.WHF._version === 3) {
    // already injected in this tab: keep the running instance and its todo
    console.log('[whf] already loaded', window.WHF.status());
    return;
  }

  function readTodo() {
    try {
      var t = JSON.parse(localStorage.getItem(KEY_TODO) || '[]');
      return Array.isArray(t) ? t : [];
    } catch (e) {
      return [];
    }
  }
  function writeTodo(t) { localStorage.setItem(KEY_TODO, JSON.stringify(t)); }
  function keyOf(kind, id) { return kind + ':' + id; }
  function urlOf(kind, id) {
    var m = /^([a-z]+)_([a-z]{2})$/.exec(kind);
    return m ? '/forever/' + m[2] + '/' + m[1] + '=' + id : '/forever/' + kind + '=' + id;
  }
  function sleep(ms) { return new Promise(function (r) { setTimeout(r, ms); }); }

  var stats = (function () {
    try { return JSON.parse(localStorage.getItem(KEY_STATS) || '{}'); } catch (e) { return {}; }
  })();
  var S = {
    running: false,
    stopping: false,
    batch: [],                       // [{kind, id, status, html}] not yet downloaded
    inBatch: {},                     // keys in the batch (not fetched again)
    base: Math.max(BASE_MIN, stats.base || BASE_MIN),
    okRow: 0,
    ok: stats.ok || 0,
    done: stats.done || 0,
    state: 'idle',
    last: null,
    capWin: null,
    captcha: null           // {since, url} while a CAPTCHA waits for a person
  };
  function saveStats() {
    localStorage.setItem(KEY_STATS, JSON.stringify({base: S.base, ok: S.ok, done: S.done}));
  }

  // ------------------------------------------------------------------------------------------- banner
  // link: optional URL shown as a clickable link after the text (built as DOM nodes, never as HTML)
  function banner(text, color, link) {
    var b = document.getElementById('whf-banner');
    if (!text) {
      if (b) b.remove();
      return;
    }
    if (!b) {
      b = document.createElement('div');
      b.id = 'whf-banner';
      b.style.cssText = 'position:fixed;top:0;left:0;right:0;z-index:2147483647;padding:12px 16px;font:bold 16px ' +
        'sans-serif;color:#fff;text-align:center;box-shadow:0 2px 8px rgba(0,0,0,.5)';
      document.body.appendChild(b);
    }
    b.style.background = color || '#c00';
    b.textContent = text;
    if (link) {
      b.appendChild(document.createElement('br'));
      var a = document.createElement('a');
      a.href = link;
      a.target = '_blank';
      a.rel = 'noopener';
      a.textContent = link;
      a.style.cssText = 'color:#ff0;text-decoration:underline;word-break:break-all';
      b.appendChild(a);
    }
  }

  // ------------------------------------------------------------------------------------------- download
  async function gzipText(text) {
    var stream = new Blob([text]).stream().pipeThrough(new CompressionStream('gzip'));
    return await new Response(stream).blob();
  }

  async function flush() {
    if (!S.batch.length) return 0;
    var batch = S.batch;
    S.batch = [];
    var text = batch.map(function (e) { return JSON.stringify(e); }).join('\n') + '\n';
    var blob = await gzipText(text);
    var a = document.createElement('a');
    a.href = URL.createObjectURL(blob);
    a.download = 'whf3_' + new Date().toISOString().replace(/[:.]/g, '-') + '.jsonl.gz';
    document.body.appendChild(a);
    a.click();
    a.remove();
    setTimeout(function () { URL.revokeObjectURL(a.href); }, 60000);
    // only now remove the saved pages from the todo (by key, so a todo changed meanwhile stays intact)
    var saved = {};
    batch.forEach(function (e) { saved[keyOf(e.kind, e.id)] = 1; delete S.inBatch[keyOf(e.kind, e.id)]; });
    writeTodo(readTodo().filter(function (p) { return !saved[keyOf(p[0], String(p[1]))]; }));
    S.done += batch.length;
    saveStats();
    console.log('[whf] saved', batch.length, 'pages,', readTodo().length, 'left');
    return batch.length;
  }

  // ------------------------------------------------------------------------------------------- page checks
  function isCaptcha(status, html) {
    if (status === 405) return true;
    if (status === 403 || status === 429) return false;
    return /Human Verification/i.test(html.slice(0, 20000)) && html.length < 50000;
  }
  function isRateLimit(status) { return status === 403 || status === 429 || status === 202; }

  async function fetchPage(kind, id) {
    var r = await fetch(urlOf(kind, id), {credentials: 'include', cache: 'no-store', redirect: 'follow'});
    var html = await r.text();
    return {status: r.status, html: html};
  }

  async function waitForCaptcha(kind, id) {
    var url = location.origin + urlOf(kind, id);
    S.state = 'captcha';
    await flush();
    try {
      S.capWin = window.open(url, 'whcap');  // reuses the same second window every time
    } catch (e) {
      S.capWin = null;
    }
    S.captcha = {since: new Date().toISOString(), url: url};
    banner('Wowhead CAPTCHA (since ' + new Date().toLocaleTimeString() + '): ' + CAPTCHA_HELP, '#c00', url);
    console.warn('[whf] CAPTCHA:', url, '-', CAPTCHA_HELP);
    while (S.running && !S.stopping) {
      await sleep(CAPTCHA_RECHECK);
      console.warn('[whf] still waiting for the CAPTCHA (since ' + S.captcha.since + '):', url);
      try {
        var p = await fetchPage(kind, id);
        if (!isCaptcha(p.status, p.html) && !isRateLimit(p.status)) {
          banner(null);
          console.log('[whf] CAPTCHA solved, continuing');
          S.captcha = null;
          S.state = 'running';
          return p;
        }
      } catch (e) {
        /* network hiccup: keep waiting */
      }
    }
    S.captcha = null;  // stopped while waiting: the page stays in the todo
    return null;
  }

  async function rateLimitPause(status) {
    S.state = 'rate_limited';
    await flush();
    S.base = Math.min(BASE_MAX, Math.round(S.base * 1.5));
    S.okRow = 0;
    saveStats();
    var until = new Date(Date.now() + RATE_PAUSE);
    banner('Wowhead rate limit (HTTP ' + status + '): pausing until ' + until.toLocaleTimeString() +
      ', then continuing with ' + S.base + ' ms between pages.', '#c60');
    var end = Date.now() + RATE_PAUSE;
    while (S.running && !S.stopping && Date.now() < end) await sleep(1000);
    banner(null);
    S.state = 'running';
  }

  // ------------------------------------------------------------------------------------------- main loop
  function nextEntry() {
    var t = readTodo();
    for (var i = 0; i < t.length; i++) {
      var p = t[i];
      if (!Array.isArray(p) || p.length < 2) continue;
      var k = keyOf(p[0], String(p[1]));
      if (!S.inBatch[k]) return [String(p[0]), String(p[1])];
    }
    return null;
  }

  function rotate(kind, id) {
    // move an entry to the end of the todo (unexpected answer: try again later)
    var k = keyOf(kind, id);
    var t = readTodo();
    var keep = t.filter(function (p) { return keyOf(p[0], String(p[1])) !== k; });
    keep.push([kind, id]);
    writeTodo(keep);
  }

  async function loop() {
    S.state = 'running';
    while (S.running && !S.stopping) {
      var e = nextEntry();
      if (!e) break;
      var kind = e[0], id = e[1];
      var p;
      try {
        p = await fetchPage(kind, id);
      } catch (err) {
        console.warn('[whf] fetch failed', kind, id, err);
        rotate(kind, id);
        await sleep(S.base + Math.random() * JITTER);
        continue;
      }
      if (isCaptcha(p.status, p.html)) {
        p = await waitForCaptcha(kind, id);
        if (!p) break;
      }
      if (isRateLimit(p.status)) {
        await rateLimitPause(p.status);
        continue;  // same entry again
      }
      S.last = {kind: kind, id: id, status: p.status, at: new Date().toISOString()};
      if (p.status === 200 || p.status === 404) {
        S.batch.push({kind: kind, id: id, status: p.status, html: p.html});
        S.inBatch[keyOf(kind, id)] = 1;
        if (p.status === 200) {
          S.ok++;
          S.okRow++;
          if (S.okRow >= SPEEDUP_AFTER) {
            S.base = Math.max(BASE_MIN, Math.round(S.base * 0.9));
            S.okRow = 0;
          }
        }
        if (S.batch.length >= BATCH) await flush();
      } else {
        console.warn('[whf] HTTP', p.status, kind, id, '- moved to the end of the todo');
        rotate(kind, id);
      }
      await sleep(S.base + Math.random() * JITTER);
    }
    await flush();
    S.running = false;
    S.stopping = false;
    S.state = nextEntry() ? 'stopped' : 'finished';
    if (S.state === 'finished') banner('Wowhead crawl finished: run "forever_data.py wh import".', '#070');
    console.log('[whf]', S.state, status());
  }

  // ------------------------------------------------------------------------------------------- API
  function status() {
    return {running: S.running, state: S.state, todo: readTodo().length, batch: S.batch.length, done: S.done,
            ok: S.ok, delay: S.base, last: S.last, captcha: S.captcha};
  }

  function load(pairs, opts) {
    if (!Array.isArray(pairs)) throw new Error('load() wants an array of [kind, id] pairs');
    var clean = pairs.filter(function (p) {
      return Array.isArray(p) && p.length >= 2 && /^[a-z]+(_[a-z]{2})?$/.test(String(p[0])) &&
        /^\d+$/.test(String(p[1]));
    }).map(function (p) { return [String(p[0]), String(p[1])]; });
    var t = opts && opts.replace ? [] : readTodo();
    var seen = {};
    t.forEach(function (p) { seen[keyOf(p[0], String(p[1]))] = 1; });
    var added = 0;
    clean.forEach(function (p) {
      var k = keyOf(p[0], p[1]);
      if (!seen[k]) { seen[k] = 1; t.push(p); added++; }
    });
    writeTodo(t);
    console.log('[whf] todo:', added, 'added,', t.length, 'in total');
    return status();
  }

  function start() {
    if (S.running) return status();
    S.running = true;
    S.stopping = false;
    banner(null);
    loop();
    return status();
  }

  function stop() {
    if (S.running) S.stopping = true;
    return status();
  }

  function clear() {
    if (S.running) throw new Error('stop() first');
    if (!window.confirm('Empty the Wowhead crawl todo (' + readTodo().length + ' entries)?')) return status();
    writeTodo([]);
    return status();
  }

  window.WHF = {_version: 3, start: start, stop: stop, status: status, load: load, add: load, flush: flush,
                clear: clear, urlOf: urlOf};
  console.log('[whf] loaded; todo has', readTodo().length, 'entries. WHF.load(pairs), WHF.start(), WHF.status()');
})();
