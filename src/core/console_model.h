#ifndef CONSOLE_MODEL_H_
#define CONSOLE_MODEL_H_

// Which Xbox it is, and where and when it was made. No XDK headers.

#include <string>

enum VideoChip
{
    VIDEO_CHIP_UNKNOWN,
    VIDEO_CHIP_CONEXANT,
    VIDEO_CHIP_FOCUS,
    VIDEO_CHIP_XCALIBUR
};

const char *DescribeVideoChip(VideoChip chip);

// "1.0", "1.2 or 1.3", "debug kit". smc_version is the SMC's three characters,
// starting with any of them.
std::string DescribeConsoleVersion(const std::string &smc_version, VideoChip chip);

// "week 9 of 2003, China" from a serial number's 12 digits. Empty if it isn't one.
std::string DescribeManufacture(const std::string &serial);

#endif // CONSOLE_MODEL_H_
