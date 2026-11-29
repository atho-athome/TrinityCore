"""Source and status detection from free text (SQL headers, code comments, commit messages).

The order follows the source rules of AGENTS.md: client data / official DBCache and Blizzard's own posts first, then two
independent Forever community sources, then one, then vanilla references (VMaNGOS/CMaNGOS are not Forever evidence),
then values someone set by hand.
"""
import re

# status keys, best first. 'info' rows carry values only and do not count towards progress.
STATUSES = ['confirmed', 'determined', 'partial', 'reference', 'assumed', 'upstream', 'missing', 'unknown',
            'na', 'info']

SIGNALS = [
    # key, label, regex (case insensitive), tier
    ('dbcache', 'offizieller DBCache.bin', r'dbcache|hotfix cache|xfth', 'client'),
    ('client', 'Client-DB2', r'client db2|\b\w+\.db2\b|db2 (?:row|record|file)|byte-exact|the client ships|'
                             r'client (?:record|row|data|strings?)|from the client|client diff|tools/client_diff', 'client'),
    ('blizzard', 'Blizzard (Push/Forum/Patchnotes)', r'blizzard|hotfix push|\bpush \d{6}\b|us\.forums|patch notes', 'client'),
    ('sniff', 'Sniff/Log des offiziellen Servers', r'\bsniff(?:s|ed)?\b|azeroth project|sakhwoow|combat ?log of the official|'
                                                     r'official (?:realm|server)s? (?:log|capture|packet)', 'client'),
    ('foreverdb', 'ForeverDB', r'foreverdb', 'community'),
    ('wowhead', 'Wowhead Forever', r'wowhead', 'community'),
    ('questie', 'QuestieDB', r'questie', 'community'),
    ('wft', 'wowforevertalents', r'wowforevertalents', 'community'),
    ('wowsims', 'wowsims/forever', r'wowsims|\bEV-\d{4}\b', 'community'),
    ('report', 'Spielerbericht (Discord/GitHub)', r'discord|github #\d+|\bbug report|reported by', 'report'),
    ('vanilla', 'Vanilla-Referenz (VMaNGOS/CMaNGOS/1.12)', r'vmangos|cmangos|\bmangos\b|vanilla|1\.12|3\.3\.5|wotlk', 'reference'),
    ('upstream', 'TrinityCore upstream', r'\bupstream\b|\btdb\b', 'upstream'),
    ('assumed', 'selbst gesetzt / geschätzt', r'self[- ]written|written by hand|own (?:text|wording|value)|'
                                              r'(?<!never )(?<!not )guess(?:ed)?\b|estimat|placeholder|made up|'
                                              r'no source|without a source|assum', 'assumed'),
]
_COMPILED = [(k, label, re.compile(rx, re.I), tier) for k, label, rx, tier in SIGNALS]
SIGNAL_LABELS = {k: label for k, label, _, _ in SIGNALS}
PTR_RX = re.compile(r'\bPTR\b')


def signals(text):
    """Keys of all source signals found in text."""
    return [k for k, _, rx, _ in _COMPILED if rx.search(text or '')]


def status_from_signals(sig):
    """(status, reason) for a set of signal keys."""
    tiers = {t for k, _, _, t in _COMPILED if k in sig}
    community = [k for k, _, _, t in _COMPILED if k in sig and t == 'community']
    if 'client' in tiers:
        src = [SIGNAL_LABELS[k] for k in sig if k in ('dbcache', 'client', 'blizzard')]
        return 'confirmed', 'Quelle: ' + ', '.join(src)
    if len(community) >= 2:
        return 'confirmed', 'zwei unabhängige Forever-Quellen: ' + ', '.join(SIGNAL_LABELS[k] for k in community)
    if community:
        return 'determined', 'eine Forever-Quelle: ' + SIGNAL_LABELS[community[0]]
    if 'report' in tiers and 'reference' not in tiers:
        return 'determined', 'nur Spielerbericht (Verhalten beobachtet, Wert nicht belegt)'
    if 'reference' in tiers:
        return 'reference', 'nur Vanilla-Referenz (keine Forever-Evidenz)'
    if 'assumed' in tiers:
        return 'assumed', 'als selbst gesetzt/geschätzt markiert'
    if 'upstream' in tiers:
        return 'upstream', 'upstream-Verhalten'
    return 'unknown', 'keine Quelle angegeben'


def classify(text):
    sig = signals(text)
    st, why = status_from_signals(sig)
    flags = []
    if 'assumed' in sig and st != 'assumed':
        flags.append('enthält selbst gesetzte/geschätzte Teile')
    if re.search(r'tested in game|im spiel getestet|in-game test', text or '', re.I):
        flags.append('im Spiel getestet (laut Text)')
    if 'report' in sig and st not in ('determined',):
        flags.append('Spielerbericht')
    if PTR_RX.search(text or ''):
        flags.append('PTR')
    return dict(status=st, reason=why, signals=sig, flags=flags)
