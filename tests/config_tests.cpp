#include "dash_config.h"
#include "default_config.h"
#include "game_folders.h"
#include "menu_action.h"
#include <gtest/gtest.h>

static DashConfig parse(const std::string &text)
{
    DashConfig config;
    ParseError error;
    EXPECT_TRUE(config.Parse(text, error)) << error.line << ": " << error.message;
    return config;
}

static const char SAMPLE[] = R"({
  "startupPassword": "open", "startupPasswordTries": 5, "mine": [1.50, null],
  "ftp": {"enabled": false, "user": "me", "port": 2100, "extra": "kept"},
  "autoLaunchGames": true, "driveG": false,
  "clock": {"sync": false, "server": "1.2.3.4"},
  "menu": [
    {"text": "Reboot", "action": "Restart"},
    {"text": "Games", "paths": ["E:/Games/"], "items": [{"text": "beta", "action": "E:\\b.xbe"}, {"text": "Alpha", "action": "E:\\a.xbe"}]},
    {"text": "Wipe", "batch": true, "password": "x", "items": [{"text": "Sure?", "action": "AskUser", "arg1": "T"}, {"text": "Del", "action": "Delete", "arg1": "E:\\z"}]},
    {"text": "Last", "action": "E:\\c.xbe"}
  ]
})";

TEST(Config, ReadsTheMenuAndTheSettings)
{
    const DashConfig config = parse(SAMPLE);
    const std::vector<MenuEntry> &menu = config.Menu().entries;
    ASSERT_EQ(4u, menu.size());
    EXPECT_EQ("Reboot", menu[0].text); // The root keeps its order

    ASSERT_EQ(1u, menu[1].game_folders.size());
    EXPECT_EQ("E:\\Games", menu[1].game_folders[0]);
    ASSERT_EQ(2u, menu[1].entries.size());
    EXPECT_EQ("Alpha", menu[1].entries[0].text); // Lists are sorted

    EXPECT_TRUE(menu[2].batch);
    EXPECT_EQ("x", menu[2].password);
    ASSERT_EQ(2u, menu[2].entries.size());
    EXPECT_EQ("AskUser", menu[2].entries[0].action); // Batches aren't
    EXPECT_EQ("E:\\z", menu[2].entries[1].first_argument);
    EXPECT_EQ("E:\\c.xbe", menu[3].action);

    EXPECT_FALSE(config.Ftp().enabled);
    EXPECT_EQ("me", config.Ftp().user);
    EXPECT_EQ("xbox", config.Ftp().password);
    EXPECT_EQ(2100, config.Ftp().port);
    EXPECT_TRUE(config.Preferences().discs.kinds[DISC_GAME].auto_start);
    EXPECT_TRUE(config.Preferences().drive_f);
    EXPECT_FALSE(config.Preferences().drive_g);
    EXPECT_FALSE(config.Preferences().sync_clock);
    EXPECT_EQ("1.2.3.4", config.Preferences().time_server);
    EXPECT_EQ(123, config.Preferences().time_port);
    EXPECT_EQ("open", config.Lock().password);
    EXPECT_EQ(5, config.Lock().max_tries);
}

TEST(Config, SavingKeepsWhatItDoesntKnow)
{
    DashConfig config = parse(SAMPLE);
    FtpSettings ftp = config.Ftp();
    ftp.enabled = true;
    ftp.password = "a\\b\"\xE9";
    ftp.fixes_names = false;
    ftp.is_discoverable = true;
    ftp.allow_boost = false;
    config.SetFtp(ftp);
    DashPreferences preferences = config.Preferences();
    preferences.theme = "Night";
    preferences.saver.seconds = 60;
    preferences.previews = PREVIEWS_SILENT;
    preferences.sync_clock = true;
    preferences.time_server = "time.example";
    preferences.time_port = 1123;
    preferences.discs.kinds[DISC_VIDEO].auto_start = true;
    preferences.shutdown_minutes = 30;
    preferences.shows_fahrenheit = true;
    preferences.light.normal = LED_ORANGE;
    const ScreenPlacement placement = {-12, 7, 95, 90};
    preferences.screen = placement;
    preferences.volume.music = 40;
    preferences.music.at_start = START_MUSIC_SOUNDTRACKS;
    preferences.volume.menu = 0;
    preferences.shortcuts[SHORTCUT_BLACK] = "E:\\Apps\\x.xbe";
    config.SetPreferences(preferences);

    const std::string saved = config.Format();
    EXPECT_NE(std::string::npos, saved.find("\"mine\": [1.50, null]"));
    EXPECT_NE(std::string::npos, saved.find("\"extra\": \"kept\""));

    const DashConfig again = parse(saved);
    EXPECT_TRUE(again.Ftp() == ftp);
    EXPECT_TRUE(again.Preferences() == preferences);
    EXPECT_EQ(config.Menu().entries.size(), again.Menu().entries.size());
    EXPECT_EQ("open", again.Lock().password);
    EXPECT_EQ(saved, again.Format());
}

TEST(Config, TheDefaultsAreWrittenAsTheyAre)
{
    std::string expected = DEFAULT_CONFIG;
    for (size_t i = expected.find('\n'); i != std::string::npos; i = expected.find('\n', i + 2))
    {
        expected.insert(i, "\r");
    }
    const DashConfig config;
    EXPECT_EQ(expected, config.Format());
    EXPECT_EQ(8u, config.Menu().entries.size());
    EXPECT_EQ("G:\\Games", config.Menu().entries[0].game_folders[2]);
}

TEST(Config, MissingSettingsAreTheDefaults)
{
    const DashConfig defaults;
    const DashConfig config = parse("{\"menu\": []}");
    EXPECT_EQ(4, defaults.Ftp().max_users);
    EXPECT_EQ(4, config.Ftp().max_users);
    EXPECT_FALSE(defaults.Preferences().discs.kinds[DISC_GAME].auto_start);
    EXPECT_FALSE(config.Preferences().discs.kinds[DISC_GAME].auto_start);
}

TEST(Config, AMissingMenuIsTheDefaultOne)
{
    const DashConfig defaults;
    const DashConfig config = parse("{\"theme\": \"Outrun\"}");
    EXPECT_EQ("Outrun", config.Preferences().theme);
    EXPECT_EQ(defaults.Menu().entries.size(), config.Menu().entries.size());
}

TEST(Config, ThePictureIsFullSizeByDefault)
{
    const DashConfig defaults;
    const DashConfig config = parse("{\"menu\": []}");
    EXPECT_TRUE(defaults.Preferences().screen == FULL_SCREEN);
    EXPECT_TRUE(config.Preferences().screen == FULL_SCREEN);
}

TEST(Config, BadFilesLeaveTheDefaults)
{
    DashConfig config;
    const size_t entries = config.Menu().entries.size();
    ParseError error;
    EXPECT_FALSE(config.Parse("{\"menu\": [", error));
    EXPECT_FALSE(config.Parse("{\"menu\": {}}", error));
    EXPECT_FALSE(config.Parse("[]", error));
    EXPECT_EQ(entries, config.Menu().entries.size());

    // Values of the wrong kind are like missing ones
    ASSERT_TRUE(config.Parse("{\"ftp\": 5, \"animations\": \"x\", \"menu\": [3, {\"text\": 4, \"items\": {}}]}", error));
    EXPECT_EQ("xbox", config.Ftp().user);
    EXPECT_TRUE(config.Preferences().animations);
    EXPECT_EQ(2u, config.Menu().entries.size());
}

TEST(Config, SortingKeepsDuplicates)
{
    std::vector<MenuEntry> entries(3);
    entries[0].text = "b";
    entries[1].text = "A";
    entries[2].text = "B";
    SortMenuEntries(entries);
    EXPECT_EQ("A", entries[0].text);
    EXPECT_EQ("b", entries[1].text);
    EXPECT_EQ("B", entries[2].text);
}

TEST(Actions, AreUnleashXs)
{
    EXPECT_EQ(ACTION_LAUNCH_XBE, ParseMenuAction("E:\\x\\Default.XBE"));
    EXPECT_EQ(ACTION_LAUNCH_DVD, ParseMenuAction("launchdvd"));
    EXPECT_EQ(ACTION_REBOOT, ParseMenuAction("restart"));
    EXPECT_EQ(ACTION_THEMES, ParseMenuAction("Skins"));
    EXPECT_EQ(ACTION_SOUNDTRACKS, ParseMenuAction("Soundtracks"));
    EXPECT_EQ(ACTION_LIVE_ACCOUNTS, ParseMenuAction("LiveAccounts"));
    EXPECT_EQ(ACTION_NONE, ParseMenuAction(" "));
    EXPECT_EQ(ACTION_UNPACK, ParseMenuAction("unrar"));
    EXPECT_EQ(ACTION_XENIUM_OS, ParseMenuAction("Xenium-OS"));
    EXPECT_EQ(ACTION_UNSUPPORTED, ParseMenuAction("CopyDVD"));
}

TEST(Actions, TakeTheTypedText)
{
    EXPECT_EQ("Halo", InsertTypedText(" kbresult ", "Halo"));
    EXPECT_EQ("E:/Halo/Halo.zip", InsertTypedText("E:/$KBResult$/$KBResult$.zip", "Halo"));
    EXPECT_EQ("a$KBResult$", InsertTypedText("a$KBResult$", "$KBResult$"));
    EXPECT_EQ("E:/KBResult", InsertTypedText("E:/KBResult", "Halo"));
}

TEST(Actions, NeedAnythingTypedIfTheyUseIt)
{
    EXPECT_TRUE(LacksTypedText("E:/Backups/$KBResult$", ""));
    EXPECT_TRUE(LacksTypedText("E:/Backups/$KBResult$", "/"));
    EXPECT_TRUE(LacksTypedText("KBResult", ".."));
    EXPECT_FALSE(LacksTypedText("E:/Backups/$KBResult$", "Halo"));
    EXPECT_FALSE(LacksTypedText("E:/Backups", ""));
}

class DeletableGame : public testing::Test
{
  protected:
    DeletableGame()
    {
        MenuEntry games;
        games.is_list = true;
        games.game_folders.push_back("E:\\Games");
        games.game_folders.push_back("F:\\");
        MenuEntry nested = games;
        nested.game_folders.assign(1, "E:\\Games\\Packs");
        games.entries.push_back(nested);
        m_menu.entries.push_back(games);
    }
    std::string Folder(const char *xbe) const
    {
        return DeletableGameFolder(m_menu, xbe, "E:\\Games\\Dash\\bin");
    }
    MenuEntry m_menu;
};

TEST_F(DeletableGame, IsAFolderRightInAGameFolder)
{
    EXPECT_EQ("E:\\Games\\Halo", Folder("E:\\Games\\Halo\\default.xbe"));
    EXPECT_EQ("e:\\games\\Halo", Folder("e:/games/Halo/DEFAULT.xbe"));
    EXPECT_EQ("F:\\Halo", Folder("F:\\Halo\\default.xbe"));
    EXPECT_EQ("E:\\Games\\Packs\\One", Folder("E:\\Games\\Packs\\One\\default.xbe"));
}

TEST_F(DeletableGame, IsNothingElse)
{
    EXPECT_EQ("", Folder("E:\\Games\\default.xbe"));       // The game folder itself
    EXPECT_EQ("", Folder("F:\\default.xbe"));              // A whole drive
    EXPECT_EQ("", Folder("C:\\xboxdash.xbe"));
    EXPECT_EQ("", Folder("E:\\Other\\Halo\\default.xbe"));
    EXPECT_EQ("", Folder("E:\\Games\\Halo\\tool.xbe"));
    EXPECT_EQ("", Folder("E:\\Games\\Packs\\default.xbe")); // Holds a game folder
    EXPECT_EQ("", Folder("E:\\Games\\Dash\\default.xbe"));  // Holds the dashboard
}

TEST(MenuActions, AreDescribedShortly)
{
    EXPECT_EQ("Halo", DescribeMenuAction("E:/Games/Halo/default.xbe"));
    EXPECT_EQ("player", DescribeMenuAction("E:\\Apps\\DVD\\player.xbe"));
    EXPECT_EQ("default", DescribeMenuAction("D:\\default.xbe"));
    EXPECT_EQ("FileManager", DescribeMenuAction(" FileManager "));
}
