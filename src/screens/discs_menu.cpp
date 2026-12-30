#include "discs_menu.h"
#include "menu_action.h"
#include "setting_labels.h"
#include "text_utils.h"
#include "translation.h"

enum DiscItem
{
    DISC_ITEM_START, // One for each kind
    DISC_ITEM_FIRST_PROGRAM = DISC_ITEM_START + DISC_KIND_COUNT // One for each kind but games
};
static const DiscKind FIRST_KIND_WITH_PROGRAM = DISC_VIDEO;

const char *DescribeDiscs(DiscKind kind)
{
    static const char *const names[DISC_KIND_COUNT] = {"Games", "Video DVDs", "Audio CDs", "Data discs"};
    return Translated(names[kind]);
}

static std::string describe_no_program(DiscKind kind)
{
    return (kind == DISC_VIDEO) ? Translated("nothing") : Translated("this dashboard");
}

bool DiscsMenu::Run(DashPreferences &preferences)
{
    static const char *const start_labels[DISC_KIND_COUNT] = {
        "Start inserted games", "Play inserted video DVDs", "Play inserted audio CDs", "Open inserted data discs"};
    int item = 0;
    while (item >= 0)
    {
        SettingLabels labels;
        for (int i = 0; i < DISC_KIND_COUNT; i++)
        {
            labels.AddSwitch(start_labels[i], preferences.discs.kinds[i].auto_start);
        }
        for (int i = FIRST_KIND_WITH_PROGRAM; i < DISC_KIND_COUNT; i++)
        {
            const std::string &program = preferences.discs.kinds[i].program;
            const std::string opened_by = program.empty() ? describe_no_program((DiscKind)i) : DescribeMenuAction(program);
            labels.Add(Say("%1 open in: %2...", DescribeDiscs((DiscKind)i), opened_by));
        }
        item = labels.Run(m_menus, L"Discs", item, MENU_FOOTER_SUBMENU);

        if (item >= DISC_ITEM_START && item < DISC_ITEM_FIRST_PROGRAM)
        {
            DiscSettings &kind = preferences.discs.kinds[item - DISC_ITEM_START];
            kind.auto_start = !kind.auto_start;
        }
        else if (item >= DISC_ITEM_FIRST_PROGRAM)
        {
            const DiscKind kind = (DiscKind)(item - DISC_ITEM_FIRST_PROGRAM + FIRST_KIND_WITH_PROGRAM);
            ChooseProgram(kind, preferences.discs.kinds[kind].program);
        }
    }
    return item != MENU_RESULT_CLOSE;
}

void DiscsMenu::ChooseProgram(DiscKind kind, std::string &program)
{
    enum
    {
        CHOICE_FILE,
        CHOICE_NONE
    };
    int choice = CHOICE_FILE;
    if (!program.empty())
    {
        const std::string none = describe_no_program(kind);
        SettingLabels labels;
        labels.Add("Choose a program...");
        labels.Add((char)toupper(none[0]) + none.substr(1));
        choice = labels.Run(m_menus, Widen(DescribeDiscs(kind)).c_str(), CHOICE_FILE, MENU_FOOTER_SUBMENU);
    }
    if (choice == CHOICE_NONE)
    {
        program.erase();
    }
    else if (choice == CHOICE_FILE)
    {
        const FileQuestion question = {"Which program?", " xbe ", program};
        m_files.Run(question, program);
    }
}
