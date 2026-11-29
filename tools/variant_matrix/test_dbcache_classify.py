"""Unit tests of the parts of tools/client_diff/dbcache.py the Hotfix-Pushes area relies on: which sql/custom/hotfixes
files count as Blizzard data, and the record compare in the client file's own layout (string fields included) for
tables whose meta does not describe the client file. The last class reads the client DB2 files of $FOREVER_DB2_DIR
(default /home/claude/forever-test/data/dbc/enUS) and is skipped without them.

Run: python3 -I tools/variant_matrix/test_dbcache_classify.py
"""
import os
import re
import sys
import unittest

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'client_diff'))
import dbcache  # noqa: E402
import wdc5  # noqa: E402

REPO = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
DB2_DIR = os.environ.get('FOREVER_DB2_DIR', '/home/claude/forever-test/data/dbc/enUS')


class BlizzardFiles(unittest.TestCase):
    def blizzard(self, f):
        return bool(re.search(dbcache.BLIZZARD_FILES, f))

    def test_dbcache_imports(self):
        for f in ('2026_11_27_11_hotfixes_forever_balance_rework_dbcache.sql',
                  '2026_11_27_20_hotfixes_forever_dbcache_items.sql',
                  '2026_11_27_21_hotfixes_forever_dbcache_spells.sql',
                  '2026_11_27_22_hotfixes_forever_dbcache_traits_curves_criteria.sql',
                  '2026_11_27_23_hotfixes_forever_dbcache_world.sql'):
            self.assertTrue(self.blizzard(f), f)

    def test_deliberate(self):
        for f in ('2026_09_26_00_hotfixes_classic_70009_layouts.sql', '2026_09_28_00_hotfixes_classic_spell_duplicates.sql'):
            self.assertFalse(self.blizzard(f), f)

    def test_every_repo_dbcache_file(self):
        d = os.path.join(REPO, 'sql/custom/hotfixes')
        files = [f for f in os.listdir(d) if 'dbcache' in f] if os.path.isdir(d) else []
        for f in files:
            self.assertTrue(self.blizzard(f), f)


# a raw client record: field 0 a string (offset 100 -> b'abc'), field 1 the id (bitpacked), field 2 a plain 32 bit int
INFO = dict(fields=[(0, 1, 32), (5, 1, None), (0, 1, 32)], strings={7: {(0, 0): b'abc', (2, 0): b''},
                                                                    8: {(0, 0): b'de', (2, 0): b''}})
ROWS = {7: [[100], [7], [0]], 8: [[90], [8], [0]]}


class RawStrings(unittest.TestCase):
    def test_string_field_inline(self):
        samples = [(7, b'abc\0' + b'\x07\0\0\0' + b'\0\0\0\0'), (8, b'de\0' + b'\x08\0\0\0' + b'\0\0\0\0')]
        w = dbcache._raw_widths(INFO, ROWS, samples)
        self.assertEqual(w, ['S', 4, 4])
        self.assertTrue(dbcache._raw_match(INFO, ROWS[7], samples[0][1], w, 7))
        self.assertTrue(dbcache._raw_match(INFO, ROWS[8], samples[1][1], w, 8))
        self.assertFalse(dbcache._raw_match(INFO, ROWS[7], b'abd\0' + b'\x07\0\0\0' + b'\0\0\0\0', w, 7))
        self.assertFalse(dbcache._raw_match(INFO, ROWS[7], b'abc\0' + b'\x07\0\0\0' + b'\x01\0\0\0', w, 7))

    def test_no_strings_no_string_option(self):
        info = dict(INFO, strings={})
        self.assertEqual(dbcache._raw_opts(info, dbcache._raw_elems(info, ROWS[7], 7)), [(4,), (1, 2, 4, 8), (4,)])


@unittest.skipUnless(os.path.isdir(DB2_DIR), 'no client DB2 folder %s' % DB2_DIR)
class ClientFiles(unittest.TestCase):
    """71139: our Locale and UiModelSceneActor metas do not describe the client files (layout hash differs)."""

    def test_locale_ids_from_file(self):
        rows, info = wdc5.read_raw(os.path.join(DB2_DIR, 'Locale.db2'))
        self.assertIn(14, rows)
        self.assertIn(16, rows)
        self.assertEqual(info['strings'][14][(0, 0)], b'Brazilian Portuguese')
        client = dbcache.Client(dbcache.Layouts(REPO), DB2_DIR)
        self.assertEqual(client.raw_check('Locale', 14, None), 'has')
        self.assertEqual(client.raw_check('Locale', 15, None), 'lacks')

    def test_ui_model_scene_actor_string(self):
        rows, info = wdc5.read_raw(os.path.join(DB2_DIR, 'UiModelSceneActor.db2'))
        self.assertEqual(len(info['fields']), 11)
        self.assertEqual(info['strings'][380][(0, 0)], b'wrapped')


if __name__ == '__main__':
    unittest.main()
