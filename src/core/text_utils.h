#ifndef TEXT_UTILS_H_
#define TEXT_UTILS_H_

// Text helpers shared by the Xbox app and the host tests: no XDK headers.

#include <string>
#include <vector>

bool EqualsIgnoreCase(const std::string &a, const std::string &b);
bool EndsWithIgnoreCase(const std::string &text, const std::string &ending);
std::string ToLower(const std::string &text);
std::string Trim(const std::string &text);
std::string ReplaceAll(const std::string &text, const std::string &from, const std::string &to);
// printf into a string, cut at 1023 characters
std::string FormatText(const char *format, ...);
// A whole decimal number within the limits; anything else is the fallback
int ParseInt(const std::string &text, int fallback, int minimum, int maximum);
// "512 B", "1.5 MB", "931.5 GB"
std::string FormatSize(unsigned long long bytes);
// "3:07", "1:02:45"
std::string FormatDuration(unsigned int milliseconds);
// For the renderer, which draws Latin text
std::wstring Widen(const std::string &text);

#endif // TEXT_UTILS_H_
