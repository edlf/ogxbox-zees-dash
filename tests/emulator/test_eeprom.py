"""The EEPROM menu. Each console has its own copy of the EEPROM, see emulator.py."""
import time

from console import HOME
from console_test import ConsoleTest, entry

EEPROM = 7  # In the settings
IDENTITY, REGION, TV, BACKUP = 0, 1, 2, 6
SERIAL_NUMBER, GAME_REGION = 0, 4
DVD_REGION = 0
TV_STANDARD = 0
BACK_UP, RESTORE, RESET = 0, 1, 2
BACKUPS = HOME + "/EEPROM"
FOLDER_FOR_DISCS = "/E/ZeesDash"
ENCRYPTED_PART = slice(0, 0x30)
SERIAL_NUMBER_TEXT = slice(0x34, 0x40)
DVD_REGION_NUMBER = 0xBC
LANGUAGE_NUMBER = 0x90
SETTINGS_END = 0xC0  # What is after them isn't restored
PICTURE_QUESTION_SECONDS = 15


class EepromMenuTest(ConsoleTest):
    def _open_menu(self, group):
        self.console.choose(0)
        self.console.choose(EEPROM)
        self.console.choose(group, pause=1)

    def _close_menus(self):
        self.console.press("START", pause=1)


class EepromTest(EepromMenuTest):
    def setUp(self):
        super().setUp()
        self.console.start([entry("Settings")])
        self.console.install()
        self.original = self.console.eeprom()

    def test_a_changed_region_survives_a_restart(self):
        self._open_menu(IDENTITY)
        self.console.choose(GAME_REGION)
        self.console.screenshot("changed")
        self._close_menus()
        self.console.screenshot("question")
        self.console.confirm(pause=3)
        changed = self.console.eeprom()
        self.console.screenshot("saved")
        self.assertNotEqual(changed[ENCRYPTED_PART], self.original[ENCRYPTED_PART])
        self.assertEqual(changed[ENCRYPTED_PART.stop:], self.original[ENCRYPTED_PART.stop:])
        self.assertEqual(self._backups(), [self.original])
        self.console.confirm()
        self.console.wait_for_restart()
        self._open_menu(IDENTITY)
        self.console.screenshot("after the restart")
        self.assertEqual(self.console.eeprom(), changed)

    def test_a_typed_serial_number_is_saved(self):
        self._open_menu(IDENTITY)
        self.console.choose(SERIAL_NUMBER)
        self.console.press("X", "UP", "A")  # Deletes the last digit and types a 1
        self.console.screenshot("typed")
        self.console.press("START", pause=1)
        self._close_menus()
        self.console.confirm(pause=3)
        changed = self.console.eeprom()
        self.assertEqual(changed[SERIAL_NUMBER_TEXT], self.original[SERIAL_NUMBER_TEXT][:-1] + b"1")
        self.assertEqual(changed[ENCRYPTED_PART], self.original[ENCRYPTED_PART])
        self.console.confirm()
        self.console.wait_for_restart()
        self.assertEqual(self.console.eeprom(), changed)

    def test_a_backup_brings_everything_back(self):
        self._open_menu(BACKUP)
        self.console.choose(BACK_UP, pause=2)
        self.console.screenshot("backed up")
        self.console.press("A")
        self._close_menus()
        self._open_menu(REGION)
        self.console.choose(DVD_REGION, pause=1)
        self.assertNotEqual(self.console.eeprom()[DVD_REGION_NUMBER], self.original[DVD_REGION_NUMBER])
        self._close_menus()
        self._open_menu(BACKUP)
        self.console.choose(RESTORE)
        self.console.screenshot("backups")
        self.console.choose(1)
        self.console.screenshot("question")
        self.console.confirm()
        self.console.wait_for_restart()
        self.assertEqual(self.console.eeprom()[:SETTINGS_END], self.original[:SETTINGS_END])

    def test_a_reset_keeps_the_identity(self):
        self._open_menu(BACKUP)
        self.console.choose(RESET)
        self.console.screenshot("question")
        self.console.confirm()
        self.console.wait_for_restart()
        reset = self.console.eeprom()
        self._open_menu(REGION)
        self.console.screenshot("after the reset")
        self.assertEqual(reset[:ENCRYPTED_PART.stop], self.original[ENCRYPTED_PART])
        self.assertEqual(reset[SERIAL_NUMBER_TEXT], self.original[SERIAL_NUMBER_TEXT])
        self.assertEqual(reset[LANGUAGE_NUMBER], 0)
        self.assertEqual(self._backups(), [self.original])

    def test_a_damaged_backup_isnt_restored(self):
        damaged = bytearray(self.original)
        damaged[0x20] ^= 1
        self.console.put_files(BACKUPS, {"damaged.bin": bytes(damaged)})
        self._open_menu(BACKUP)
        self.console.choose(RESTORE)
        self.console.choose(1)
        self.console.screenshot("refused")
        self.console.press("A")
        self._close_menus()
        self.assertEqual(self.console.eeprom(), self.original)

    def _backups(self):
        return list(self.console.files(BACKUPS).values())


class EepromFromDiscTest(EepromMenuTest):
    """The dashboard's own folder can't be written to there."""

    def setUp(self):
        super().setUp()
        self.console.start([entry("Settings")])
        self.original = self.console.eeprom()

    def test_a_backup_brings_everything_back(self):
        self._open_menu(BACKUP)
        self.console.choose(BACK_UP, pause=2)
        self.console.screenshot("backed up")
        self.console.press("A")
        self._close_menus()
        self.assertEqual(list(self.console.files(FOLDER_FOR_DISCS + "/EEPROM").values()), [self.original])
        self._open_menu(REGION)
        self.console.choose(DVD_REGION, pause=1)
        self.assertNotEqual(self.console.eeprom()[DVD_REGION_NUMBER], self.original[DVD_REGION_NUMBER])
        self._close_menus()
        self._open_menu(BACKUP)
        self.console.choose(RESTORE)
        self.console.choose(1)
        self.console.screenshot("question")
        self.console.confirm()
        self.console.wait_for_restart()
        self.assertEqual(self.console.eeprom()[:SETTINGS_END], self.original[:SETTINGS_END])

    def test_the_old_tv_standard_comes_back_without_an_answer(self):
        self._open_menu(TV)
        self.console.choose(TV_STANDARD)
        self._close_menus()
        self.console.screenshot("question")
        self.console.confirm()
        self.console.wait_for_restart()
        self.console.screenshot("after the restart")
        self.assertNotEqual(self.console.eeprom(), self.original)
        self.assertEqual(self.console.names(FOLDER_FOR_DISCS), ["OldVideo.json"])
        time.sleep(PICTURE_QUESTION_SECONDS)
        self.console.wait_for_restart()
        self.assertEqual(self.console.eeprom(), self.original)
        self.assertEqual(self.console.names(FOLDER_FOR_DISCS), [])
