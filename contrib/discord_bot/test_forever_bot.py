import http.server
import json
import logging
import os
import sys
import threading
import time
import types
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

try:
    import discord  # noqa: F401
except ImportError:
    class _Anything:
        def __init__(self, *args, **kwargs):
            pass

        def __init_subclass__(cls, **kwargs):
            pass

    stub = types.ModuleType('discord')
    stub.VoiceClient = type('VoiceClient', (), {})
    stub.Client = _Anything
    stub.ui = types.SimpleNamespace(Modal=_Anything, TextInput=_Anything)
    stub.app_commands = types.ModuleType('discord.app_commands')
    sys.modules['discord'] = stub
    sys.modules['discord.app_commands'] = stub.app_commands

import forever_bot  # noqa: E402

forever_bot.log.setLevel(logging.CRITICAL)

TOKEN = 'tat_secret'


class FakePanel:

    def __init__(self):
        self.replies = {}
        self.delays = {}
        self.requests = []
        panel = self

        class Handler(http.server.BaseHTTPRequestHandler):
            def answer(self):
                length = int(self.headers.get('Content-Length') or 0)
                body = json.loads(self.rfile.read(length)) if length else None
                panel.requests.append({'method': self.command, 'path': self.path, 'body': body,
                                       'authorization': self.headers.get('Authorization')})
                queue = panel.replies.get((self.command, self.path)) or [(404, {'error': 'realm_not_found'})]
                status, reply, *headers = queue.pop(0) if len(queue) > 1 else queue[0]
                time.sleep(panel.delays.get((self.command, self.path), 0))
                data = json.dumps(reply).encode()
                self.send_response(status)
                for name, value in (headers[0] if headers else {}).items():
                    self.send_header(name, value)
                self.send_header('Content-Type', 'application/json')
                self.send_header('Content-Length', str(len(data)))
                self.end_headers()
                self.wfile.write(data)

            do_GET = do_POST = answer

            def log_message(self, *args):
                pass

        self.server = http.server.ThreadingHTTPServer(('127.0.0.1', 0), Handler)
        self.url = 'http://127.0.0.1:%d' % self.server.server_address[1]
        threading.Thread(target=self.server.serve_forever, args=(0.05,), daemon=True).start()

    def reply(self, method, path, *replies):
        self.replies[(method, path)] = list(replies)

    def close(self):
        self.server.shutdown()
        self.server.server_close()


def realm_overview(status):
    return {'realmId': 1, 'name': 'Normal realm', 'light': 'green' if status else 'red',
            'reason': None if status else 'unreachable', 'status': status, 'mayControl': False, 'restartPending': False}


def command_run(success, *output, command='bnetaccount create'):
    return {'command': command, 'success': success, 'output': list(output)}


class PanelTestCase(unittest.IsolatedAsyncioTestCase):
    def setUp(self):
        self.panel = FakePanel()
        self.addCleanup(self.panel.close)
        forever_bot.CFG = {'panel': {'url': self.panel.url, 'token': TOKEN}}


class RealmStatusTest(PanelTestCase):
    async def test_players_and_uptime_come_from_the_realm_overview(self):
        self.panel.reply('GET', '/api/overview/realms/1', (200, realm_overview(
            {'playersOnline': 7, 'playersOnlineMax': 9, 'uptimeSeconds': 2 * 86400 + 3 * 3600 + 12 * 60 + 5})))

        self.assertEqual(await forever_bot.panel_realm_status(1), (7, '2d 3h 12m'))

    async def test_requests_carry_the_bearer_token(self):
        self.panel.reply('GET', '/api/overview/realms/1', (200, realm_overview({'playersOnline': 0, 'uptimeSeconds': 42})))

        await forever_bot.panel_realm_status(1)

        self.assertEqual(self.panel.requests[0]['authorization'], 'Bearer tat_secret')

    async def test_uptime_under_a_minute_shows_seconds(self):
        self.panel.reply('GET', '/api/overview/realms/1', (200, realm_overview({'playersOnline': 1, 'uptimeSeconds': 42})))

        self.assertEqual(await forever_bot.panel_realm_status(1), (1, '42s'))

    async def test_a_realm_the_panel_cannot_reach_has_no_counts(self):
        self.panel.reply('GET', '/api/overview/realms/1', (200, realm_overview(None)))

        self.assertEqual(await forever_bot.panel_realm_status(1), (None, None))

    async def test_a_refused_token_raises_the_panel_error_code(self):
        self.panel.reply('GET', '/api/overview/realms/1', (401, {'error': 'not_authenticated'}))

        with self.assertRaises(forever_bot.PanelError) as raised:
            await forever_bot.panel_realm_status(1)
        self.assertEqual(raised.exception.code, 'not_authenticated')


class PanelUrlTest(PanelTestCase):
    def test_http_to_this_machine_is_allowed(self):
        for url in ('http://127.0.0.1:8443', 'http://localhost:8443', 'http://[::1]:8443', 'https://panel.example.com'):
            with self.subTest(url=url):
                forever_bot.CFG['panel']['url'] = url

                self.assertTrue(forever_bot.panel_configured())

    async def test_plain_http_to_another_host_is_refused_without_sending_the_token(self):
        for url in ('http://panel.example.com', 'http://10.0.0.5:8443', 'ftp://127.0.0.1'):
            with self.subTest(url=url):
                forever_bot.CFG['panel']['url'] = url

                self.assertFalse(forever_bot.panel_configured())
                with self.assertRaises(forever_bot.PanelError) as raised:
                    await forever_bot.panel_command(1, 'discord say Bob hi')
                self.assertEqual(raised.exception.code, 'insecure_url')

    async def test_a_redirect_is_not_followed_with_the_token(self):
        self.panel.reply('GET', '/api/overview/realms/1', (302, {}, {'Location': self.panel.url + '/elsewhere'}))
        self.panel.reply('GET', '/elsewhere', (200, realm_overview({'playersOnline': 1, 'uptimeSeconds': 1})))

        with self.assertRaises(forever_bot.PanelError) as raised:
            await forever_bot.panel_realm_status(1)
        self.assertEqual(raised.exception.code, 'http_302')
        self.assertEqual([r['path'] for r in self.panel.requests], ['/api/overview/realms/1'])


class RunCommandTest(PanelTestCase):
    async def test_runs_the_text_on_the_realm_and_returns_its_output(self):
        self.panel.reply('POST', '/api/realms/2/commands',
                         (200, command_run(True, 'Discord message sent to 3 players', command='discord say')))

        run = await forever_bot.panel_command(2, 'discord say Bob hi all')

        self.assertEqual(run, (True, ['Discord message sent to 3 players']))
        self.assertEqual(self.panel.requests[0]['body'], {'text': 'discord say Bob hi all'})
        self.assertEqual(self.panel.requests[0]['authorization'], 'Bearer tat_secret')

    async def test_a_command_the_game_account_may_not_run_raises_its_error_code(self):
        self.panel.reply('POST', '/api/realms/2/commands', (403, {'error': 'command_not_permitted'}))

        with self.assertRaises(forever_bot.PanelError) as raised:
            await forever_bot.panel_command(2, 'discord say Bob hi')
        self.assertEqual(raised.exception.code, 'command_not_permitted')

    async def test_an_unreachable_panel_raises_unreachable(self):
        forever_bot.CFG['panel']['url'] = 'http://127.0.0.1:9'

        with self.assertRaises(forever_bot.PanelError) as raised:
            await forever_bot.panel_command(2, 'discord say Bob hi')
        self.assertEqual(raised.exception.code, 'unreachable')


class DiscordSayTest(unittest.TestCase):
    def test_a_short_message_is_sent_as_it_is(self):
        self.assertEqual(forever_bot.discord_say_command('Bob', 'hi all'), 'discord say Bob hi all')

    def test_a_long_message_is_cut_to_the_panel_limit_of_255_bytes_without_splitting_a_character(self):
        command = forever_bot.discord_say_command('Bob', 'ä' * 200)

        self.assertEqual(command, 'discord say Bob ' + 'ä' * 119)
        self.assertLessEqual(len(command.encode()), 255)


class DiscordToGameTest(unittest.TestCase):
    @staticmethod
    def message(text, name='Bob'):
        return types.SimpleNamespace(clean_content=text, author=types.SimpleNamespace(display_name=name))

    def test_control_and_direction_characters_are_dropped(self):
        text = 'hi\x00\x07 \u202eevil\u202c \u2066x\u2069\u200f\u061c end\x7f'

        self.assertEqual(forever_bot.discord_to_game(self.message(text)), ('Bob', 'hi evil x end'))

    def test_a_message_of_only_control_characters_sends_nothing(self):
        self.assertIsNone(forever_bot.discord_to_game(self.message('\u202e\x01')))


class RegisterInputTest(unittest.TestCase):
    def test_a_trailing_line_break_is_not_a_valid_email_or_password(self):
        self.assertIsNone(forever_bot.EMAIL_RE.match('new@example.com\n'))
        self.assertIsNone(forever_bot.PASSWORD_RE.match('secret12\n'))

    def test_plain_email_and_password_are_valid(self):
        self.assertIsNotNone(forever_bot.EMAIL_RE.match('new@example.com'))
        self.assertIsNotNone(forever_bot.PASSWORD_RE.match('secret12'))


class RegisterTest(PanelTestCase):
    CREATED = (200, command_run(True, 'Battle.net account created: NEW@EXAMPLE.COM with game account 5#1'))
    DOWN = (502, {'error': 'worldserver_unavailable'})

    async def test_creates_the_account_with_bnetaccount_create(self):
        self.panel.reply('POST', '/api/realms/1/commands', self.CREATED)

        self.assertEqual(await forever_bot.register_account([1, 2], 'new@example.com', 'secret12'), 'created')
        self.assertEqual(self.panel.requests[0]['body'], {'text': 'bnetaccount create new@example.com secret12'})

    async def test_tries_the_next_realm_when_one_is_down(self):
        self.panel.reply('POST', '/api/realms/1/commands', self.DOWN)
        self.panel.reply('POST', '/api/realms/2/commands', self.CREATED)

        self.assertEqual(await forever_bot.register_account([1, 2], 'new@example.com', 'secret12'), 'created')
        self.assertEqual([r['path'] for r in self.panel.requests], ['/api/realms/1/commands', '/api/realms/2/commands'])

    async def test_offline_when_no_realm_answers(self):
        self.panel.reply('POST', '/api/realms/1/commands', self.DOWN)
        self.panel.reply('POST', '/api/realms/2/commands', (409, {'error': 'realm_stopping'}))

        self.assertEqual(await forever_bot.register_account([1, 2], 'new@example.com', 'secret12'), 'offline')

    async def test_offline_when_the_panel_is_down(self):
        forever_bot.CFG['panel']['url'] = 'http://127.0.0.1:9'

        self.assertEqual(await forever_bot.register_account([1], 'new@example.com', 'secret12'), 'offline')

    async def test_a_timeout_does_not_try_the_next_realm(self):
        forever_bot.CFG['panel']['timeout_seconds'] = 0.2
        self.panel.delays[('POST', '/api/realms/1/commands')] = 1
        self.panel.reply('POST', '/api/realms/1/commands', self.CREATED)
        self.panel.reply('POST', '/api/realms/2/commands',
                         (200, command_run(False, 'Account with this name already exist!')))

        self.assertEqual(await forever_bot.register_account([1, 2], 'new@example.com', 'secret12'), 'timeout')
        self.assertEqual([r['path'] for r in self.panel.requests], ['/api/realms/1/commands'])
        self.assertIn('timeout', forever_bot.REGISTER_TEXT)

    async def test_an_existing_account_is_reported(self):
        self.panel.reply('POST', '/api/realms/1/commands', (200, command_run(False, 'Account with this name already exist!')))

        self.assertEqual(await forever_bot.register_account([1], 'old@example.com', 'secret12'), 'exists')

    async def test_a_token_without_the_rights_makes_it_unavailable(self):
        for status, code in ((401, 'not_authenticated'), (403, 'permission_denied'), (403, 'command_not_permitted')):
            with self.subTest(code=code):
                self.panel.reply('POST', '/api/realms/1/commands', (status, {'error': code}))
                self.panel.reply('POST', '/api/realms/2/commands', self.CREATED)

                self.assertEqual(await forever_bot.register_account([1, 2], 'new@example.com', 'secret12'), 'unavailable')

    async def test_an_unexpected_answer_fails(self):
        self.panel.reply('POST', '/api/realms/1/commands', (200, command_run(False, 'Account name is too long')))

        self.assertEqual(await forever_bot.register_account([1], 'new@example.com', 'secret12'), 'failed')

    async def test_without_a_panel_configured_it_is_unavailable(self):
        forever_bot.CFG = {}

        self.assertFalse(forever_bot.panel_configured())
        self.assertEqual(await forever_bot.register_account([1], 'new@example.com', 'secret12'), 'unavailable')
        self.assertEqual(self.panel.requests, [])


if __name__ == '__main__':
    unittest.main()
