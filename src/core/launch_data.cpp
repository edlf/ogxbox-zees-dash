#include "launch_data.h"

static const char MAGIC[] = "\x77\x67\x45\xEE";

static const size_t KIND_OFFSET = 0x2F4;
static const char KIND_FILE = 1;

std::string MakeLaunchData(const std::string &argument)
{
    std::string data(LAUNCH_DATA_SIZE, '\0');
    const std::string start = MAGIC + argument.substr(0, LAUNCH_ARGUMENT_MAX);
    data.replace(0, start.size(), start);
    data[KIND_OFFSET] = KIND_FILE;
    return data;
}
