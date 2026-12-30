#include "dash_config.h"
#include "menu_action.h"
#include <gtest/gtest.h>

static const char MENU[] = R"({
  "menu": [
    {"text": "First", "action": "Settings", "mine": 1},
    {"text": "Tools", "items": [
      {"text": "Zebra", "action": "E:\\z.xbe"},
      {"text": "Ant", "action": "E:/a.xbe", "note": "kept"},
      {"text": "Deep", "items": [{"text": "Bottom", "action": "Restart"}]}
    ]},
    {"text": "Games", "paths": ["E:/Games", "usb0:/Games/"]}
  ]
})";

class MenuEditing : public testing::Test
{
  protected:
    void SetUp() override
    {
        ParseError error;
        ASSERT_TRUE(m_config.Parse(MENU, error)) << error.message;
    }
    const std::vector<MenuEntry> &Tools() const
    {
        return m_config.Menu().entries[1].entries;
    }
    bool IsSaved(const std::string &text) const
    {
        return m_config.Format().find(text) != std::string::npos;
    }

    DashConfig m_config;
};

TEST_F(MenuEditing, PlacesAreTheFilesOrderNotTheSortedOne)
{
    EXPECT_EQ("Ant", Tools()[0].text);
    EXPECT_EQ((std::vector<int>{1, 1}), Tools()[0].place);
}

TEST_F(MenuEditing, FindsANestedList)
{
    const MenuEntry &deep = FindMenuList(m_config.Menu(), {1, 2});
    EXPECT_EQ("Deep", deep.text);
}

TEST(MenuPasswords, ProtectWhatIsInTheList)
{
    DashConfig config;
    ParseError error;
    ASSERT_TRUE(config.Parse(R"({"menu": [
      {"text": "Locked", "password": "x", "items": [{"text": "Inner", "items": [{"text": "Game", "action": "E:/a.xbe"}]}]},
      {"text": "Open", "action": "E:/b.xbe"}
    ]})",
                             error));
    const MenuEntry &locked = config.Menu().entries[0];
    EXPECT_TRUE(locked.entries[0].entries[0].is_protected);
    EXPECT_FALSE(config.Menu().entries[1].is_protected);
}

TEST_F(MenuEditing, TheWholeMenuHasNoPlace)
{
    EXPECT_EQ(3u, FindMenuList(m_config.Menu(), {}).entries.size());
}

TEST_F(MenuEditing, ChangingAnEntryKeepsWhatItDoesntKnow)
{
    MenuEntry ant = Tools()[0];
    ant.text = "Aardvark \xE9";
    ant.password = "secret";
    m_config.ChangeEntry(ant);
    EXPECT_TRUE(IsSaved("{\"text\": \"Aardvark \xC3\xA9\", \"action\": \"E:/a.xbe\", \"note\": \"kept\", \"password\": \"secret\"}"));
}

TEST_F(MenuEditing, AnEmptyValueIsRemoved)
{
    MenuEntry ant = Tools()[0];
    ant.icon = "E:/a.png";
    m_config.ChangeEntry(ant);
    ASSERT_TRUE(IsSaved("\"icon\""));
    ant.icon = "";
    m_config.ChangeEntry(ant);
    EXPECT_FALSE(IsSaved("\"icon\""));
}

TEST_F(MenuEditing, ChangingNothingWritesNothing)
{
    const std::string before = m_config.Format();
    m_config.ChangeEntry(Tools()[1]);
    m_config.ChangeEntry(m_config.Menu().entries[2]);
    EXPECT_EQ(before, m_config.Format());
}

TEST_F(MenuEditing, FoldersThatStayAreWrittenAsBefore)
{
    MenuEntry games = m_config.Menu().entries[2];
    games.game_folders.push_back("Q:\\More");
    games.game_folders.erase(games.game_folders.begin());
    m_config.ChangeEntry(games);
    EXPECT_TRUE(IsSaved("\"paths\": [\"usb0:/Games/\", \"usb1:/More\"]"));
}

TEST_F(MenuEditing, AListStaysOneWithoutFolders)
{
    MenuEntry games = m_config.Menu().entries[2];
    games.game_folders.clear();
    m_config.ChangeEntry(games);
    EXPECT_TRUE(m_config.Menu().entries[2].is_list);
}

TEST_F(MenuEditing, AddsToANestedList)
{
    MenuEntry item;
    item.text = "New";
    item.action = "Shutdown";
    const std::vector<int> place = m_config.AddEntry(FindMenuList(m_config.Menu(), {1, 2}), item);
    EXPECT_EQ((std::vector<int>{1, 2, 1}), place);
    EXPECT_EQ("New", FindMenuList(m_config.Menu(), {1, 2}).entries[1].text);
}

TEST_F(MenuEditing, AddsToAListThatOnlyHasFolders)
{
    MenuEntry item;
    item.text = "New";
    m_config.AddEntry(m_config.Menu().entries[2], item);
    EXPECT_EQ("New", m_config.Menu().entries[2].entries[0].text);
}

TEST_F(MenuEditing, ABatchThatIsAListAgainIsSortedAgain)
{
    MenuEntry tools = m_config.Menu().entries[1];
    tools.batch = true;
    m_config.ChangeEntry(tools);
    EXPECT_FALSE(m_config.Menu().entries[1].IsShownSorted());
    tools = m_config.Menu().entries[1];
    tools.batch = false;
    m_config.ChangeEntry(tools);
    EXPECT_TRUE(m_config.Menu().entries[1].IsShownSorted());
}

TEST(MenuEntries, ASingleOneCanBeWithoutItsArray)
{
    DashConfig config;
    ParseError error;
    ASSERT_TRUE(config.Parse(R"({"menu": [{"text": "Tools", "items": {"text": "Only", "action": "Restart"}}]})", error));
    MenuEntry only = config.Menu().entries[0].entries.at(0);
    only.text = "Changed";
    config.ChangeEntry(only);
    ASSERT_EQ(1u, config.Menu().entries[0].entries.size());
    EXPECT_EQ("Changed", config.Menu().entries[0].entries[0].text);
}

TEST_F(MenuEditing, AnAddedEmptyListIsAList)
{
    MenuEntry list;
    list.is_list = true;
    list.text = "Mine";
    m_config.AddEntry(m_config.Menu(), list);
    EXPECT_TRUE(m_config.Menu().entries[3].is_list);
}

TEST_F(MenuEditing, RemovesTheRightEntryOfASortedList)
{
    m_config.RemoveEntry(Tools()[0]);
    EXPECT_FALSE(IsSaved("Ant"));
    EXPECT_TRUE(IsSaved("Zebra"));
}

TEST_F(MenuEditing, MovesAnEntryAndWhatIsInIt)
{
    m_config.MoveEntry(m_config.Menu().entries[1], -1);
    EXPECT_EQ("Tools", m_config.Menu().entries[0].text);
    EXPECT_EQ("First", m_config.Menu().entries[1].text);
    EXPECT_EQ(3u, m_config.Menu().entries[0].entries.size());
}

TEST_F(MenuEditing, MovesToTheEnd)
{
    m_config.MoveEntry(m_config.Menu().entries[0], 2);
    EXPECT_EQ("First", m_config.Menu().entries[2].text);
}

TEST(MenuActions, OfferedOnesExist)
{
    const std::vector<OfferedAction> actions = OfferedActions();
    for (size_t i = 0; i < actions.size(); i++)
    {
        EXPECT_NE(ACTION_UNSUPPORTED, ParseMenuAction(actions[i].name)) << actions[i].name;
    }
}

TEST(MenuEntries, KeepTheirTvMode)
{
    MenuEntry entry;
    entry.action = "E:/Games/Halo/default.xbe";
    entry.tv_standard = STANDARD_PAL;
    JsonValue menu = JsonValue::Array();
    menu.Add(JsonValue::Object());
    WriteMenuEntry(entry, menu.At(0));
    EXPECT_EQ(STANDARD_PAL, ReadMenuEntries(menu).entries[0].tv_standard);
}

TEST(MenuEntries, HaveNoTvModeUnlessItIsWritten)
{
    JsonValue menu = JsonValue::Array();
    menu.Add(JsonValue::Object());
    EXPECT_EQ(STANDARD_UNKNOWN, ReadMenuEntries(menu).entries[0].tv_standard);
}
