#include "text_utils.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

static char lower_char(char c)
{
    return (c >= 'A' && c <= 'Z') ? (char)(c - 'A' + 'a') : c;
}

static bool is_space(char c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

bool EqualsIgnoreCase(const std::string &a, const std::string &b)
{
    if (a.size() != b.size())
    {
        return false;
    }
    for (size_t i = 0; i < a.size(); i++)
    {
        if (lower_char(a[i]) != lower_char(b[i]))
        {
            return false;
        }
    }
    return true;
}

bool EndsWithIgnoreCase(const std::string &text, const std::string &ending)
{
    return text.size() >= ending.size() && EqualsIgnoreCase(text.substr(text.size() - ending.size()), ending);
}

std::string ToLower(const std::string &text)
{
    std::string lower = text;
    for (size_t i = 0; i < lower.size(); i++)
    {
        lower[i] = lower_char(lower[i]);
    }
    return lower;
}

std::string Trim(const std::string &text)
{
    size_t start = 0;
    size_t end = text.size();
    while (start < end && is_space(text[start]))
    {
        start++;
    }
    while (end > start && is_space(text[end - 1]))
    {
        end--;
    }
    return text.substr(start, end - start);
}

std::string ReplaceAll(const std::string &text, const std::string &from, const std::string &to)
{
    std::string replaced = text;
    size_t found = replaced.find(from);
    while (found != std::string::npos)
    {
        replaced.replace(found, from.size(), to);
        found = replaced.find(from, found + to.size());
    }
    return replaced;
}

std::string FormatText(const char *format, ...)
{
    char buffer[1024];
    va_list args;
    va_start(args, format);
#ifdef _XBOX
    _vsnprintf(buffer, sizeof(buffer), format, args); // No vsnprintf in the XDK runtime
#else
    vsnprintf(buffer, sizeof(buffer), format, args);
#endif
    va_end(args);
    buffer[sizeof(buffer) - 1] = '\0';
    return buffer;
}

int ParseInt(const std::string &text, int fallback, int minimum, int maximum)
{
    const std::string value = Trim(text);
    if (value.empty() || value.size() > 9)
    {
        return fallback;
    }
    for (size_t i = 0; i < value.size(); i++)
    {
        const bool sign = (i == 0 && value[i] == '-' && value.size() > 1);
        if (!sign && (value[i] < '0' || value[i] > '9'))
        {
            return fallback;
        }
    }
    const int number = atoi(value.c_str());
    return (number >= minimum && number <= maximum) ? number : fallback;
}

std::string FormatSize(unsigned long long bytes)
{
    static const char *const units[] = {"B", "KB", "MB", "GB", "TB"};
    if (bytes < 1024)
    {
        return FormatText("%u B", (unsigned)bytes);
    }
    int unit = 0;
    double size = (double)(long long)bytes;
    while (size >= 1024.0 && unit < 4)
    {
        size /= 1024.0;
        unit++;
    }
    return FormatText("%.1f %s", size, units[unit]);
}

std::wstring Widen(const std::string &text)
{
    std::wstring wide;
    wide.reserve(text.size());
    for (size_t i = 0; i < text.size(); i++)
    {
        wide += (wchar_t)(unsigned char)text[i];
    }
    return wide;
}

std::string FormatDuration(unsigned int milliseconds)
{
    const unsigned int seconds = (milliseconds + 500) / 1000;
    const unsigned int minutes = seconds / 60;
    return (minutes < 60) ? FormatText("%u:%02u", minutes, seconds % 60) : FormatText("%u:%02u:%02u", minutes / 60, minutes % 60, seconds % 60);
}
