#include "console_model.h"
#include "text_utils.h"
#include "translation.h"

const char *DescribeVideoChip(VideoChip chip)
{
    switch (chip)
    {
    case VIDEO_CHIP_CONEXANT:
        return "Conexant";
    case VIDEO_CHIP_FOCUS:
        return "Focus";
    case VIDEO_CHIP_XCALIBUR:
        return "Xcalibur";
    default:
        return "unknown";
    }
}

// The SMC repeats its characters, so what was read can start in the middle
static bool is_rotation_of(const std::string &text, const std::string &version)
{
    return text.size() == version.size() && (version + version).find(text) != std::string::npos;
}

std::string DescribeConsoleVersion(const std::string &smc_version, VideoChip chip)
{
    struct KnownVersion
    {
        const char *smc_version;
        const char *console;
    };
    static const KnownVersion known[] = {
        {"P01", "1.0"}, {"P05", "1.1"}, {"P2L", "1.6"}, {"D01", "development kit"}, {"DBG", "debug kit"}, {"B11", "debug kit"}};
    if (is_rotation_of(smc_version, "P11"))
    {
        return (chip == VIDEO_CHIP_FOCUS) ? Translated("1.4 or 1.5") : Translated("1.2 or 1.3");
    }
    for (size_t i = 0; i < sizeof(known) / sizeof(known[0]); i++)
    {
        if (is_rotation_of(smc_version, known[i].smc_version))
        {
            return Translated(known[i].console);
        }
    }
    return "unknown";
}

static std::string describe_factory(const std::string &digits)
{
    struct Factory
    {
        const char *digits;
        const char *country;
    };
    static const Factory factories[] = {{"02", "Mexico"}, {"03", "Hungary"}, {"05", "China"}, {"06", "Taiwan"}};
    for (size_t i = 0; i < sizeof(factories) / sizeof(factories[0]); i++)
    {
        if (digits == factories[i].digits)
        {
            return Translated(factories[i].country);
        }
    }
    return Say("factory %1", digits);
}

// A line's digit and six of its count, then the year's last digit, two of the
// week and two of the factory
std::string DescribeManufacture(const std::string &serial)
{
    static const size_t SERIAL_DIGITS = 12;
    if (serial.size() != SERIAL_DIGITS || serial.find_first_not_of("0123456789") != std::string::npos)
    {
        return "";
    }
    const int year = ParseInt(serial.substr(7, 1), 0, 1, 6);
    const int week = ParseInt(serial.substr(8, 2), 0, 1, 53);
    if (year == 0 || week == 0)
    {
        return "";
    }
    return FormatText(Translated("week %d of %d"), week, 2000 + year) + ", " + describe_factory(serial.substr(10));
}
