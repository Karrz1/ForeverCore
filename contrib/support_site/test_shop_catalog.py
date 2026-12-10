import http.client
import threading
import unittest
from contextlib import ExitStack
from unittest.mock import patch

import pymysql
import support_server as site


class ShopCatalogTest(unittest.TestCase):
    def setUp(self):
        fixtures = ExitStack()
        self.addCleanup(fixtures.close)
        fixtures.enter_context(patch.object(site, 'CFG', {'db': {'auth': 'auth', 'world': 'world'}}))
        fixtures.enter_context(patch.object(site, 'log'))
        fixtures.enter_context(patch.object(site, 'realm_name', return_value='Test Realm'))
        fixtures.enter_context(patch.object(site, 'get_session', return_value={
            'account': 17, 'bnet': 45, 'realm': 70, 'char': 0, 'staff': False, 'csrf': 'test-only',
        }))
        self.query = fixtures.enter_context(patch.object(site, 'query', side_effect=self.shop_query))
        server = site.ThreadingHTTPServer(('127.0.0.1', 0), site.Handler)
        self.port = server.server_port
        self.addCleanup(server.server_close)
        threading.Thread(target=server.serve_forever, kwargs={'poll_interval': .01}, daemon=True).start()
        self.addCleanup(server.shutdown)

    def shop_query(self, db, sql, args=()):
        if 'FROM support_tickets' in sql:
            return [{'n': 0}]
        if 'FROM shop_product p' in sql:
            self.assertEqual(db, 'world')
            self.assertIn('p.Enabled = 1', sql)
            return [
                {'ID': 10, 'Name': 'Hearthstone', 'Description': 'A <spare> stone', 'GroupID': 2, 'GroupName': 'Items', 'Price': 20, 'NormalPrice': 30},
                {'ID': 13, 'Name': 'Name Change', 'Description': 'Service', 'GroupID': 3, 'GroupName': 'Services', 'Price': 30, 'NormalPrice': 0},
            ]
        if 'FROM shop_purchase_log' in sql:
            self.assertEqual(db, 'auth')
            self.assertIn('ORDER BY ID DESC LIMIT 20', sql)
            self.assertEqual(args, (17,))
            return [
                {'ProductID': 10, 'Price': 12, 'purchased': 1700000000},
                {'ProductID': 11, 'Price': 7, 'purchased': 1699999999},
                {'ProductID': site.GOLD_MARKET_PRODUCT_BASE + 12, 'Price': 5, 'purchased': 1699999998},
            ]
        if 'FROM shop_product WHERE' in sql:
            self.assertEqual(db, 'world')
            self.assertEqual(args, (10, 11, site.GOLD_MARKET_PRODUCT_BASE + 12))
            return [{'ID': 10, 'Name': 'Hearthstone'}]
        raise AssertionError('Unexpected query: %s' % sql)

    def request(self, path='/shop/catalog', authenticated=True, method='GET'):
        conn = http.client.HTTPConnection('127.0.0.1', self.port, timeout=3)
        try:
            conn.request(method, path, headers={'Cookie': 'fsid=test'} if authenticated else {})
            response = conn.getresponse()
            return response.status, response.read().decode('utf-8'), dict(response.getheaders())
        finally:
            conn.close()

    def test_signed_out_visitors_cannot_read_the_catalog_or_history(self):
        status, content, _ = self.request(authenticated=False)
        self.assertEqual(status, 403)
        self.assertNotIn('Recent purchases', content)
        self.query.assert_not_called()

    def test_prices_and_receipts_use_the_correct_sources(self):
        status, content, headers = self.request('/shop/catalog?account=99')
        self.assertEqual(status, 200)
        self.assertEqual(headers['Cache-Control'], 'no-store')
        self.assertIn('20 <span class="muted"><s>30</s>', content)
        self.assertIn('A &lt;spare&gt; stone', content)
        self.assertIn('Hearthstone</td><td class="num">12', content)
        self.assertIn('Product #11', content)
        self.assertIn('Gold Market purchase', content)
        self.assertNotIn('<s>0</s>', content)

    def test_category_and_name_filters_can_be_combined(self):
        status, content, _ = self.request('/shop/catalog?group=3&q=NAME')
        self.assertEqual(status, 200)
        self.assertIn('<option value="3" selected>Services</option>', content)
        self.assertIn('<b>Name Change</b>', content)
        self.assertNotIn('<b>Hearthstone</b>', content)
        self.assertIn('Hearthstone</td><td class="num">12', content)
        self.assertIn('No products match these filters.', self.request('/shop/catalog?group=3&q=stone')[1])

    def test_database_failures_keep_the_other_panel_available(self):
        def partial_query(db, sql, args=()):
            if db == 'world':
                raise pymysql.OperationalError(2003, 'fixture table unavailable')
            return self.shop_query(db, sql, args)

        self.query.side_effect = partial_query
        status, content, _ = self.request()
        self.assertEqual(status, 200)
        self.assertIn('The shop catalog is temporarily unavailable.', content)
        self.assertIn('Product #10</td><td class="num">12', content)
        self.assertNotIn('fixture table unavailable', content)

        def history_unavailable(db, sql, args=()):
            if 'FROM shop_purchase_log' in sql:
                raise pymysql.OperationalError(1146, 'fixture table unavailable')
            return self.shop_query(db, sql, args)

        self.query.side_effect = history_unavailable
        status, content, _ = self.request()
        self.assertEqual(status, 200)
        self.assertIn('<b>Hearthstone</b>', content)
        self.assertIn('Purchase history is temporarily unavailable.', content)

    def test_catalog_route_rejects_posts_without_trusting_input(self):
        status, _, _ = self.request(method='POST')
        self.assertEqual(status, 400)
        self.assertTrue(all('shop_' not in args[1] for args, _ in self.query.call_args_list))


if __name__ == '__main__':
    unittest.main()
