#include "config_text.h"
#include "file_names.h"

std::string ReadConfigText(const JsonValue &value)
{
    bool exact;
    return Utf8ToLatin1(value.AsText(), exact);
}

std::string ReadConfigText(const JsonValue &parent, const char *name, const std::string &fallback)
{
    const std::string text = ReadConfigText(parent.Get(name));
    return text.empty() ? fallback : text;
}

JsonValue MakeConfigText(const std::string &text)
{
    return JsonValue::Text(Latin1ToUtf8(text));
}
