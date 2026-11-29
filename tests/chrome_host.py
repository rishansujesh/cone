import importlib.util
import json
from pathlib import Path
import tempfile
import unittest

spec = importlib.util.spec_from_file_location(
    "chrome_host", Path(__file__).resolve().parents[1] / "scripts/chrome-host.py")
host = importlib.util.module_from_spec(spec)
spec.loader.exec_module(host)


class ChromeHostTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.path = Path(self.tmp.name)
        self.token = "a" * 32

    def approve(self, action, **values):
        (self.path / f"{self.token}.request").write_text(
            json.dumps({"action": action, "expires": 200, **values}))

    def call(self, mode, url="https://chatgpt.com/", now=100, **data):
        return host.handle({"token": self.token, "mode": mode, "url": url, "tabId": 17, **data}, self.path, now)

    def test_chat_claim_is_exact_single_use_and_cancelable(self):
        prompt = "Make a study plan. Preserve A+B & everything."
        self.approve("chat_submit", prompt=prompt)
        self.assertNotIn("prompt", self.call("peek"))
        with self.assertRaises(ValueError):
            self.call("claim", "https://chatgpt.com/c/existing")
        self.assertEqual(prompt, self.call("claim")["prompt"])
        with self.assertRaises(FileNotFoundError):
            self.call("claim")
        self.assertTrue(self.call("authorize", action="chat_submit")["ok"])
        with self.assertRaises(ValueError):
            self.call("authorize", action="chat_submit", tabId=18)
        with self.assertRaises(ValueError):
            self.call("authorize", "https://chatgpt.com/c/existing", action="chat_submit")
        (self.path / f"{self.token}.claim").unlink()
        with self.assertRaises(FileNotFoundError):
            self.call("authorize", action="chat_submit")

    def test_linkedin_profile_and_completion(self):
        self.approve("linkedin_about", profile="/in/owner/")
        with self.assertRaises(ValueError):
            self.call("claim", "https://www.linkedin.com/in/other/")
        with self.assertRaises(ValueError):
            self.call("claim", "https://www.linkedin.com/in/owner/", now=300)
        self.assertTrue(self.call("claim", "https://www.linkedin.com/in/owner/")["ok"])
        self.assertTrue(self.call("report", "https://www.linkedin.com/in/owner/", action="linkedin_about",
                                  status="completed", detail="Editor open")["ok"])
        self.assertEqual(json.loads((self.path / f"{self.token}.result").read_text())["detail"], "Editor open")

    def test_site_and_token_validation(self):
        self.approve("chat_fill", prompt="hello")
        with self.assertRaises(ValueError):
            self.call("claim", "https://chatgpt.com.example.com/")
        with self.assertRaises(ValueError):
            self.call("claim", "https://www.linkedin.com/in/example/")
        with self.assertRaises(ValueError):
            host.handle({"token": "../config"}, self.path, 100)


if __name__ == "__main__":
    unittest.main()
