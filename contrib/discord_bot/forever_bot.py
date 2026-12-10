#!/usr/bin/env python3
"""Forever Discord bot: server status, in-game chat relay and account creation.

One bot for the whole server:
  - status: every worldserver (one per ruleset realm), bnetserver, the support website (and MySQL if wanted) is checked
    with a TCP connect; changes are posted ("Roleplay realm is up") and one status board message is kept up to date.
  - chat: each realm's worldserver writes its General / Trade / LookingForGroup / city channel chat to its own Chat.log
    (TrinityCore's chat_log script, enabled with a Logger in worldserver.conf); the bot posts new lines to that realm's
    Discord channel as "[General] <Name> hi guys".
  - /register: a form for e-mail + password; the account is created with "bnetaccount create", run on a worldserver
    through the admin panel API with the bot's API token (player counts and Discord -> game chat use the panel too).

Setup and every config key: README.md next to this file. Usage: python forever_bot.py [discord_bot.json]
"""
import asyncio
import datetime
import ipaddress
import json
import logging
import os
import re
import ssl
import sys
import time
import traceback
import urllib.error
import urllib.parse
import urllib.request

import discord
from discord import app_commands

HERE = os.path.dirname(os.path.abspath(__file__))
CFG = {}
CFG_DIR = HERE
STATE = {}
STATE_PATH = ''
BOT_ID = b'forever-discord-bot\n'

log = logging.getLogger('forever_bot')
discord.VoiceClient.warn_nacl = discord.VoiceClient.warn_dave = False     # no voice: do not warn about its libraries


# ---------------------------------------------------------------- config and state

def config_path(path):
    """Paths in the config may be relative to the config file."""
    return path if not path or os.path.isabs(path) else os.path.normpath(os.path.join(CFG_DIR, path))


def load_config(path):
    global CFG, CFG_DIR, STATE_PATH
    with open(path, encoding='utf-8-sig') as f:
        CFG = json.load(f)
    CFG_DIR = os.path.dirname(os.path.abspath(path))
    STATE_PATH = config_path(CFG.get('state_file') or 'discord_bot_state.json')


def load_state():
    global STATE
    try:
        with open(STATE_PATH, encoding='utf-8') as f:
            STATE = json.load(f)
    except (OSError, ValueError):
        STATE = {}
    STATE.setdefault('accounts', {})


def save_state():
    tmp = STATE_PATH + '.tmp'
    with open(tmp, 'w', encoding='utf-8') as f:
        json.dump(STATE, f, indent=2)
    os.replace(tmp, STATE_PATH)


def channel_id(value):
    try:
        return int(value or 0)
    except (TypeError, ValueError):
        return 0


# ---------------------------------------------------------------- admin panel API

class PanelError(Exception):
    def __init__(self, code, detail=''):
        super().__init__('%s%s' % (code, ': ' + detail if detail else ''))
        self.code = code


REALM_DOWN_ERRORS = {'worldserver_unavailable', 'realm_stopping', 'realm_not_found', 'unreachable'}
NOT_ALLOWED_ERRORS = {'not_authenticated', 'session_expired', 'permission_denied', 'command_not_permitted'}
PANEL_COMMAND_BYTES = 255


def panel_url_secure(url):
    parts = urllib.parse.urlsplit(url)
    if parts.scheme == 'https':
        return True
    if parts.scheme != 'http':
        return False
    if parts.hostname == 'localhost':
        return True
    try:
        return ipaddress.ip_address(parts.hostname or '').is_loopback
    except ValueError:
        return False


def panel_configured():
    panel = CFG.get('panel') or {}
    return bool(panel.get('url') and panel.get('token') and not panel['token'].startswith('PUT')
                and panel_url_secure(panel['url']))


class NoRedirect(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, req, fp, code, msg, headers, newurl):
        return None


def panel_request_sync(method, path, body=None):
    panel = CFG['panel']
    if not panel_url_secure(panel['url']):
        raise PanelError('insecure_url')
    data = json.dumps(body).encode() if body is not None else None
    request = urllib.request.Request(panel['url'].rstrip('/') + path, data=data, method=method, headers={
        'Authorization': 'Bearer ' + panel['token'], 'Accept': 'application/json', 'Content-Type': 'application/json'})
    context = ssl.create_default_context(cafile=config_path(panel['ca_file'])) if panel.get('ca_file') else None
    opener = urllib.request.build_opener(NoRedirect, urllib.request.HTTPSHandler(context=context))
    try:
        with opener.open(request, timeout=float(panel.get('timeout_seconds', 15))) as answer:
            return json.loads(answer.read() or b'null')
    except urllib.error.HTTPError as e:
        with e:
            try:
                code = json.loads(e.read()).get('error') or 'http_%d' % e.code
            except (ValueError, AttributeError):
                code = 'http_%d' % e.code
        raise PanelError(code) from None
    except TimeoutError:
        raise PanelError('timeout') from None
    except (OSError, ValueError) as e:
        raise PanelError('unreachable', str(getattr(e, 'reason', e))) from None


async def panel_request(method, path, body=None):
    return await asyncio.to_thread(panel_request_sync, method, path, body)


async def panel_realm_status(realm_id):
    status = (await panel_request('GET', '/api/overview/realms/%d' % int(realm_id))).get('status')
    if not status:
        return None, None
    return status.get('playersOnline'), short_uptime(int(status.get('uptimeSeconds') or 0))


async def panel_command(realm_id, text):
    run = await panel_request('POST', '/api/realms/%d/commands' % int(realm_id), {'text': text})
    return bool(run.get('success')), list(run.get('output') or [])


def discord_say_command(sender, text):
    command = 'discord say %s %s' % (sender, text)
    return command.encode()[:PANEL_COMMAND_BYTES].decode(errors='ignore')


async def register_account(realm_ids, email, password):
    if not panel_configured():
        log.error('/register: no panel API token configured, or panel.url is plain http to another machine ("panel" in the config)')
        return 'unavailable'
    error = None
    for realm_id in realm_ids:
        try:
            success, output = await panel_command(realm_id, 'bnetaccount create %s %s' % (email, password))
        except PanelError as e:
            error = e
            if e.code == 'timeout':
                log.error('/register %s: no answer from the panel in time; the account may have been created', email)
                return 'timeout'
            if e.code in REALM_DOWN_ERRORS:
                continue
            if e.code in NOT_ALLOWED_ERRORS:
                log.error('/register %s: the panel refused it (%s): the token needs role 1196 and its account the '
                          'bnetaccount create permission (README.md)', email, e.code)
                return 'unavailable'
            log.error('/register %s: %s', email, e)
            return 'failed'
        text = '\n'.join(output)
        if 'already exist' in text.lower():
            return 'exists'
        if success and 'account created' in text.lower():      # "Battle.net account created: x with game account N#1"
            return 'created'
        log.error('/register %s: unexpected answer: %s', email, text)
        return 'failed'
    log.error('/register %s: %s', email, error or 'no realm configured with a realm_id')
    return 'offline'


REGISTER_TEXT = {
    'exists': 'An account with that e-mail already exists.',
    'offline': 'The game servers are offline, so no account can be created right now. Please try again later.',
    'unavailable': 'Account creation is not available right now. Please tell a game master.',
    'failed': 'The account could not be created. Please tell a game master.',
    'timeout': 'The game server took too long to answer, so the account may or may not have been created. '
               'Try logging in with it; if that does not work, please tell a game master.',
}


# ---------------------------------------------------------------- status

class Target:
    """One thing whose up/down state is watched: a realm's worldserver or a service (bnetserver, website, MySQL)."""

    def __init__(self, cfg, realm):
        self.cfg = cfg
        self.realm = realm
        self.name = cfg.get('name') or ('%s:%s' % (cfg.get('host'), cfg.get('port')))
        self.show = cfg.get('show', True)           # on the status board and /status
        self.announce = cfg.get('announce', True)   # "... is up / is down" messages
        self.host = cfg.get('host', '127.0.0.1')
        self.port = int(cfg['port'])
        self.up = None              # None = not checked yet
        self.fails = 0
        self.since = None           # when the bot saw it go up or down (None: already so when the bot started)
        self.players = None         # realms: players online from the panel overview
        self.uptime = None          # realms: uptime from the panel overview, e.g. "3h 12m"
        self.factions = None        # realms: (alliance, horde) online characters from the characters database


async def probe(host, port, timeout):
    try:
        _, writer = await asyncio.wait_for(asyncio.open_connection(host, port), timeout)
    except (OSError, asyncio.TimeoutError):
        return False
    writer.close()
    try:
        await writer.wait_closed()
    except OSError:
        pass
    return True


def short_uptime(seconds):
    """Seconds -> '2d 3h 12m' (seconds only while under a minute)."""
    parts = [(seconds // 86400, 'd'), (seconds // 3600 % 24, 'h'), (seconds // 60 % 60, 'm')]
    return ' '.join('%d%s' % (n, u) for n, u in parts if n) or '%ds' % seconds

# Faction of each playable race (server RaceMask.h RACEMASK_ALLIANCE: Skyborne 95 = High Order / Alliance, 96 = Windshaper /
# Horde); 24 = Pandaren before choosing a faction; every other playable race is Horde
ALLIANCE_RACES = {1, 3, 4, 7, 11, 22, 25, 29, 30, 32, 34, 37, 52, 85, 86, 95}
NEUTRAL_RACES = {24}


def faction_counts(characters_db):
    """(alliance, horde) characters online on one realm, from its characters database (config "db")."""
    import pymysql          # only needed for faction counts; the repack's Python ships it
    db = CFG['db']
    conn = pymysql.connect(host=db.get('host', '127.0.0.1'), port=int(db.get('port', 3306)), user=db['user'],
                           password=db.get('password', ''), database=characters_db, connect_timeout=5)
    try:
        with conn.cursor() as cur:
            cur.execute('SELECT race, COUNT(*) FROM characters WHERE online = 1 GROUP BY race')
            rows = cur.fetchall()
    finally:
        conn.close()
    alliance = sum(n for race, n in rows if race in ALLIANCE_RACES)
    horde = sum(n for race, n in rows if race not in ALLIANCE_RACES and race not in NEUTRAL_RACES)
    return alliance, horde


# ---------------------------------------------------------------- chat relay

# "Player Thrall (H) tells channel General - Durotar: hi" (the faction is written by servers since 2026-10-06, older ones leave it out)
CHAT_RE = re.compile(r'Player (\S+)(?: \(([AH])\))? tells channel (.+?): (.*)$')
DEFAULT_CHAT_FORMAT = '{faction}[{channel}] <{player}> {message}'
# WoW text escapes: colours (|cffRRGGBB, |cnIQ4:), hyperlinks (|Hitem:...|h[Name]|h -> [Name]), textures, line breaks
WOW_ESCAPES = re.compile(r'\|c[0-9a-fA-F]{8}|\|cn[^:|]*:|\|H[^|]*\|h|\|h|\|r|\|T[^|]*\|t|\|A[^|]*\|a|\|n')


class ChatTail:
    """Reads the lines a worldserver appends to its Chat.log. The file is rewritten when the server restarts (mode w)."""

    def __init__(self, path):
        self.path = path
        # existing chat is old news; a log that does not exist yet is read from its start once the server creates it
        try:
            self.offset = os.path.getsize(path)
        except OSError:
            self.offset = 0

    def read_new(self):
        try:
            size = os.path.getsize(self.path)
        except OSError:
            self.offset = 0
            return []
        if size < self.offset:
            self.offset = 0
        if size == self.offset:
            return []
        with open(self.path, 'rb') as f:
            f.seek(self.offset)
            data = f.read(size - self.offset)
        cut = data.rfind(b'\n')
        if cut < 0:
            return []               # wait until the line is complete
        self.offset += cut + 1
        return data[:cut].decode('utf-8', 'replace').splitlines()


def clean_wow_text(text):
    return WOW_ESCAPES.sub('', text).strip()


def discord_safe(text):
    return discord.utils.escape_mentions(discord.utils.escape_markdown(text))


def format_chat_line(line, realm):
    """'Player Foo (A) tells channel General - Elwynn Forest: hi' -> '[A] [General] <Foo> hi', or None if not relayed."""
    m = CHAT_RE.search(line)
    if not m:
        return None
    player, faction, channel, message = m.groups()
    base, _, zone = channel.partition(' - ')
    chat = CFG.get('chat', {})
    names = {k.lower(): v for k, v in (chat.get('channels') or {}).items()}
    # the in-game Discord channel (worldserver Discord.Channel.Name) is always relayed: configs made before 2026-10-07 have no
    # "Discord" entry in chat.channels, and their /6 chat never reached Discord
    game_channel = str(chat.get('game_channel') or 'Discord').lower()
    if names and base.lower() not in names and base.lower() != game_channel:
        return None
    message = clean_wow_text(message)
    if not message:
        return None
    return chat.get('format', DEFAULT_CHAT_FORMAT).format(
        channel=names.get(base.lower(), base), zone=discord_safe(zone), player=discord_safe(player),
        message=discord_safe(message), realm=realm.get('name', ''), faction='[%s] ' % faction if faction else '')


# ---------------------------------------------------------------- Discord -> game (the in-game Discord channel)

CUSTOM_EMOJI_RE = re.compile(r'<a?(:\w+:)\d+>')         # <:pepe:1234> -> :pepe:
NAME_KEEP_RE = re.compile(r'[^\w\-]', re.UNICODE)
CONTROL_RE = re.compile('[\x00-\x08\x0b\x0c\x0e-\x1f\x7f-\x9f\u061c\u200e\u200f\u202a-\u202e\u2066-\u2069]')


def discord_to_game(message):
    """(sender, text) of a Discord message for the game, plain text only, or None when nothing is left to send.
    Attachments, embeds, stickers and reactions are dropped; mentions become plain names (clean_content); no '|' (WoW escapes),
    no line breaks; the ".discord say" command is cut to 255 bytes (discord_say_command)."""
    text = CONTROL_RE.sub('', CUSTOM_EMOJI_RE.sub(r'\1', message.clean_content))
    text = ' '.join(text.replace('|', '/').split())
    if not text:
        return None                 # only an image, a sticker...
    name = NAME_KEEP_RE.sub('', message.author.display_name.replace(' ', '_'))[:24] or 'Discord'
    return name, text


# ---------------------------------------------------------------- Group Finder listings -> LFG channels

CLASS_NAMES = {1: 'Warrior', 2: 'Paladin', 3: 'Hunter', 4: 'Rogue', 5: 'Priest', 6: 'Death Knight', 7: 'Shaman', 8: 'Mage',
               9: 'Warlock', 10: 'Monk', 11: 'Druid', 12: 'Demon Hunter', 13: 'Evoker'}
_activity_names = None


def activity_name(activity_id):
    """GroupFinderActivity names from the client data (group_finder_activities.json next to this file)."""
    global _activity_names
    if _activity_names is None:
        try:
            with open(os.path.join(HERE, 'group_finder_activities.json'), encoding='utf-8') as f:
                _activity_names = {int(k): v for k, v in json.load(f).items()}
        except (OSError, ValueError):
            _activity_names = {}
    return _activity_names.get(activity_id, 'Activity %d' % activity_id)


class LfgLog:
    """The current listings of one realm, from its GroupFinder.log (one JSON line per change, written anew at server start)."""

    def __init__(self, path):
        self.path = path
        self.offset = 0
        self.listings = {}          # listing id -> last listed/updated event
        self.restarted = False      # the server started a new log: every post of this realm is stale

    def read(self):
        """Applies the new lines; returns True if anything changed."""
        try:
            size = os.path.getsize(self.path)
        except OSError:
            return False
        changed = False
        if size < self.offset:
            self.offset, self.listings, self.restarted, changed = 0, {}, True, True
        if size == self.offset:
            return changed
        with open(self.path, 'rb') as f:
            f.seek(self.offset)
            data = f.read(size - self.offset)
        cut = data.rfind(b'\n')
        if cut < 0:
            return changed
        self.offset += cut + 1
        for line in data[:cut].decode('utf-8', 'replace').splitlines():
            start = line.find('{')
            if start < 0:
                continue
            try:
                ev = json.loads(line[start:])
            except ValueError:
                continue
            if ev.get('event') == 'delisted':
                self.listings.pop(ev.get('id'), None)
            elif ev.get('event') in ('listed', 'updated'):
                self.listings[ev.get('id')] = ev
            changed = True
        return changed


PLAY_STYLES = {1: 'Learning', 2: 'Relaxed', 3: 'Competitive', 4: 'Carry Offered'}     # the listing's play style dropdown


def lfg_embed(ev, realm_name):
    names = [activity_name(a) for a in ev.get('activities', [])]
    title = ', '.join(names[:3]) + (' +%d' % (len(names) - 3) if len(names) > 3 else '') or 'Group'
    alliance = ev.get('faction') == 'A'
    text = '\n'.join(discord_safe(t) for t in (ev.get('title'), ev.get('comment')) if t)[:900]
    style = ev.get('playstyle') or 0
    if style:
        # green: Discord colours "+" lines of a diff code block (desktop and mobile)
        text += ('\n' if text else '') + '```diff\n+ %s\n```' % PLAY_STYLES.get(style, 'Play style %d' % style)
    embed = discord.Embed(title=title[:250], colour=discord.Colour.blue() if alliance else discord.Colour.red(),
                          description=text or None)
    lines = []
    for m in ev.get('members', []):
        roles = (' 🛡️' if m.get('tank') else '') + (' ➕' if m.get('healer') else '') + (' 🗡️' if m.get('damage') else '')
        lines.append('%s**%s** %d %s%s' % ('👑 ' if m.get('leader') else '', discord_safe(m.get('name', '?')), m.get('level', 0),
                                           CLASS_NAMES.get(m.get('class'), ''), roles))
    embed.add_field(name='%s · %d member%s' % ('Alliance' if alliance else 'Horde', len(lines), '' if len(lines) == 1 else 's'),
                    value='\n'.join(lines)[:1000] or '-', inline=False)
    embed.set_footer(text='%s · listed' % realm_name)
    if ev.get('time'):
        embed.timestamp = datetime.datetime.fromtimestamp(ev['time'], datetime.timezone.utc)
    return embed


# ---------------------------------------------------------------- accounts

EMAIL_RE = re.compile(r'^[A-Za-z0-9._%+-]{1,64}@[A-Za-z0-9-]+(\.[A-Za-z0-9-]+)+\Z')
PASSWORD_RE = re.compile(r'^[!#$%&()*+,\-./0-9:;<=>?@A-Z\[\]^_a-z{|}~]+\Z')   # printable ASCII without spaces and quotes


def account_settings():
    a = CFG.get('accounts', {})
    return {
        'enabled': a.get('enabled', True),
        'channel_id': channel_id(a.get('channel_id')),
        'required_role_id': channel_id(a.get('required_role_id')),
        'log_channel_id': channel_id(a.get('log_channel_id')),
        'max_per_user': int(a.get('max_per_user', 1)),
        'min_discord_account_age_days': float(a.get('min_discord_account_age_days', 0)),
        'cooldown_seconds': int(a.get('cooldown_seconds', 300)),
        'password_min': int(a.get('password_min_length', 8)),
        'password_max': min(int(a.get('password_max_length', 16)), 128),
        'success_text': a.get('success_text', 'Log in to the launcher with **{email}** and the password you chose.'),
    }


# ---------------------------------------------------------------- the bot

class ForeverBot(discord.Client):
    def __init__(self):
        intents = discord.Intents.default()
        # Discord -> game needs to read message text: the privileged Message Content intent (switched on in the Developer Portal)
        self.from_discord = bool(CFG.get('chat', {}).get('from_discord', False))
        intents.message_content = self.from_discord
        super().__init__(intents=intents, allowed_mentions=discord.AllowedMentions.none())
        self.tree = app_commands.CommandTree(self)
        self.realms = CFG.get('realms', [])
        # Discord channel id -> the realms whose in-game Discord channel gets its messages
        self.game_feeds = {}
        for r in self.realms:
            cid = channel_id(r.get('chat_channel_id'))
            if self.from_discord and cid and r.get('realm_id') is not None:
                self.game_feeds.setdefault(cid, []).append(r)
        self.feed_locks = {}            # realm id -> lock: one console command at a time per realm, in order
        # Group Finder: realm -> its log; no LFG channel set = nothing posted for that realm
        self.lfg = [(r, LfgLog(config_path(r['lfg_log']))) for r in self.realms
                    if r.get('lfg_log') and channel_id(r.get('lfg_channel_id'))]
        self.targets = [Target(r, r) for r in self.realms] + [Target(s, None) for s in CFG.get('services', [])]
        self.tails = [(r, ChatTail(config_path(r['chat_log']))) for r in self.realms
                      if r.get('chat_log') and channel_id(r.get('chat_channel_id'))]
        self.chat_queue = {}            # discord channel id -> lines waiting to be posted
        self.started = False
        self.last_register = {}         # discord user id -> time of the last /register try
        self.register_lock = asyncio.Lock()
        self.panel_error = None
        self.db_error = None
        self.add_commands()

    # ------------------------------------------------ startup / shutdown

    async def setup_hook(self):
        guild_id = channel_id(CFG.get('guild_id'))
        if guild_id:
            # guild commands appear at once; global ones can take up to an hour
            guild = discord.Object(id=guild_id)
            self.tree.copy_global_to(guild=guild)
            synced = await self.tree.sync(guild=guild)
        else:
            synced = await self.tree.sync()
        log.info('slash commands: %s', ', '.join('/' + c.name for c in synced))

    async def on_ready(self):
        log.info('logged in as %s (%s)', self.user, self.user.id)
        if self.started:
            return                      # on_ready also fires after a reconnect
        self.started = True
        self.loop.create_task(self.guard(self.status_loop))
        if self.tails:
            self.loop.create_task(self.guard(self.chat_loop))
        if self.lfg:
            self.loop.create_task(self.guard(self.lfg_loop))
            log.info('LFG posts: %s', ', '.join('%s -> #%s' % (r['name'], r['lfg_channel_id']) for r, _ in self.lfg))
            log.info('chat relay: %s', ', '.join('%s -> #%s' % (r['name'], r['chat_channel_id']) for r, _ in self.tails))
        if self.game_feeds:
            log.info('Discord -> game: %s', ', '.join('#%s -> %s' % (cid, ', '.join(r['name'] for r in rs)) for cid, rs in self.game_feeds.items()))

    async def on_message(self, message):
        """A message in a realm's Discord chat channel goes to that realm's in-game Discord channel (".discord say")."""
        realms = self.game_feeds.get(message.channel.id)
        if not realms or message.author.bot or message.webhook_id or message.type not in (discord.MessageType.default, discord.MessageType.reply):
            return                      # bots include this one: what it posts from the game never goes back in
        out = discord_to_game(message)
        if not out or not panel_configured():
            return
        sender, text = out
        for realm in realms:
            realm_id = realm['realm_id']
            lock = self.feed_locks.setdefault(realm_id, asyncio.Lock())
            async with lock:
                try:
                    success, reply = await panel_command(realm_id, discord_say_command(sender, text))
                    reply = ' '.join(reply)
                    if not success or 'sent to' not in reply:
                        log.warning('Discord -> %s: %s', realm['name'], reply.strip()[:200])
                except PanelError as e:
                    log.warning('Discord -> %s (panel realm %s): %s', realm['name'], realm_id, e)

    async def guard(self, loop_fn):
        """Keeps a background loop alive through unexpected errors (Discord hiccups, a log file in use...)."""
        while not self.is_closed():
            try:
                await loop_fn()
            except asyncio.CancelledError:
                raise
            except Exception:
                log.error('%s failed:\n%s', loop_fn.__name__, traceback.format_exc())
                await asyncio.sleep(10)

    async def final_sweep(self):
        """On stop (launcher Stop all stops the servers first): post what went down and mark the board as stale."""
        try:
            await asyncio.wait_for(self.check_targets(final=True), 8)
            await asyncio.wait_for(self.flush_chat(), 5)
            await asyncio.wait_for(self.update_board(offline=True), 5)
        except Exception as e:
            log.warning('shutdown update: %s', e)

    async def channel(self, cid):
        if not cid:
            return None
        ch = self.get_channel(cid)
        if ch is None:
            try:
                ch = await self.fetch_channel(cid)
            except discord.DiscordException as e:
                log.warning('channel %s: %s', cid, e)
                return None
        return ch

    async def send(self, ch, *args, **kwargs):
        """ch.send that logs instead of failing (no permission in that channel, Discord down)."""
        try:
            return await ch.send(*args, **kwargs)
        except discord.HTTPException as e:
            log.warning('cannot post in #%s (%s): %s', getattr(ch, 'name', '?'), ch.id, e)
            return None

    # ------------------------------------------------ status

    def status_cfg(self):
        s = CFG.get('status', {})
        return {
            'channel_id': channel_id(s.get('channel_id')),
            'board_channel_id': channel_id(s.get('board_channel_id')) or channel_id(s.get('channel_id')),
            'board': s.get('board', True),
            'announce': s.get('announce', True),
            'announce_on_start': s.get('announce_on_start', False),
            'interval': max(5, int(s.get('interval_seconds', 10))),
            'timeout': float(s.get('timeout_seconds', 3)),
            'fails_before_down': max(1, int(s.get('fails_before_down', 2))),
            'players_interval': int(s.get('players_interval_seconds', 60)),
            'mention_role_id': channel_id(s.get('mention_role_id')),
            'up_text': s.get('up_text', '🟢 **{name}** is up'),
            'down_text': s.get('down_text', '🔴 **{name}** is down'),
            'title': s.get('title', CFG.get('server_name', 'Forever') + ' server status'),
            'tidy': s.get('tidy', True),                        # delete older up/down messages, keep the board
            'keep': max(0, int(s.get('keep_messages', 1))),     # how many of the newest up/down messages stay
        }

    async def status_loop(self):
        sc = self.status_cfg()
        last_players = 0.0
        if sc['tidy']:
            await self.sweep_status_channel()
        await self.check_targets(first=True)
        while True:
            if sc['players_interval'] > 0 and time.time() - last_players >= sc['players_interval']:
                last_players = time.time()
                await self.read_player_counts()
                await self.update_board()
            await asyncio.sleep(sc['interval'])
            await self.check_targets()

    async def check_targets(self, first=False, final=False):
        sc = self.status_cfg()
        results = await asyncio.gather(*(probe(t.host, t.port, sc['timeout']) for t in self.targets))
        changed = []
        for t, ok in zip(self.targets, results):
            if ok:
                t.fails = 0
                if t.up is not True:
                    changed.append((t, t.up))
                    # found up when the bot started: since when is unknown (realms still show their own uptime)
                    t.up, t.since = True, (time.time() if t.up is False else None)
            else:
                t.fails += 1
                # a single missed connect (busy server, restart in progress) is not "down" yet; on the final sweep it is
                if t.up is not False and (t.up is None or final or t.fails >= sc['fails_before_down']):
                    changed.append((t, t.up))
                    # found down when the bot started: since when is unknown
                    t.up, t.since, t.players, t.uptime, t.factions = False, (time.time() if t.up else None), None, None, None
        if not changed:
            return
        for t, before in changed:
            log.info('%s: %s', t.name, 'up' if t.up else 'down')
        announced = [(t, before) for t, before in changed if t.announce]
        if sc['announce'] and announced and (not first or sc['announce_on_start']):
            ch = await self.channel(sc['channel_id'])
            if ch:
                lines = [(sc['up_text'] if t.up else sc['down_text']).format(name=t.name) for t, _ in announced]
                mention = ''
                if sc['mention_role_id'] and any(not t.up for t, _ in announced):
                    mention = '<@&%d> ' % sc['mention_role_id']
                msg = await self.send(ch, mention + '\n'.join(lines),
                                      allowed_mentions=discord.AllowedMentions(roles=bool(mention)))
                if msg and sc['tidy']:
                    await self.tidy_announcements(ch, msg.id)
        if any(t.realm and t.up for t, _ in changed):
            await self.read_player_counts()
        await self.update_board()

    async def tidy_announcements(self, ch, new_id):
        """Keeps only the newest 'keep_messages' up/down messages of the bot; the status board is never touched."""
        keep = self.status_cfg()['keep']
        posted = STATE.setdefault('status_messages', [])
        posted.append(new_id)
        old, STATE['status_messages'] = posted[:-keep] if keep else posted, posted[-keep:] if keep else []
        save_state()
        for mid in old:
            if mid != STATE.get('board_message_id'):
                await self.delete_message(ch.id, mid)

    async def sweep_status_channel(self):
        """At start: the bot's own older messages in the status channel (from before tidying, or a crash) go, except the board
        and the newest up/down messages. Messages of people are never touched. Needs Read Message History in that channel."""
        sc = self.status_cfg()
        ch = await self.channel(sc['channel_id'])
        if not ch:
            return
        mine = []
        try:
            async for m in ch.history(limit=500):
                if m.author.id == self.user.id and m.id != STATE.get('board_message_id'):
                    mine.append(m)                              # newest first
        except discord.Forbidden:
            log.warning('status channel: cannot read its history to clean up old messages; give the bot "Read Message History" '
                        'in #%s (new messages are tidied anyway)', getattr(ch, 'name', ch.id))
            return
        except discord.HTTPException as e:
            log.warning('status channel history: %s', e)
            return
        keep = sc['keep']
        STATE['status_messages'] = [m.id for m in reversed(mine[:keep])]
        save_state()
        removed = 0
        for m in mine[keep:]:
            try:
                await m.delete()
                removed += 1
            except discord.HTTPException:
                pass
        if removed:
            log.info('status channel: removed %d old messages', removed)

    async def read_player_counts(self):
        for t in self.targets:
            if t.realm and t.up and t.realm.get('characters_db') and CFG.get('db'):
                try:
                    t.factions = await asyncio.to_thread(faction_counts, t.realm['characters_db'])
                    self.db_error = None
                except Exception as e:
                    t.factions = None
                    if str(e) != self.db_error:
                        self.db_error = str(e)
                        log.warning('faction counts from %s (database %s): %s', t.name, t.realm['characters_db'], e)
        if not panel_configured():
            return
        for t in self.targets:
            if t.realm and t.up and t.realm.get('realm_id') is not None:
                try:
                    t.players, t.uptime = await panel_realm_status(t.realm['realm_id'])
                    self.panel_error = None
                except PanelError as e:
                    t.players = t.uptime = None
                    if str(e) != self.panel_error:     # say it once, not every minute
                        self.panel_error = str(e)
                        log.warning('player count from %s (panel realm %s): %s', t.name, t.realm['realm_id'], e)

    def board_embed(self, offline=False):
        sc = self.status_cfg()
        shown = [t for t in self.targets if t.show]
        all_up = all(t.up for t in shown)
        embed = discord.Embed(title=sc['title'], timestamp=discord.utils.utcnow(),
                              colour=discord.Colour.dark_grey() if offline else
                              discord.Colour.green() if all_up else discord.Colour.red())
        for t in shown:
            if t.up is None:
                value = '⚪ Unknown'
            elif t.up:
                value = '🟢 Online'
                if t.players is not None:
                    value += ' · %d player%s' % (t.players, '' if t.players == 1 else 's')
                if t.factions:
                    value += '\nAlliance %d · Horde %d' % t.factions
                if t.uptime:
                    value += '\nUp %s' % t.uptime
                elif t.since:
                    value += '\nUp since <t:%d:R>' % t.since
            else:
                value = '🔴 Offline' + ('\nDown since <t:%d:R>' % t.since if t.since else '')
            embed.add_field(name=t.name, value=value, inline=True)
        embed.set_footer(text='Status bot offline - last known state' if offline else 'Last checked')
        return embed

    async def update_board(self, offline=False):
        sc = self.status_cfg()
        if not sc['board']:
            return
        ch = await self.channel(sc['board_channel_id'])
        if not ch:
            return
        embed = self.board_embed(offline)
        msg_id = STATE.get('board_message_id')
        if msg_id and STATE.get('board_channel_id') == ch.id:
            try:
                await ch.get_partial_message(msg_id).edit(embed=embed)
                return
            except discord.NotFound:
                pass                    # deleted by someone: post a new one
            except discord.HTTPException as e:
                log.warning('status board: %s', e)
                return
        msg = await self.send(ch, embed=embed)
        if not msg:
            return
        STATE['board_message_id'], STATE['board_channel_id'] = msg.id, ch.id
        save_state()

    # ------------------------------------------------ chat relay

    async def lfg_loop(self):
        """Keeps one message per Group Finder listing in each realm's LFG channel: posted, edited as it changes, deleted."""
        posts = STATE.setdefault('lfg_posts', {})       # realm name -> {listing id: [channel id, message id]}
        # posts of an earlier run are not tied to this run's listings: remove them, the log rebuilds the current ones
        for realm, _ in self.lfg:
            for post in list(posts.get(realm['name'], {}).values()):
                await self.delete_message(post[0], post[1])
            posts[realm['name']] = {}
        save_state()
        while True:
            for realm, feed in self.lfg:
                if not feed.read():
                    continue
                mine = posts.setdefault(realm['name'], {})
                if feed.restarted:                          # the realm restarted: no listing survives
                    feed.restarted = False
                    for post in list(mine.values()):
                        await self.delete_message(post[0], post[1])
                    mine.clear()
                ch = await self.channel(channel_id(realm['lfg_channel_id']))
                if not ch:
                    continue
                for lid in [k for k in mine if int(k) not in feed.listings]:
                    post = mine.pop(lid)
                    await self.delete_message(post[0], post[1])
                for lid, ev in feed.listings.items():
                    key = str(lid)
                    sig = json.dumps(ev, sort_keys=True)            # only listings that really changed are edited
                    if key in mine and mine[key][2:] == [sig]:
                        continue
                    embed = lfg_embed(ev, realm['name'])
                    if key in mine:
                        try:
                            await ch.get_partial_message(mine[key][1]).edit(embed=embed)
                            mine[key] = mine[key][:2] + [sig]
                            continue
                        except discord.NotFound:
                            del mine[key]                           # deleted by someone: post it again
                        except discord.HTTPException as e:
                            log.warning('LFG post: %s', e)
                            continue
                    msg = await self.send(ch, embed=embed)
                    if msg:
                        mine[key] = [ch.id, msg.id, sig]
                save_state()
            await asyncio.sleep(float(CFG.get('lfg', {}).get('poll_seconds', 2)))

    async def delete_message(self, cid, mid):
        try:
            ch = await self.channel(cid)
            if ch:
                await ch.get_partial_message(mid).delete()
        except discord.HTTPException:
            pass                        # already gone

    async def chat_loop(self):
        poll = float(CFG.get('chat', {}).get('poll_seconds', 1))
        flush_every = float(CFG.get('chat', {}).get('flush_seconds', 2))
        last_flush = time.time()
        while True:
            for realm, tail in self.tails:
                for line in tail.read_new():
                    text = format_chat_line(line, realm)
                    if text:
                        self.chat_queue.setdefault(channel_id(realm['chat_channel_id']), []).append(text)
            if time.time() - last_flush >= flush_every:
                last_flush = time.time()
                await self.flush_chat()
            await asyncio.sleep(poll)

    async def flush_chat(self):
        """Posts the waiting lines, several per message (Discord allows 2000 characters, and ~5 messages / 5 s per channel)."""
        queue, self.chat_queue = self.chat_queue, {}
        for cid, lines in queue.items():
            ch = await self.channel(cid)
            if not ch:
                continue
            chunk = ''
            for line in lines:
                line = line[:1900]
                if chunk and len(chunk) + len(line) + 1 > 1900:
                    await self.send(ch, chunk)
                    chunk = ''
                chunk = chunk + '\n' + line if chunk else line
            if chunk:
                await self.send(ch, chunk)

    # ------------------------------------------------ slash commands

    def add_commands(self):
        bot = self

        @self.tree.command(name='status', description='Show which realms and services are online')
        async def status(interaction: discord.Interaction):
            await interaction.response.send_message(embed=bot.board_embed(), ephemeral=True)

        if not account_settings()['enabled']:
            return

        @self.tree.command(name='register', description='Create a game account')
        async def register(interaction: discord.Interaction):
            problem = bot.register_problem(interaction)
            if problem:
                await interaction.response.send_message(problem, ephemeral=True)
                return
            await interaction.response.send_modal(RegisterModal(bot))

    def register_problem(self, interaction):
        """Why this Discord user may not create an account (now), or None."""
        a = account_settings()
        user = interaction.user
        if a['channel_id'] and interaction.channel_id != a['channel_id']:
            return 'Please use this command in <#%d>.' % a['channel_id']
        if a['required_role_id'] and not any(r.id == a['required_role_id'] for r in getattr(user, 'roles', [])):
            return 'You need the <@&%d> role to create an account.' % a['required_role_id']
        age_days = (discord.utils.utcnow() - user.created_at).total_seconds() / 86400
        if age_days < a['min_discord_account_age_days']:
            return 'Your Discord account is too new to create a game account here.'
        made = STATE['accounts'].get(str(user.id), [])
        if a['max_per_user'] > 0 and len(made) >= a['max_per_user']:
            return 'You already created %s: %s.' % ('an account' if len(made) == 1 else '%d accounts' % len(made),
                                                    ', '.join('**%s**' % discord_safe(x['email']) for x in made))
        wait = self.last_register.get(user.id, 0) + a['cooldown_seconds'] - time.time()
        if wait > 0:
            return 'Please wait %d seconds before trying again.' % (wait + 1)
        return None

    async def create_account(self, interaction, email, password):
        """Returns the text shown to the user."""
        a = account_settings()
        if not EMAIL_RE.match(email) or len(email) > 320:
            return 'That is not a valid e-mail address (it is your login name, e.g. name@example.com).'
        if not (a['password_min'] <= len(password) <= a['password_max']):
            return 'The password must be %d to %d characters long.' % (a['password_min'], a['password_max'])
        if not PASSWORD_RE.match(password):
            return 'The password may only use letters, digits and symbols (no spaces or quotes).'
        if not panel_configured():
            log.error('/register: no panel API token configured, or panel.url is plain http to another machine ("panel" in the config)')
            return REGISTER_TEXT['unavailable']
        # accounts are shared by all realms (auth database): any running worldserver can create them
        realm_ids = [r['realm_id'] for r in self.realms if r.get('realm_id') is not None]
        realm_ids.sort(key=lambda i: not any(t.realm and t.realm.get('realm_id') == i and t.up for t in self.targets))
        async with self.register_lock:
            # the same user sending the form twice at once
            if a['max_per_user'] > 0 and len(STATE['accounts'].get(str(interaction.user.id), [])) >= a['max_per_user']:
                return 'You already created an account.'
            self.last_register[interaction.user.id] = time.time()
            outcome = await register_account(realm_ids, email, password)
            if outcome != 'created':
                return REGISTER_TEXT[outcome]
            STATE['accounts'].setdefault(str(interaction.user.id), []).append(
                {'email': email, 'discord': str(interaction.user), 'created': int(time.time())})
            save_state()
        log.info('/register: %s created %s', interaction.user, email)
        logch = await self.channel(a['log_channel_id'])
        if logch:
            await self.send(logch, '📝 %s (`%d`) created account **%s**' % (interaction.user.mention, interaction.user.id,
                                                                        discord_safe(email)))
        return '✅ Account created!\n' + a['success_text'].format(email=discord_safe(email))


class RegisterModal(discord.ui.Modal, title='Create a game account'):
    email = discord.ui.TextInput(label='E-mail (your login name)', placeholder='name@example.com', max_length=100)
    password = discord.ui.TextInput(label='Password', placeholder='only you can see this form', min_length=1, max_length=128)
    confirm = discord.ui.TextInput(label='Password again', min_length=1, max_length=128)

    def __init__(self, bot):
        super().__init__()
        self.bot = bot
        a = account_settings()
        self.password.min_length = self.confirm.min_length = a['password_min']
        self.password.max_length = self.confirm.max_length = a['password_max']

    async def on_submit(self, interaction: discord.Interaction):
        await interaction.response.defer(ephemeral=True, thinking=True)
        email, password = self.email.value.strip(), self.password.value
        if password != self.confirm.value:
            text = 'The two passwords are not the same. Please try again.'
        else:
            problem = self.bot.register_problem(interaction)
            text = problem or await self.bot.create_account(interaction, email, password)
        await interaction.followup.send(text, ephemeral=True)

    async def on_error(self, interaction: discord.Interaction, error: Exception):
        log.error('/register form: %s', ''.join(traceback.format_exception(error)))
        try:
            await interaction.followup.send('Something went wrong. Please tell a game master.', ephemeral=True)
        except discord.DiscordException:
            pass


# ---------------------------------------------------------------- launcher control port

async def control_handler(reader, writer):
    """The launcher finds the running bot by this port (like the website by 443) and stops it with Ctrl+C."""
    writer.write(BOT_ID)
    try:
        await writer.drain()
    finally:
        writer.close()


async def main():
    port = int(CFG.get('control_port', 8190))
    try:
        server = await asyncio.start_server(control_handler, '127.0.0.1', port) if port else None
    except OSError:
        log.error('port %d is in use: is the bot already running? (config "control_port")', port)
        return 1
    bot = ForeverBot()
    try:
        async with bot:
            try:
                await bot.start(CFG['token'])
            except discord.LoginFailure:
                log.error('Discord rejected the bot token: copy it again from the Developer Portal (README.md)')
                return 1
            except discord.PrivilegedIntentsRequired:
                log.error('Discord refused the Message Content intent that "from_discord" needs: Developer Portal -> your bot -> Bot -> '
                          'Privileged Gateway Intents -> turn on MESSAGE CONTENT INTENT (or set chat.from_discord to false)')
                return 1
            finally:
                if bot.started:
                    log.info('stopping: posting the last status')
                    await bot.final_sweep()
    finally:
        if server:
            server.close()
    return 0


if __name__ == '__main__':
    for stream in (sys.stdout, sys.stderr):
        stream.reconfigure(encoding='utf-8', errors='replace')     # names and chat can hold any character
    discord.utils.setup_logging(level=logging.INFO)
    cfg_file = sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, 'discord_bot.json')

    def not_set_up(message, *args):
        # started by the launcher's "Start all" before anyone set it up: keep the reason readable before the window closes
        log.error(message, *args)
        time.sleep(30)
        sys.exit(1)

    if not os.path.exists(cfg_file):
        not_set_up('%s not found: copy discord_bot.example.json to discord_bot.json and fill it in (README.md)', cfg_file)
    load_config(cfg_file)
    if not CFG.get('token') or CFG['token'].startswith('PUT'):
        not_set_up('no bot token in %s (README.md, "Create the Discord bot")', cfg_file)
    load_state()
    try:
        sys.exit(asyncio.run(main()))
    except KeyboardInterrupt:
        pass
