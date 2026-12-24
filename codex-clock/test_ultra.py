import unittest
from unittest.mock import patch
import ultra


class AlbumTest(unittest.TestCase):
    def test_watch(self):
        def sample(n):
            return {"h5": {"pct": n}, "d7": {"pct": 50}}

        readings = [sample(1), sample(1), OSError(), sample(2), sample(2), sample(3), KeyboardInterrupt()]
        with patch("ultra.read_limits", side_effect=readings), patch("ultra.time.sleep"), patch("ultra.render"), patch("ultra.display", side_effect=[None, OSError(), None, None]) as display, patch("builtins.print"):
            with self.assertRaises(KeyboardInterrupt):
                ultra.monitor("mock", True)
            self.assertEqual([c.args[2] for c in display.call_args_list], [0, 1, 1, 0])

    def test_wrong_model(self):
        with patch("ultra.send", return_value=b"{}") as send:
            with self.assertRaises(ValueError):
                ultra.display("mock", b"", 0)
            send.assert_called_once_with("mock", "/v.json")
