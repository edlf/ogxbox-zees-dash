"""The dashboard's FTP server."""
import ftplib
import hashlib
import os

from console_test import ConsoleTest, entry

LONG_NAME = "Café, a long name that goes on and on and on.iso"
CHANGED_NAME = "Cafe_ a long name that goes on an~5434.iso"


class FtpServerTest(ConsoleTest):
    def test_files_arrive_and_come_back_whole(self):
        content = os.urandom(5_000_000)
        self.console.start([entry("FileManager")])
        self.console.put("/E/a.bin", content)
        self.assertTrue(self.console.get("/E/a.bin") == content)
        self.assertEqual(self.console.ftp.size("/E/a.bin"), len(content))
        self.assertIn(hashlib.md5(content).hexdigest(), self.console.ftp.sendcmd("SITE MD5 /E/a.bin").lower())

        self.console.ftp.rename("/E/a.bin", "/E/b.bin")
        self.console.ftp.delete("/E/b.bin")
        self.assertFalse({"a.bin", "b.bin"} & set(self.console.names("/E")))

    def test_names_the_hard_disk_cant_store_are_changed(self):
        self.console.start([entry("FileManager")])
        for encoding in ("utf-8", "latin-1"):
            self.console.ftp.encoding = encoding
            self.console.put(f"/E/{LONG_NAME}", encoding.encode())
            self.assertEqual(self.console.get(f"/E/{CHANGED_NAME}"), encoding.encode())

    def test_four_users_fit(self):
        self.console.start([entry("FileManager")])
        others = [self.console.connect() for _ in range(3)]
        for other in others:
            self.assertEqual(other.pwd(), "/")
            other.quit()

    def test_a_wrong_password_is_refused(self):
        self.console.start([entry("FileManager")])
        with self.assertRaises(ftplib.error_perm):
            self.console.connect("xbox", "wrong")

    def test_anonymous_users_cant_log_in(self):
        self.console.start([entry("FileManager")])
        self.console.install()
        config = self.console.config()
        config["ftp"]["anonymous"] = True  # Older versions had this setting
        self.console.write_config(config)
        self.console.restart()
        with self.assertRaises(ftplib.error_perm):
            self.console.connect("anonymous", "me")

