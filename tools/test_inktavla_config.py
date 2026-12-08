#!/usr/bin/env python3
"""Tests for tools/inktavla_config.py without a device (run: python -m
unittest discover -s tools)."""

import contextlib
import io
import pathlib
import tempfile
import unittest
import zlib
from unittest import mock

import inktavla_config


class FakeLink:
    """Answers each CONFIG GET with the next prepared reply."""

    def __init__(self, replies):
        self.replies = list(replies)
        self.pending = b""
        self.requests = 0

    def write(self, data):
        if b"CONFIG GET" in data:
            self.requests += 1
            self.pending += self.replies.pop(0) if self.replies else b""

    def flush(self):
        pass

    def read(self, count=1):
        data, self.pending = self.pending[:count], self.pending[count:]
        return data

    def reset_input_buffer(self):
        self.pending = b""


def reply(data, sent=None):
    """DATA line with the checksum of data, followed by sent (default data)."""
    body = data if sent is None else sent
    return (b"INKTAVLA DATA %d %08x\n" % (len(data), zlib.crc32(data))
            + body + b"\nINKTAVLA OK\n")


CONFIG = b'{\n  "language": "en"\n}\n'
# A log line of the device in the middle of the transfer.
DAMAGED = reply(CONFIG, CONFIG[:5] + b"INFO  mvg  works\n" + CONFIG[5:])


def run_get(link, path=None):
    out = io.StringIO()
    with contextlib.redirect_stdout(out), mock.patch.object(inktavla_config.time, "sleep"):
        code = inktavla_config.command_get(link, path)
    return code, out.getvalue()


class GetTest(unittest.TestCase):
    def test_saves_the_file(self):
        with tempfile.TemporaryDirectory() as folder:
            path = pathlib.Path(folder) / "backup.json"
            code, _ = run_get(FakeLink([reply(CONFIG)]), str(path))
            self.assertEqual(0, code)
            self.assertEqual(CONFIG, path.read_bytes())

    def test_asks_again_after_a_damaged_transfer(self):
        link = FakeLink([DAMAGED, reply(CONFIG)])
        code, out = run_get(link)
        self.assertEqual(0, code)
        self.assertEqual(2, link.requests)
        self.assertIn("asking again", out)
        self.assertIn('"language": "en"', out)

    def test_gives_up_after_three_damaged_transfers(self):
        link = FakeLink([DAMAGED] * 4)
        code, out = run_get(link)
        self.assertEqual(1, code)
        self.assertEqual(inktavla_config.GET_ATTEMPTS, link.requests)
        self.assertIn("please try again", out)

    def test_an_error_is_not_repeated(self):
        link = FakeLink([b"INKTAVLA ERR no configuration file\n"])
        code, out = run_get(link)
        self.assertEqual(1, code)
        self.assertEqual(1, link.requests)
        self.assertIn("no configuration file", out)


class SecretLink:
    """Records what is sent and answers OK."""

    def __init__(self):
        self.sent = b""
        self.pending = b""

    def write(self, data):
        self.sent += data
        self.pending += b"INKTAVLA OK\n"

    def flush(self):
        pass

    def read(self, count=1):
        data, self.pending = self.pending[:count], self.pending[count:]
        return data

    def reset_input_buffer(self):
        self.pending = b""


class SecretTest(unittest.TestCase):
    def test_tomtom_key_is_sent_with_its_checksum(self):
        link = SecretLink()
        with contextlib.redirect_stdout(io.StringIO()):
            self.assertEqual(0, inktavla_config.command_secret(link, "tomtom_key", False, "abc"))
        self.assertIn(b"SECRET SET tomtom_key 3 %08x\nabc" % zlib.crc32(b"abc"), link.sent)

    def test_clear(self):
        link = SecretLink()
        with contextlib.redirect_stdout(io.StringIO()):
            inktavla_config.command_secret(link, "tomtom_key", True, None)
        self.assertIn(b"SECRET CLEAR tomtom_key\n", link.sent)

    def test_key_is_checked_before_sending(self):
        with mock.patch.object(inktavla_config.getpass, "getpass", return_value="a b"), \
                contextlib.redirect_stdout(io.StringIO()):
            self.assertIsNone(inktavla_config.read_secret("tomtom_key"))
        with mock.patch.object(inktavla_config.getpass, "getpass", return_value=" k3y "), \
                contextlib.redirect_stdout(io.StringIO()):
            self.assertEqual("k3y", inktavla_config.read_secret("tomtom_key"))

    def test_calendar_address_must_be_https(self):
        for value, expected in (("http://example.invalid/a.ics", None),
                                ("webcal://example.invalid/a.ics", "webcal://example.invalid/a.ics")):
            out = io.StringIO()
            with mock.patch.object(inktavla_config.getpass, "getpass", return_value=value), \
                    contextlib.redirect_stdout(out):
                self.assertEqual(expected, inktavla_config.read_secret("calendar_url"))
            self.assertNotIn(value, out.getvalue())

    def test_a_wifi_password_may_contain_spaces(self):
        with mock.patch.object(inktavla_config.getpass, "getpass", return_value=" two words "), \
                contextlib.redirect_stdout(io.StringIO()):
            self.assertEqual(" two words ", inktavla_config.read_secret("wifi_qr_pass"))

    def test_each_secret_has_its_command(self):
        for name in inktavla_config.SECRETS:
            link = SecretLink()
            link.close = lambda: None
            with mock.patch.object(inktavla_config, "open_port", return_value=link), \
                    contextlib.redirect_stdout(io.StringIO()):
                inktavla_config.main([name.replace("_", "-"), "--clear", "--port", "x"])
            self.assertIn(f"SECRET CLEAR {name}\n".encode(), link.sent)


if __name__ == "__main__":
    unittest.main()
