import os
import sys
import types
import unittest
from unittest import mock

sys.modules.setdefault('pymysql', types.ModuleType('pymysql'))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import support_server


class HomePageTest(unittest.TestCase):
    def render_home(self, tickets):
        handler = support_server.Handler.__new__(support_server.Handler)
        handler.session = {'bnet': 7, 'char': None, 'realm': 1, 'account': 3, 'staff': False, 'level': 0}
        pages = []
        handler.page = lambda title, body, lead='', **kwargs: pages.append(body)
        with mock.patch.object(support_server, 'auth_db', return_value=None), \
                mock.patch.object(support_server, 'query', return_value=tickets):
            handler.home()
        self.assertEqual(len(pages), 1)
        return pages[0]

    def test_home_lists_the_latest_tickets(self):
        body = self.render_home([{'id': 41, 'category': 'bug', 'subject': 'Hogger <b>', 'status': 'open', 'updated': 1796112000}])

        self.assertIn('Your latest tickets', body)
        self.assertIn('/ticket?id=41', body)
        self.assertIn('Hogger &lt;b&gt;', body)

    def test_home_without_tickets(self):
        body = self.render_home([])

        self.assertNotIn('Your latest tickets', body)


if __name__ == '__main__':
    unittest.main()
