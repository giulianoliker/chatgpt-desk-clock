import json
import tempfile
import unittest
from pathlib import Path
from clock import Watcher, display_limits


class TestClock(unittest.TestCase):
    def test_stream(self):
        with tempfile.TemporaryDirectory(dir=".") as directory:
            root = Path(directory)
            file = root / "2000/01/01/rollout-demo.jsonl"
            file.parent.mkdir(parents=True)
            start = b'{"type":"event_msg","payload":{"type":"task_started"}}\n'
            file.write_bytes(start)
            watcher = Watcher()
            self.assertEqual(list(watcher.poll(root, True)), [])
            with file.open("ab") as stream:
                stream.write(start + b'{"type":"response_item",')
            self.assertEqual(list(watcher.poll(root))[0][1]["event"], "UserPromptSubmit")
            with file.open("ab") as stream:
                stream.write(b'"payload":{"type":"function_call","name":"exec_command","arguments":"PRIVATE"}}\n')
                stream.write(b'{"type":"event_msg","payload":{"type":"task_complete"}}\n')
            events = list(watcher.poll(root))
            self.assertEqual([body["event"] for _, body in events], ["PreToolUse", "Stop"])
            self.assertNotIn("PRIVATE", json.dumps(events))
            self.assertFalse(list(watcher.poll(root)))


    def test_chatgpt_remaining(self):
        limits = {"h5": {"pct": 25}, "d7": {"pct": 50}}
        label = display_limits(limits, "sample")
        self.assertIn("75% remaining", label)
        self.assertIn("50% remaining", label)
        self.assertEqual(limits["h5"]["pct"], 25)

    def test_account(self):
        from usage import gauges
        snapshot = {"primary": dict(windowDurationMins=300, usedPercent=25, resetsAt=4102444800),
                    "secondary": dict(windowDurationMins=10080, usedPercent=50, resetsAt=4102444800)}
        data = gauges({"rateLimitsByLimitId": {"codex": snapshot}})
        self.assertIn("75% remaining", display_limits(data, "test"))
        self.assertIn("50% remaining", display_limits(data, "test"))
        snapshot["primary"]["resetsAt"] = 1
        with self.assertRaises(ValueError):
            gauges({"rateLimits": snapshot})

    def test_lan_only(self):
        import argparse
        from clock import lan_address
        with self.assertRaises(argparse.ArgumentTypeError):
            lan_address("203.0.113.1")
        self.assertEqual(lan_address("10.0.0.1"), "10.0.0.1")

    def test_preview_skips_logs_and_clock(self):
        from unittest.mock import patch
        import clock
        sample = {"h5": {"pct": 25}, "d7": {"pct": 50}}
        with patch("sys.argv", ["clock.py", "--once"]), patch("clock.read_limits", return_value=sample), patch("clock.Watcher") as logs, patch("clock.request") as http, patch("builtins.print"):
            clock.main()
            logs.assert_not_called()
            http.assert_not_called()

    def test_delivery(self):
        from unittest.mock import patch
        import clock
        import argparse
        sample = {"h5": {"pct": 25}, "d7": {"pct": 50}}
        args = argparse.Namespace(live=True, host="10.0.0.1", activity=False)
        with patch("clock.pair", return_value="mock"), patch("clock.read_limits", return_value=sample), patch("clock.request", side_effect=KeyboardInterrupt) as send, patch("builtins.print"):
            with self.assertRaises(KeyboardInterrupt):
                clock.monitor(args)
            send.assert_called_once_with(args.host, "/api/limits", sample, "mock")
