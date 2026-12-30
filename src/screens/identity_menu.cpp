#include "identity_menu.h"
#include "array_length.h"
#include "console_labels.h"
#include "setting_labels.h"
#include "translation.h"

static const size_t TYPED_LENGTH_MAX = 64; // With spaces in between

static const int g_GameRegions[] = {XC_GAME_REGION_NA, XC_GAME_REGION_JAPAN, XC_GAME_REGION_RESTOFWORLD};

enum IdentityItem
{
    IDENTITY_SERIAL_NUMBER,
    IDENTITY_MAC_ADDRESS,
    IDENTITY_HARD_DISK_KEY,
    IDENTITY_ONLINE_KEY,
    IDENTITY_GAME_REGION
};

struct IdentityField
{
    const char *title;
    bool (*parse)(const std::string &text, std::string &value);
    const char *problem;
};

static const IdentityField SERIAL_NUMBER_FIELD = {"Serial number", ParseSerialNumber, "A serial number is 12 digits."};
static const IdentityField MAC_ADDRESS_FIELD = {"MAC address", ParseMacAddress, "A MAC address is 12 hexadecimal digits, like 00:50:F2:01:02:03."};
static const IdentityField HARD_DISK_KEY_FIELD = {"Hard disk key", ParseConsoleKey, "A key is 32 hexadecimal digits."};
static const IdentityField ONLINE_KEY_FIELD = {"Online key", ParseConsoleKey, "A key is 32 hexadecimal digits."};

static std::string describe_known(const std::string &value)
{
    return value.empty() ? Translated("can't be read") : value;
}

static void edit_identity(const MenuParts &parts, const IdentityField &field, std::string &value)
{
    const KeyboardRequest request = {field.title, value, TYPED_LENGTH_MAX, false};
    std::string text;
    if (parts.keyboard.Run(request, text) && !field.parse(text, value))
    {
        parts.tools.dialogs.TellError(field.problem);
    }
}

static int choose_field(MenuRunner &menus, const ConsoleIdentity &identity, int item)
{
    const bool is_decrypted = !identity.hard_disk_key.empty();
    SettingLabels labels;
    labels.Add(Say("Serial number: %1", identity.serial_number));
    labels.Add(Say("MAC address: %1", FormatMacAddress(identity.mac_address)));
    labels.Add(Say("Hard disk key: %1", describe_known(identity.hard_disk_key)), is_decrypted);
    labels.Add(Say("Online key: %1", identity.online_key));
    labels.Add(Say("Game region: %1", describe_known(is_decrypted ? DescribeGameRegion(identity.game_region) : "")), is_decrypted);
    return labels.Run(menus, L"Identity", item, MENU_FOOTER_SUBMENU);
}

bool RunIdentityMenu(const MenuParts &parts, ConsoleIdentity &identity)
{
    int item = 0;
    while (item >= 0)
    {
        item = choose_field(parts.menus, identity, item);
        switch (item)
        {
        case IDENTITY_SERIAL_NUMBER:
            edit_identity(parts, SERIAL_NUMBER_FIELD, identity.serial_number);
            break;
        case IDENTITY_MAC_ADDRESS:
            edit_identity(parts, MAC_ADDRESS_FIELD, identity.mac_address);
            break;
        case IDENTITY_HARD_DISK_KEY:
            edit_identity(parts, HARD_DISK_KEY_FIELD, identity.hard_disk_key);
            break;
        case IDENTITY_ONLINE_KEY:
            edit_identity(parts, ONLINE_KEY_FIELD, identity.online_key);
            break;
        case IDENTITY_GAME_REGION:
            identity.game_region = NextChoice(g_GameRegions, ArrayLength(g_GameRegions), identity.game_region);
            break;
        default:
            break;
        }
    }
    return item != MENU_RESULT_CLOSE;
}
