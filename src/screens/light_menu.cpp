#include "light_menu.h"
#include "setting_labels.h"
#include "smc.h"
#include "translation.h"

// In the order of LightActivity
static const char *const g_ActivityLabels[LIGHT_ACTIVITY_COUNT] = {
    "Copying files", "Other slow work", "Receiving over FTP", "Sending over FTP", "Screen saver"};

static LedColor next_color(LedColor color)
{
    return (LedColor)((color + 1) % LED_COLOR_COUNT);
}

bool LightMenu::Run(LightSettings &settings)
{
    int item = 0;
    while (item >= 0)
    {
        SettingLabels labels;
        labels.Add(Say("Normally: %1", Translated(LedColorName(settings.normal))));
        for (int i = 0; i < LIGHT_ACTIVITY_COUNT; i++)
        {
            const LedColor color = settings.activities[i];
            labels.Add(Say("%1: %2", Translated(g_ActivityLabels[i]), Translated(color == LED_AUTOMATIC ? "the same" : LedColorName(color))));
        }
        item = labels.Run(m_menus, L"Front light", item, MENU_FOOTER_SUBMENU);
        if (item >= 0)
        {
            LedColor &color = (item == 0) ? settings.normal : settings.activities[item - 1];
            color = next_color(color);
            SetLed(color == LED_AUTOMATIC ? settings.normal : color);
        }
    }
    SetLed(settings.normal);
    return item != MENU_RESULT_CLOSE;
}
