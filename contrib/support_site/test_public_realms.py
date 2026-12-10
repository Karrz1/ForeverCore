import http.client
import threading
import unittest
from contextlib import ExitStack
from unittest.mock import patch

import pymysql
import support_server as site


class PublicRealmsTest(unittest.TestCase):
    def setUp(self):
        self.settings = {'ids': [70, 71, 72, 70, 99], 'join_url': '/guide', 'discord_url': 'https://discord.gg/example'}
        self.config = {
            'db': {'auth': 'auth'},
            'realms': {str(i): {'characters': 'characters_%d' % i} for i in (70, 71, 72, 73)},
            'public_realms': self.settings,
        }
        fixtures = ExitStack()
        self.addCleanup(fixtures.close)
        fixtures.enter_context(patch.object(site, 'CFG', self.config))
        fixtures.enter_context(patch.object(site, 'PUBLIC_REALM_CACHE', ((), 0, {})))
        fixtures.enter_context(patch.object(site, 'log'))
        self.query = fixtures.enter_context(patch.object(site, 'query', return_value=[
            {'id': 70, 'name': 'Azeroth <Classic>', 'flag': 0},
            {'id': 71, 'name': 'Hardcore', 'flag': 3},
            {'id': 73, 'name': 'Staff realm', 'flag': 0},
        ]))
        server = site.ThreadingHTTPServer(('127.0.0.1', 0), site.Handler)
        self.port = server.server_port
        self.addCleanup(server.server_close)
        threading.Thread(target=server.serve_forever, kwargs={'poll_interval': .01}, daemon=True).start()
        self.addCleanup(server.shutdown)

    def request(self, path, method='GET', headers=None):
        conn = http.client.HTTPConnection('127.0.0.1', self.port, timeout=3)
        try:
            conn.request(method, path, headers=headers or {})
            response = conn.getresponse()
            return response.status, response.read().decode('utf-8'), dict(response.getheaders())
        finally:
            conn.close()

    def test_public_page_is_opt_in(self):
        del self.config['public_realms']
        self.config['server_name'] = 'Forever <Classic>'
        self.assertEqual(self.request('/realms')[0], 404)
        status, content, _ = self.request('/armory')
        self.assertEqual(status, 200)
        self.assertIn('Look up any character on Forever &lt;Classic&gt;', content)
        self.assertNotIn('Forever <Classic>', content)
        self.assertNotIn('href="/realms"', content)
        self.assertEqual(self.request('/account')[0], 403)
        self.query.assert_not_called()

    def test_cards_publish_only_selected_realms_and_cache_the_lookup(self):
        status, content, headers = self.request('/realms?realm=73')
        self.assertEqual(status, 200)
        self.assertEqual(headers['Cache-Control'], 'no-store')
        self.assertIn('Azeroth &lt;Classic&gt;', content)
        self.assertIn('Hardcore', content)
        self.assertIn('>Online<', content)
        self.assertIn('>Offline<', content)
        self.assertIn('Realm 72', content)
        self.assertIn('>Status unknown<', content)
        self.assertIn('No successful check yet', content)
        self.assertIn('href="/armory?realm=70"', content)
        self.assertIn('href="/guide"', content)
        self.assertIn('href="https://discord.gg/example"', content)
        self.assertNotIn('Staff realm', content)
        self.assertNotIn('realm=73', content)
        self.assertNotIn('Realm 99', content)
        self.assertEqual(self.request('/realms')[1], content)
        self.query.assert_called_once_with('auth', 'SELECT id, name, flag FROM realmlist WHERE id IN (%s, %s, %s)', (70, 71, 72))

    def test_failed_refresh_keeps_the_last_successful_check_and_shows_unknown(self):
        with patch.object(site, 'PUBLIC_REALM_REFRESH_SECONDS', 0), patch.object(site.time, 'time', return_value=1700000000):
            self.assertIn('Last verified 2023-11-14 22:13 UTC', self.request('/realms')[1])
        self.query.side_effect = pymysql.OperationalError(2003, 'test database unavailable')
        with patch.object(site, 'get_session', return_value={'bnet': 1}):
            status, content, _ = self.request('/realms', headers={'Cookie': 'fsid=test'})
        self.assertEqual(status, 200)
        self.assertEqual(content.count('>Status unknown<'), 3)
        self.assertNotIn('>Online<', content)
        self.assertIn('Azeroth &lt;Classic&gt;', content)
        self.assertIn('Last verified 2023-11-14 22:13 UTC', content)
        self.assertNotIn('test database unavailable', content)

    def test_invalid_community_links_and_writes_are_rejected(self):
        self.settings.update(join_url='javascript:alert(1)', discord_url='//example.test/discord')
        status, _, headers = self.request('/realms', method='POST')
        self.assertEqual(status, 405)
        self.assertEqual(headers['Allow'], 'GET')
        self.query.assert_not_called()
        self.assertNotIn('aria-label="Community links"', self.request('/realms')[1])

    def test_realm_armory_search_preserves_and_applies_the_scope(self):
        self.query.return_value = []
        status, content, _ = self.request('/armory?realm=70&q=Example')
        self.assertEqual(status, 200)
        self.assertIn('type="hidden" name="realm" value="70"', content)
        searched = [args[0] for args, _ in self.query.call_args_list if 'FROM characters' in args[1]]
        self.assertEqual(searched, ['characters_70'])
        self.assertEqual(self.request('/armory?realm=999')[0], 404)


if __name__ == '__main__':
    unittest.main()
