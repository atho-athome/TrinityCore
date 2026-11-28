"""Parsers for crawled Wowhead Forever pages (quest, npc, object, item; English or German). Data only: the embedded
JavaScript is read with jslit (literal reader, never evaluated), the HTML with regular expressions / html.parser.

Where the data is on a page (as of November 2026):
- `$.extend(g_quests[ID], {...})` (g_npcs, g_objects, g_items): the core record (level, reqlevel, side, xp, money,
  reprewards, itemrewards, itemchoices, minlevel/maxlevel, classification, react, quality, envChange ...).
- `WH.markup.printHtml("[ul][li]...", "infobox-contents-0")`: the Quick Facts box in Wowhead markup (start/end links,
  Sharable, Races/Classes, Added in patch, Faction, Worth, "New in Forever").
- `<table class="series">`: the quest chain; `new Mapper({...})` on quest pages: start/end/objective points;
  `var g_mapperData = {...}` on npc/object pages: spawn coordinates per zone.
- `new Listview({template, id, data: [...]})`: related lists (drops/pickpocketing/skinning with count/outof, sells,
  starts/ends/objective-of, dropped-by, contained-in-object, ...).
- the quest body after `<h1 class="heading-size-1">`: objective text, `<table class="icon-list">` objectives,
  Description, the `...-progress` / `...-completion` disclosure divs, Rewards and Gains.
- `WH.Gatherer.addData(type, 16, {...})`: names/icons of linked entities (1 npc, 2 object, 3 item, 5 quest, 6 spell).

Every parse_* function returns a plain-JSON dict with English snake_case keys and a 'warnings' list; nothing here
reads files (see wowhead_source).
"""
import html as htmllib
import json
import re
from html.parser import HTMLParser

import jslit

BASE_URL = 'https://www.wowhead.com/forever/'
G_VAR = {'quest': 'g_quests', 'npc': 'g_npcs', 'object': 'g_objects', 'item': 'g_items'}
LANGS = ('de', 'fr', 'es', 'ru', 'it', 'pt', 'ko', 'cn', 'mx', 'tw')
LNK = r'/forever/(?:[a-z]{2}/)?'
SIDES = {1: 'alliance', 2: 'horde', 3: 'both'}
CLASSIFICATION = {0: 'normal', 1: 'elite', 2: 'rare_elite', 3: 'boss', 4: 'rare'}
CREATURE_TYPE = {1: 'beast', 2: 'dragonkin', 3: 'demon', 4: 'elemental', 5: 'giant', 6: 'undead', 7: 'humanoid',
                 8: 'critter', 9: 'mechanical', 10: 'not_specified', 11: 'totem', 12: 'non_combat_pet', 13: 'gas_cloud'}
REACT = {1: 'friendly', 0: 'neutral', -1: 'hostile'}
# listviews that are user content / media, not game data
UGC_TEMPLATES = {'comment', 'screenshot', 'video', 'sound', 'generic-model', 'guide'}
CAPTCHA_RE = re.compile(r'Human Verification|confirm you are human|Just a moment|awswaf\.com', re.I)


def split_kind(kind):
    """'quest_de' -> ('quest', 'de'); 'npc' -> ('npc', 'en')."""
    base, _, lang = kind.partition('_')
    return base, (lang or 'en')


def page_url(kind, pid):
    base, lang = split_kind(kind)
    return BASE_URL + ('' if lang == 'en' else lang + '/') + '%s=%s' % (base, pid)


def crawler_path(kind, pid):
    """Relative URL the in-browser crawler fetches (same scheme as wowhead_crawler.js)."""
    base, lang = split_kind(kind)
    return '/forever/' + ('' if lang == 'en' else lang + '/') + '%s=%s' % (base, pid)


# ---------------------------------------------------------------------------------------------------- page state

def classify(kind, pid, status, html):
    """State of one stored page: ok, not_found, captcha, rate_limited, http_<n>, no_data."""
    base, _ = split_kind(kind)
    head = (html or '')[:5000]
    # same rule as wowhead_crawler.js: 405, or a verification page with any status but 403/429
    if status == 405 or (status not in (403, 429) and CAPTCHA_RE.search(head) and len(html or '') < 50000):
        return 'captcha'
    if status in (403, 429, 202):
        return 'rate_limited'
    if status == 404:
        return 'not_found'
    if status != 200:
        return 'http_%s' % status
    var = G_VAR.get(base)
    if var and ('$.extend(%s[%s]' % (var, pid)) not in html:
        return 'no_data'
    return 'ok'


# ---------------------------------------------------------------------------------------------------- helpers

def text_of(fragment):
    """Wowhead text html -> plain text: <br> -> newline, tags removed, entities decoded, NBSP -> space.
    Wowhead's placeholders stay as written: <name>, <class>, <race> (de: <Name>, <Klasse>, <Volk>), <a/b> gender."""
    if fragment is None:
        return None
    s = fragment.replace('\r', '')
    s = re.sub(r'<script.*?</script>', '', s, flags=re.S | re.I)
    s = re.sub(r'<br\s*/?>', '\n', s, flags=re.I)
    s = re.sub(r'<[^>]+>', '', s)
    s = htmllib.unescape(s).replace('\xa0', ' ')
    s = re.sub(r'[ \t]+\n', '\n', s)
    return s.strip()


def markup_text(s):
    """Wowhead [markup] -> plain text."""
    s = re.sub(r'\[br\]', '\n', s or '')
    s = re.sub(r'\[/?[a-z][^\]]*\]', '', s)
    return htmllib.unescape(s).replace('\xa0', ' ').strip()


def js_after(h, pattern, warnings=None, what=None):
    """Parse the JS literal right after the first match of the regex pattern; None if absent or unreadable."""
    m = re.search(pattern, h)
    if not m:
        return None
    v = jslit.parse_at(h, m.end())
    if v is None and warnings is not None:
        warnings.append('unreadable %s' % (what or pattern))
    return v


def g_record(h, kind, pid, warnings):
    base, _ = split_kind(kind)
    v = js_after(h, r'\$\.extend\(%s\[%s\], ' % (G_VAR[base], pid), warnings, G_VAR[base])
    return jslit.plain(v) if isinstance(v, dict) else {}


def infobox(h):
    """Quick Facts markup (string) or ''."""
    m = re.search(r'WH\.markup\.printHtml\(("(?:\[ul\]|\[li\])(?:[^"\\]|\\.)*")\s*,\s*"infobox-contents', h)
    if not m:
        return ''
    try:
        return json.loads(m.group(1))
    except ValueError:
        return ''


def infobox_items(info):
    return re.findall(r'\[li(?: [^\]]*)?\](.*?)\[/li\]', info, re.S)


def patch_info(info):
    """('1.60.1.70862', 'Classic' | 'Season of Discovery' | None) from 'Added in patch' (any language)."""
    m = re.search(r'\[acronym="([\d.]+)"\][^\[]*\[/acronym\](?:\s*"([^"]+)")?', info)
    return (m.group(1), m.group(2)) if m else (None, None)


def forever_info(g, info):
    patch, label = patch_info(info)
    lis = [markup_text(x) for x in infobox_items(info)]
    env = g.get('envChange') or {}
    new_li = any(x in ('New in Forever', 'Neu in Forever') for x in lis)
    return {
        # the page exists on wowhead.com/forever with game data: Wowhead lists it for WoW Forever
        'listed': True,
        'added_in_patch': patch,
        'added_in_label': label,
        # Wowhead's diff says 'new' or the infobox says "New in Forever"; without a diff status: added in a 1.60.x
        # patch.
        # (A 1.60.1 patch date alone is not enough: Wowhead re-dated some unchanged Classic records, e.g. item 18956.)
        'new_in_forever': bool(new_li or env.get('status') == 'new'
                               or (not env.get('status') and (patch or '').startswith('1.60.'))),
        # Wowhead's diff against Classic: new / updated / unchanged, with labels and lines
        'env_change': {'status': env.get('status'), 'labels': env.get('labels') or [], 'lines': env.get('lines') or []},
    }


def gatherer(h):
    """{type: {id: record}} from WH.Gatherer.addData(type, 16, {...})."""
    out = {}
    for m in re.finditer(r'WH\.Gatherer\.addData\((\d+),\s*\d+,\s*', h):
        v = jslit.parse_at(h, m.end())
        if isinstance(v, dict):
            out.setdefault(int(m.group(1)), {}).update(jslit.plain(v))
    return out


def listviews(h, warnings=None):
    """{id: {'template', 'data': [...], 'total_count', 'note'}} of the data listviews (user content skipped)."""
    out = {}
    for m in re.finditer(r'new Listview\(', h):
        v = jslit.parse_at(h, m.end())
        if not isinstance(v, dict):
            if warnings is not None:
                warnings.append('unreadable listview at %d' % m.start())
            continue
        tpl = v.get('template')
        lid = v.get('id')
        if not isinstance(lid, str) or tpl in UGC_TEMPLATES:
            continue
        data = v.get('data')
        if not isinstance(data, list):
            continue
        note = v.get('note')
        out[lid] = {'template': tpl, 'data': jslit.plain(data), 'total_count': v.get('_totalCount'),
                    'note': note if isinstance(note, str) else None}
    return out


def _num(x):
    return x if isinstance(x, (int, float)) and not isinstance(x, bool) else None


def loot_row(e, total=None):
    """count/outof/rate of a loot listview row; rate in percent, None when Wowhead has no count (-1)."""
    count = _num(e.get('count'))
    outof = _num(e.get('outof'))
    if outof is None and isinstance(e.get('modes'), dict):
        mo = e['modes'].get('0')
        if isinstance(mo, dict):
            outof = _num(mo.get('outof'))
    if outof is None:
        outof = _num(total)
    rate = round(100.0 * count / outof, 3) if count is not None and count >= 0 and outof else None
    r = {'count': count, 'outof': outof, 'rate': rate}
    st = e.get('stack')
    if isinstance(st, list) and st:
        r['stack'] = st
    return r


def norm_entry(tpl, e, total=None):
    """One listview row -> a small normalised dict."""
    r = {'kind': tpl, 'id': e.get('id'), 'name': e.get('name')}
    if tpl == 'npc':
        r.update(level_min=e.get('minlevel'), level_max=e.get('maxlevel'), classification=e.get('classification'),
                 zones=e.get('location') or [], react=e.get('react'))
    elif tpl == 'item':
        r.update(quality=e.get('quality'), item_level=e.get('level'), req_level=e.get('reqlevel'))
        if 'cost' in e or 'avail' in e:
            r.update(vendor_row(e))
    elif tpl == 'quest':
        r.update(level=e.get('level'), req_level=e.get('reqlevel'), side=SIDES.get(e.get('side')),
                 category=e.get('category'), category2=e.get('category2'))
    elif tpl == 'object':
        r.update(type=e.get('type'), zones=e.get('location') or [])
    elif tpl == 'spell':
        r.update(level=e.get('level'))
    if 'count' in e or 'outof' in e:
        r.update(loot_row(e, total))
    if isinstance(e.get('envChange'), dict):
        r['env_status'] = e['envChange'].get('status')
    return r


def vendor_row(e):
    """sells listview: cost [[money, [[currency, n]...], [[item, n]...]]], avail -1 = unlimited."""
    money, currencies, items = None, [], []
    cost = e.get('cost')
    if isinstance(cost, list) and cost and isinstance(cost[0], list):
        c = cost[0]
        money = c[0] if c and isinstance(c[0], (int, float)) else None
        currencies = [list(x) for x in (c[1] if len(c) > 1 and isinstance(c[1], list) else [])]
        items = [list(x) for x in (c[2] if len(c) > 2 and isinstance(c[2], list) else [])]
    avail = e.get('avail')
    return {'cost_money': money, 'cost_currencies': currencies, 'cost_items': items,
            'stock': None if avail in (-1, None) else avail, 'stack': e.get('stack'), 'standing': e.get('standing')}


def relations(lvs):
    """All data listviews, normalised: {listview_id_snake: [rows]}."""
    out = {}
    for lid, lv in lvs.items():
        out[lid.replace('-', '_')] = [norm_entry(lv['template'], e, lv['total_count'])
                                      for e in lv['data'] if isinstance(e, dict)]
    return out


def mapper_locations(h):
    """g_mapperData (npc/object pages) -> [{zone_id, zone, ui_map_id, count, coords}]."""
    v = js_after(h, r'g_mapperData = ')
    out = []
    if isinstance(v, dict):
        for zid, floors in v.items():
            for f in floors if isinstance(floors, list) else []:
                if not isinstance(f, dict):
                    continue
                out.append({'zone_id': int(zid) if str(zid).lstrip('-').isdigit() else zid, 'zone': f.get('uiMapName'),
                            'ui_map_id': f.get('uiMapId'), 'count': f.get('count'), 'coords': f.get('coords') or []})
    return out


def quest_map_points(h):
    """new Mapper({objectives: {zone: {zone, levels: [[point...]]}}}) on quest pages -> flat list of points."""
    v = js_after(h, r'new Mapper\(')
    out = []
    if isinstance(v, dict) and isinstance(v.get('objectives'), dict):
        for zid, z in v['objectives'].items():
            if not isinstance(z, dict):
                continue
            for level in z.get('levels') or []:
                for p in level or []:
                    if not isinstance(p, dict):
                        continue
                    coords = [c for c in (p.get('coords') or []) if isinstance(c, list) and len(c) == 2
                              and all(isinstance(x, (int, float)) for x in c)]
                    out.append({'zone_id': int(zid) if str(zid).lstrip('-').isdigit() else zid, 'zone': z.get('zone'),
                                'point': p.get('point'),
                                'kind': {1: 'npc', 2: 'object', 3: 'item'}.get(p.get('type'), p.get('type')),
                                'id': p.get('id'), 'name': p.get('name'), 'objective': p.get('objective'),
                                'item': p.get('item'), 'coords': coords})
    return out


# ---------------------------------------------------------------------------------------------------- mini DOM

_VOID = {'br', 'img', 'input', 'meta', 'link', 'hr', 'area', 'base', 'col', 'embed', 'source', 'track', 'wbr'}


class Node:
    __slots__ = ('tag', 'attrs', 'children', 'parent')

    def __init__(self, tag, attrs, parent):
        self.tag, self.attrs, self.children, self.parent = tag, dict(attrs), [], parent

    def iter(self, tag=None):
        for c in self.children:
            if isinstance(c, Node):
                if tag is None or c.tag == tag:
                    yield c
                yield from c.iter(tag)

    def text(self):
        return ''.join(c if isinstance(c, str) else ('\n' if c.tag == 'br' else c.text()) for c in self.children)

    def cls(self):
        return (self.attrs.get('class') or '').split()


class _Builder(HTMLParser):
    def __init__(self):
        super().__init__(convert_charrefs=True)
        self.root = Node('#root', {}, None)
        self.cur = self.root

    def handle_starttag(self, tag, attrs):
        n = Node(tag, attrs, self.cur)
        self.cur.children.append(n)
        if tag not in _VOID:
            self.cur = n

    def handle_startendtag(self, tag, attrs):
        self.cur.children.append(Node(tag, attrs, self.cur))

    def handle_endtag(self, tag):
        n = self.cur
        while n is not None and n.tag != tag:
            n = n.parent
        if n is not None and n.parent is not None:
            self.cur = n.parent

    def handle_data(self, data):
        self.cur.children.append(data)


def dom(fragment):
    b = _Builder()
    b.feed(re.sub(r'<script.*?</script>', '', fragment, flags=re.S | re.I))
    b.close()
    return b.root


def _link(a):
    m = re.search(LNK + r'(item|npc|object|spell|faction|currency|quest|zone)=(\d+)', a.attrs.get('href') or '')
    return (m.group(1), int(m.group(2))) if m else (None, None)


PROVIDED_RE = re.compile(r'\((?:Provided|Bereitgestellt|Zur Verfügung gestellt)\)')
OBJ_TYPE = {'npc': 'kill', 'item': 'collect', 'object': 'object', 'spell': 'spell', 'faction': 'reputation',
            'currency': 'currency'}


def icon_list_rows(table):
    """Rows of one top-level icon-list table -> objective dicts (handles the npc group disclosure rows)."""
    rows = []
    for tr in [c for c in table.children if isinstance(c, Node) and c.tag == 'tr'] or \
            [c for c in table.iter('tr')
             if c.parent is table or (c.parent.tag == 'tbody' and c.parent.parent is table)]:
        td = next((c for c in tr.children if isinstance(c, Node) and c.tag == 'td'), None)
        if td is None:
            continue
        group = next((d for d in td.iter('div') if (d.attrs.get('id') or '').startswith('npcgroup-')), None)
        q = tr.attrs.get('data-icon-list-quantity')
        count = int(q) if q and q.isdigit() else None
        if group is not None:
            gid = int(group.attrs['id'].split('-', 1)[1]) if group.attrs['id'].split('-', 1)[1].isdigit() else None
            label = next((a for a in td.children if isinstance(a, Node) and a.tag == 'a'), None)
            own = ''.join(c for c in td.children if isinstance(c, str))
            m = re.search(r'\((\d+)\)', own)
            members = []
            for a in group.iter('a'):
                k, i = _link(a)
                if k:
                    members.append({'kind': k, 'id': i, 'name': htmllib.unescape(a.text()).strip()})
            text = (label.text().strip() if label is not None else '')
            rows.append({'type': 'kill_group', 'kind': 'npc', 'id': gid, 'name': text,
                         'count': int(m.group(1)) if m else count,
                         'members': members, 'provided': False, 'text': text})
            continue
        a = next((x for x in td.iter('a') if _link(x)[0]), None)
        k, i = _link(a) if a is not None else (None, None)
        qty = next((s for s in td.iter('span') if 'icon-list-quantity' in s.cls()), None)
        if qty is not None and qty.text().strip().isdigit():
            count = int(qty.text().strip())
        full = re.sub(r'\s+', ' ', td.text().replace('\xa0', ' ')).strip()
        rows.append({'type': OBJ_TYPE.get(k, 'other'), 'kind': k, 'id': i,
                     'name': htmllib.unescape(a.text()).strip() if a is not None else None,
                     'count': count, 'provided': bool(PROVIDED_RE.search(full)), 'text': full})
    return rows


# ---------------------------------------------------------------------------------------------------- quest

DESC_HEAD = ('Description', 'Beschreibung', 'Descripción', 'Description', 'Описание', 'Descrizione', 'Descrição')
REWARD_HEADS = ('Rewards', 'Belohnungen')
GAINS_HEADS = ('Gains', 'Belohnungen')


def _quest_body(h):
    i = h.find('<h1 class="heading-size-1">')
    if i < 0:
        return ''
    body = h[i:]
    for stopper in ('<h2 class="heading-size-2 clear">', '<div class="db-page-collection-tracker-cta">'):
        j = body.find(stopper)
        if j > 0:
            body = body[:j]
            break
    return body


def parse_quest(h, qid, lang='en'):
    """Normalised quest record from one quest page (any language). Field list: README.md, section `wh quest`."""
    qid = int(qid)
    w = []
    g = g_record(h, 'quest', qid, w)
    if not g:
        w.append('no g_quests record')
    info = infobox(h)
    if not info:
        w.append('no infobox')
    lis = infobox_items(info)
    r = {'id': qid, 'lang': lang, 'url': page_url('quest' if lang == 'en' else 'quest_' + lang, qid),
         'name': g.get('name'), 'level': g.get('level'), 'req_level': g.get('reqlevel'),
         'side': SIDES.get(g.get('side'), 'none' if g else None), 'side_id': g.get('side'),
         'race_mask': g.get('reqrace'), 'class_mask': g.get('reqclass'),
         'races': [], 'classes': [],
         'category': g.get('category'), 'category2': g.get('category2'),
         'zone_id': g.get('category') if isinstance(g.get('category'), int) and g.get('category') > 0 else None,
         'type': g.get('type'), 'wflags': g.get('wflags')}
    for x in lis:
        if '[race=' in x and not r['races']:
            r['races'] = [int(v) for v in re.findall(r'\[race=(\d+)\]', x)]
        if '[class=' in x and not r['classes']:
            r['classes'] = [int(v) for v in re.findall(r'\[class=(\d+)\]', x)]
    plain_lis = [markup_text(x) for x in lis]
    r['sharable'] = True if any(x in ('Sharable', 'Teilbar') for x in plain_lis) else (
        False if any(x in ('Not sharable', 'Nicht teilbar') for x in plain_lis) else None)
    r['repeatable'] = any(x in ('Repeatable', 'Wiederholbar') for x in plain_lis)
    r['daily'] = 'quest-start-daily' in info or 'quest-end-daily' in info or any(
        x.endswith(('Daily', 'Täglich')) for x in plain_lis)
    r['difficulty_levels'] = [int(v) for v in re.findall(r'\[color=[rq]\d*\](\d+)\[/color\]', next(
        (x for x in lis if '[small] &nbsp;[/small]' in x), ''))]
    r['infobox'] = plain_lis
    # German (and other) pages name the English title: 'Englische: [copy ...]Name[/copy]'
    me = re.search(r'\[copy[^\]]*\](.*?)\[/copy\]', info)
    r['name_en'] = markup_text(me.group(1)) if me else (r['name'] if lang == 'en' else None)
    r['forever'] = forever_info(g, info)

    def ends(icon):
        out = []
        for seg in re.findall(r'\[icon name=%s[\w-]*\](.*?)\[/li\]' % icon, info, re.S):
            out += [{'kind': k, 'id': int(i)} for k, i in re.findall(r'\[url=' + LNK + r'(npc|object|item)=(\d+)', seg)]
        return out
    r['start'], r['end'] = ends('quest-start'), ends('quest-end')
    if not r['start']:
        w.append('no start npc/object/item on page')
    if not r['end']:
        w.append('no end npc/object/item on page')

    # chain
    series = []
    m = re.search(r'<table class="series">(.*?)</table>', h, re.S)
    if m:
        for step, row in re.findall(r'<tr><th>(\d+)\.</th><td>(.*?)</td></tr>', m.group(1), re.S):
            ids = [int(x) for x in re.findall(LNK + r'quest=(\d+)', row)]
            cur = '<b>' in row
            series.append({'step': int(step), 'ids': sorted(set(ids + ([qid] if cur else []))), 'current': cur})
    r['series'] = series
    cur = next((s['step'] for s in series if s['current']), None)
    r['prev'] = next((s['ids'] for s in series if cur and s['step'] == cur - 1), [])
    r['next'] = next((s['ids'] for s in series if cur and s['step'] == cur + 1), [])

    # body: objective text, objectives, texts
    body = _quest_body(h)
    if not body:
        w.append('no quest body (h1)')
    mt = re.search(r'<h1 class="heading-size-1">(.*?)</h1>', body, re.S)
    r['title'] = text_of(mt.group(1)) if mt else None
    k = body.find('</h1>') + 5 if mt else 0
    # turn-in quests without a log entry open with the Progress text instead of an objective text
    first_progress = None
    mf = re.match(r'\s*<h2 classes="first" class="heading-size-3">[^<]*</h2>', body[k:]) if mt else None
    if mf:
        k += mf.end()
        e = min([x for x in (body.find(y, k) for y in ('<table', '<script', '<h2', '<div')) if x >= 0] + [len(body)])
        first_progress = text_of(body[k:e])
        k = e
    stops = [body.find(x, k) for x in ('<table class="icon-list">', '<div class="pad"></div>',
                                         '<script type="application/json"',
                                         '<div id="lksjdowlha">', '<h2 ', '<script')]
    stop = min([x for x in stops if x >= 0] + [len(body)])
    objective_text = (text_of(body[k:stop]) or None) if mt and not mf else None
    # the body links item names with the item's link text, whose case can differ from the quest string ("3 leuchtende
    # Rückstände sammelt. leuchtende Rückstände können", quest 96873); the meta description has the plain string
    md = re.search(r'<meta name="description" content="([^"]*)"', h)
    md = htmllib.unescape(md.group(1)).replace('\xa0', ' ').strip() if md else None
    if objective_text and md:
        a, b = re.sub(r'\s+', '', objective_text), re.sub(r'\s+', '', md)
        if a != b and len(a) == len(b) and a.lower() == b.lower():   # same string, case differs: take the meta's case
            it = iter(b)
            objective_text = ''.join(c if c.isspace() else next(it) for c in objective_text)
    map_at = body.find('<div id="lksjdowlha">')
    if map_at < 0:
        map_at = body.find('<script type="application/json" id="data.mapper')
    head2 = body.find('<h2 ', k)
    end_obj = min([x for x in (map_at, head2) if x >= 0] + [len(body)])
    objectives, provided = [], []
    root = dom(body[k:end_obj]) if mt else Node('#root', {}, None)
    last_text = ''
    for c in root.children:
        if isinstance(c, str):
            if c.strip():
                last_text = c.strip()
            continue
        if c.tag == 'table' and 'icon-list' in c.cls():
            rows = icon_list_rows(c)
            if last_text.endswith(':') and objectives is not None and (objectives or last_text):
                # "Provided item:" / "Bereitgestellter Gegenstand:" list
                provided += [{'id': x['id'], 'name': x['name'], 'count': x['count']}
                             for x in rows if x['kind'] == 'item']
            else:
                objectives += rows
            last_text = ''
        elif c.text().strip():
            last_text = c.text().strip()
    for o in objectives:
        if o['provided'] and o['kind'] == 'item':
            provided.append({'id': o['id'], 'name': o['name'], 'count': o['count']})
    r['objectives'] = objectives
    r['provided_items'] = provided

    texts = {'objective': objective_text, 'description': None, 'progress': None, 'completion': None}
    m = re.search(r'<h2 class="heading-size-3">(?:%s)</h2>(.*?)(?=<h2 |<div id="quest-reward|$)' % '|'.join(DESC_HEAD),
                  body, re.S)
    if m:
        texts['description'] = text_of(m.group(1))
    for t in ('progress', 'completion'):
        m = re.search(r'<div id="[a-z0-9]+-%s" style="display: none">(.*?)</div>' % t, body, re.S)
        if m:
            texts[t] = text_of(m.group(1))
    if first_progress and texts['progress'] is None:
        texts['progress'] = first_progress
    r['texts'] = texts
    if not texts['objective'] and not objectives and not texts['progress']:
        w.append('no objective text')

    # rewards
    rw = ''
    m = re.search(r'<h2 class="heading-size-3">(?:%s)</h2>(.*?)(?=<div id="quest-reward-slider"|$)'
                  % '|'.join(REWARD_HEADS), body, re.S)
    if m:
        rw = m.group(1)
    choice_html = re.search(r'<table class="icontab icontab-box" id="choicerewards">(.*?)</table>'
                            r'\s*<script>(.*?)</script>', rw, re.S)
    choice_ids = [int(x) for x in re.findall(r'g_items\.createIcon\((\d+)', choice_html.group(2))] \
        if choice_html else []
    rw_rest = rw.replace(choice_html.group(0), '') if choice_html else rw
    all_items = [(int(i), int(n)) for i, n in re.findall(r'g_items\.createIcon\((\d+),\s*\d+,\s*"?(\d+)"?', rw_rest)]
    spells = sorted(set(int(x) for x in re.findall(r'g_spells\.createIcon\((\d+)', rw)))
    rep_html = [(int(f), int(v.replace(',', '').replace('.', ''))) for v, f in
                re.findall(r'<span>(-?[\d,.]+)</span>[^<]*<a href="' + LNK + r'faction=(\d+)', rw)]
    scaling = js_after(h, r'setupScalingRewards\(')
    rewards = {
        'xp': g.get('xp'), 'money': g.get('money'),
        'items': [{'id': i, 'count': n} for i, n in (g.get('itemrewards') or [])],
        'choice_items': [{'id': i, 'count': n} for i, n in (g.get('itemchoices') or [])],
        'currencies': [{'id': i, 'count': n} for i, n in (g.get('currencyrewards') or [])],
        'spells': spells,
        'reputation': [{'faction_id': f, 'value': v} for f, v in (g.get('reprewards') or [])],
        'scaling': jslit.plain(scaling) if isinstance(scaling, dict) else None,
    }
    # Some Forever quests carry their coin reward only in setupScalingRewards (g_quests has no money): take it
    # when the scaling block names exactly one level with multiplier 1 (a fixed reward, e.g. quest 95140 40s).
    coin = (rewards['scaling'] or {}).get('coin') or {}
    clv = coin.get('levels') or {}
    if rewards['money'] is None and len(clv) == 1 and coin.get('multiplier', 1) == 1:
        v = next(iter(clv.values()))
        if isinstance(v, (int, float)) and v > 0:
            rewards['money'] = int(v)
            rewards['money_from'] = 'scaling_coin'
            w.append('money %d taken from setupScalingRewards coin (g_quests has none)' % int(v))
    r['rewards'] = rewards
    # cross-checks html <-> g_quests
    html_choice = sorted(choice_ids)
    html_items = sorted(i for i, _ in all_items)
    if html_choice != sorted(x['id'] for x in rewards['choice_items']):
        w.append('choice items differ: html %s, g_quests %s'
                 % (html_choice, sorted(x['id'] for x in rewards['choice_items'])))
    if html_items != sorted(x['id'] for x in rewards['items']):
        w.append('reward items differ: html %s, g_quests %s' % (html_items, sorted(x['id'] for x in rewards['items'])))
    if rep_html and sorted(rep_html) != sorted((x['faction_id'], x['value']) for x in rewards['reputation']):
        w.append('reputation differs: html %s' % rep_html)
    r['map_points'] = quest_map_points(h)
    r['warnings'] = w
    return r


# ------------------------------------------------------------------------------------------ npc / object / item

def _react(v):
    if not isinstance(v, list):
        return None
    a = v[0] if len(v) > 0 else None
    hh = v[1] if len(v) > 1 else None
    return {'alliance': REACT.get(a), 'horde': REACT.get(hh), 'raw': v}


def _money_li(lis):
    for x in lis:
        m = re.search(r'\[money=(\d+)\]', x)
        if m:
            return int(m.group(1))
    return None


def parse_npc(h, nid, lang='en'):
    nid = int(nid)
    w = []
    g = g_record(h, 'npc', nid, w)
    if not g:
        w.append('no g_npcs record')
    info = infobox(h)
    lis = infobox_items(info)
    lvs = listviews(h, w)
    rel = relations(lvs)
    fac = re.search(r'\[url=' + LNK + r'faction=(\d+)[^\]]*\]([^\[]*)\[/url\]', info)
    r = {'id': nid, 'lang': lang, 'url': page_url('npc' if lang == 'en' else 'npc_' + lang, nid),
         'name': g.get('name'), 'subname': g.get('tag'),
         'level_min': g.get('minlevel'), 'level_max': g.get('maxlevel'),
         'classification_id': g.get('classification'), 'classification': CLASSIFICATION.get(g.get('classification')),
         'boss': bool(g.get('boss')), 'type_id': g.get('type'), 'type': CREATURE_TYPE.get(g.get('type')),
         'family': g.get('family'), 'react': _react(g.get('react')),
         'faction': {'id': int(fac.group(1)), 'name': htmllib.unescape(fac.group(2))} if fac else None,
         'zones': g.get('location') or [], 'has_quests': bool(g.get('hasQuests')),
         'worth_money': _money_li(lis), 'can_repair': any('Can repair' in x or 'Kann reparieren' in x for x in lis),
         'infobox': [markup_text(x) for x in lis], 'forever': forever_info(g, info),
         'locations': mapper_locations(h)}
    loot = {}
    for key in ('drops', 'pickpocketing', 'skinning', 'mining', 'herbalism', 'salvaging', 'engineering',
                'drop_currency'):
        if key in rel:
            loot[key] = [dict(item_id=e['id'], name=e['name'], quality=e.get('quality'), count=e.get('count'),
                              outof=e.get('outof'), rate=e.get('rate'), stack=e.get('stack'), kind=e['kind'])
                         for e in rel[key]]
            loot[key + '_total'] = lvs[key.replace('_', '-')]['total_count'] if key.replace('_', '-') in lvs else None
    r['loot'] = loot
    r['quests'] = {k: [{'id': e['id'], 'name': e['name'], 'level': e.get('level'), 'side': e.get('side')}
                       for e in rel.get(k, [])] for k in ('starts', 'ends', 'objective_of')}
    r['sells'] = [{'item_id': e['id'], 'name': e['name'], 'cost_money': e.get('cost_money'),
                   'cost_items': e.get('cost_items'), 'cost_currencies': e.get('cost_currencies'),
                   'stock': e.get('stock'), 'stack': e.get('stack'), 'standing': e.get('standing')}
                  for e in rel.get('sells', [])]
    r['abilities'] = [{'spell_id': e['id'], 'name': e['name']} for e in rel.get('abilities', [])]
    r['teaches'] = [{'spell_id': e['id'], 'name': e['name']} for k in rel if k.startswith('teaches') for e in rel[k]]
    r['relations'] = {k: v for k, v in rel.items() if k not in ('drops', 'pickpocketing', 'skinning', 'sells',
                                                                'abilities',
                                                                'starts', 'ends', 'objective_of', 'outfit', 'models')}
    if g and g.get('location') and not r['locations']:
        w.append('zones listed but no coordinates')
    r['warnings'] = w
    return r


def parse_object(h, oid, lang='en'):
    oid = int(oid)
    w = []
    g = g_record(h, 'object', oid, w)
    if not g:
        w.append('no g_objects record')
    info = infobox(h)
    lis = infobox_items(info)
    lvs = listviews(h, w)
    rel = relations(lvs)
    sp = re.search(r'\[spell=(\d+)\]', ' '.join(x for x in lis if 'spell' in x))
    r = {'id': oid, 'lang': lang, 'url': page_url('object' if lang == 'en' else 'object_' + lang, oid),
         'name': g.get('name'), 'type': g.get('type'), 'zones': g.get('location') or [],
         'opened_with_spell': int(sp.group(1)) if sp else None,
         'infobox': [markup_text(x) for x in lis], 'forever': forever_info(g, info),
         'locations': mapper_locations(h)}
    r['quests'] = {k: [{'id': e['id'], 'name': e['name'], 'level': e.get('level'), 'side': e.get('side')}
                       for e in rel.get(k, [])] for k in ('starts', 'ends', 'objective_of')}
    r['contains'] = [dict(item_id=e['id'], name=e['name'], quality=e.get('quality'), count=e.get('count'),
                          outof=e.get('outof'), rate=e.get('rate'), stack=e.get('stack'))
                     for k in ('contains', 'mining', 'herbalism') for e in rel.get(k, [])]
    r['relations'] = {k: v for k, v in rel.items()
                      if k not in ('starts', 'ends', 'objective_of', 'contains', 'same_model_as')}
    r['warnings'] = w
    return r


def parse_item(h, iid, lang='en'):
    iid = int(iid)
    w = []
    g = g_record(h, 'item', iid, w)
    if not g:
        w.append('no g_items record')
    info = infobox(h)
    lis = infobox_items(info)
    lvs = listviews(h, w)
    rel = relations(lvs)
    gat = gatherer(h)
    own = (gat.get(3) or {}).get(str(iid)) or {}
    tip = None
    m = re.search(r'g_items\[%d\]\.tooltip_\w+ = ' % iid, h)
    if m:
        t = jslit.parse_at(h, m.end())
        if isinstance(t, str):
            t = re.sub(r'<!--.*?-->', '', t)
            tip = text_of(re.sub(r'</(?:tr|table|div|p)>', '\n', t))
            tip = re.sub(r'\n{2,}', '\n', tip)
    je = g.get('jsonequip') or {}
    oje = own.get('jsonequip') or {}
    r = {'id': iid, 'lang': lang, 'url': page_url('item' if lang == 'en' else 'item_' + lang, iid),
         'name': g.get('name'), 'quality': g.get('quality'), 'item_level': g.get('level'),
         'req_level': g.get('reqlevel'),
         'class_id': g.get('classs'), 'subclass_id': g.get('subclass'), 'slot': g.get('slot'),
         'side': SIDES.get(g.get('side')), 'class_mask': g.get('reqclass'),
         'icon': own.get('icon'), 'sell_price': oje.get('sellprice', je.get('sellprice')),
         'max_count': je.get('maxcount'), 'source': g.get('source') or [], 'source_more': g.get('sourcemore') or [],
         'tooltip': tip, 'infobox': [markup_text(x) for x in lis], 'forever': forever_info(g, info)}
    r['dropped_by'] = [dict(npc_id=e['id'], name=e['name'], level_min=e.get('level_min'), level_max=e.get('level_max'),
                            zones=e.get('zones'), count=e.get('count'), outof=e.get('outof'), rate=e.get('rate'))
                       for e in rel.get('dropped_by', [])]
    r['contained_in'] = [dict(kind=e['kind'], id=e['id'], name=e['name'], count=e.get('count'), outof=e.get('outof'),
                              rate=e.get('rate'))
                         for k in ('contained_in_object', 'contained_in_item', 'pick_pocketed_from', 'skinned_from',
                                   'mined_from', 'gathered_from', 'fished_in')
                         for e in rel.get(k, [])]
    r['sold_by'] = [dict(npc_id=e['id'], name=e['name'], zones=e.get('zones'), cost_money=e.get('cost_money'),
                         stock=e.get('stock')) for e in rel.get('sold_by', [])]
    r['quests'] = {k: [{'id': e['id'], 'name': e['name'], 'level': e.get('level'), 'side': e.get('side')}
                       for e in rel.get(k, [])] for k in ('starts', 'objective_of', 'provided_for', 'reward_from')}
    r['relations'] = {k: v for k, v in rel.items() if k not in (
        'dropped_by', 'contained_in_object', 'contained_in_item', 'pick_pocketed_from', 'skinned_from', 'mined_from',
        'gathered_from', 'fished_in', 'sold_by', 'starts', 'objective_of', 'provided_for', 'reward_from', 'see_also')}
    r['warnings'] = w
    return r


PARSERS = {'quest': parse_quest, 'npc': parse_npc, 'object': parse_object, 'item': parse_item}


def parse(kind, pid, h):
    base, lang = split_kind(kind)
    if base not in PARSERS:
        raise KeyError(kind)
    return PARSERS[base](h, pid, lang)
