"""Config.json, and the lists the dashboard keeps next to it."""
import json

from console import CONFIG_FILE, HOME
from console_test import ConsoleTest, entry

DELETE_GAME = 4  # The menu of a game in the Recent list
SYSTEM_IN_THE_DEFAULT_MENU, SETTINGS, APPEARANCE, THEME, OTHER_THEME = 6, 0, 0, 0, 1
TEXT_SIZE = 2  # In the appearance settings


class SettingsTest(ConsoleTest):
    def test_a_broken_file_is_kept_when_settings_are_saved(self):
        self.console.start([entry("Skins")])
        self.console.install()
        broken = self.console.get(CONFIG_FILE).replace(b'"menu"', b'menu"', 1)
        self.console.put(CONFIG_FILE, broken)
        self.console.restart()
        self.console.ftp.set_pasv(False)
        self.console.screenshot("told")
        self.console.press("A")
        for position in (SYSTEM_IN_THE_DEFAULT_MENU, SETTINGS, APPEARANCE, THEME, OTHER_THEME):
            self.console.choose(position, pause=1)
        self.console.press("START", pause=1)  # Closing the settings saves them
        self.assertEqual(self.console.get(HOME + "/Config.bad"), broken)
        self.assertNotEqual(self.console.config()["theme"], "")

    def test_a_missing_menu_keeps_the_settings(self):
        self.console.start([entry("Skins")], theme="Outrun")
        self.console.install()
        config = self.console.config()
        del config["menu"]
        self.console.write_config(config)
        self.console.restart()
        self.console.screenshot("default menu")
        for position in (SYSTEM_IN_THE_DEFAULT_MENU, SETTINGS, APPEARANCE, TEXT_SIZE):
            self.console.choose(position, pause=1)
        self.console.press("START", pause=1)
        saved = self.console.config()
        self.assertEqual(saved["theme"], "Outrun")
        self.assertEqual(saved["textSize"], "large")
        self.assertEqual(saved["menu"][0]["text"], "Games")

    def test_a_file_edited_meanwhile_isnt_overwritten(self):
        self.console.start([entry("Skins")])
        self.console.install()
        edited = json.dumps({**self.console.config(), "screenSaverSeconds": 77}).encode()
        self.console.put(CONFIG_FILE, edited)
        self.console.choose(0, pause=1)
        self.console.choose(OTHER_THEME, pause=1.5)
        self.console.screenshot("told")
        self.assertEqual(self.console.get(CONFIG_FILE), edited)

    def test_a_deleted_game_leaves_the_recent_list(self):
        games = [{"text": f"Game {letter}", "action": f"E:/Games/{letter}/default.xbe"} for letter in "AB"]
        self.console.start([{"text": "Games", "paths": ["E:/Games"]}])
        self.console.install()
        for letter in "AB":
            self.console.put_files("/E/Games", {f"{letter}/default.xbe": self.console.get(HOME + "/default.xbe")})
        self.console.put(HOME + "/recent.json", json.dumps(games).encode())
        self.console.restart()
        self.console.press("X", pause=1)
        self.console.choose_in_menu(DELETE_GAME)
        self.console.screenshot("question")
        self.console.confirm(pause=2)
        self.assertEqual(self.console.names("/E/Games"), ["B"])
        recent = json.loads(self.console.get(HOME + "/recent.json"))
        self.assertEqual([game["text"] for game in recent], ["Game B"])
