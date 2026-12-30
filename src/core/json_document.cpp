#include "json_document.h"
#include "path_utils.h"
#include "text_utils.h"
#include "translation.h"
#include <string.h>

// Deeper files are refused: reading is recursive, on a small stack
static const int JSON_MAX_DEPTH = 24;
static const size_t LINE_LENGTH_MAX = 110;
static const JsonValue NOTHING;

JsonValue JsonValue::Text(const std::string &text)
{
    JsonValue value(TYPE_TEXT);
    value.m_text = text;
    return value;
}

JsonValue JsonValue::Number(int number)
{
    JsonValue value(TYPE_NUMBER);
    value.m_text = FormatText("%d", number);
    return value;
}

JsonValue JsonValue::Bool(bool on)
{
    JsonValue value(TYPE_BOOL);
    value.m_text = on ? "true" : "false";
    return value;
}

JsonValue JsonValue::Array()
{
    return JsonValue(TYPE_ARRAY);
}

JsonValue JsonValue::Object()
{
    return JsonValue(TYPE_OBJECT);
}

std::string JsonValue::AsText(const std::string &fallback) const
{
    return (m_type == TYPE_TEXT) ? m_text : fallback;
}

int JsonValue::AsInt(int fallback, int minimum, int maximum) const
{
    return (m_type == TYPE_NUMBER) ? ParseInt(m_text, fallback, minimum, maximum) : fallback;
}

bool JsonValue::AsBool(bool fallback) const
{
    return (m_type == TYPE_BOOL) ? m_text == "true" : fallback;
}

void JsonValue::Add(const JsonValue &value)
{
    m_values.push_back(value);
}

void JsonValue::Insert(size_t index, const JsonValue &value)
{
    m_values.insert(m_values.begin() + index, value);
}

void JsonValue::RemoveAt(size_t index)
{
    m_values.erase(m_values.begin() + index);
}

int JsonValue::IndexOf(const char *name) const
{
    for (size_t i = 0; i < m_names.size(); i++)
    {
        if (EqualsIgnoreCase(m_names[i], name))
        {
            return (int)i;
        }
    }
    return -1;
}

bool JsonValue::Has(const char *name) const
{
    return IndexOf(name) >= 0;
}

const JsonValue &JsonValue::Get(const char *name) const
{
    const int index = IndexOf(name);
    return (index < 0) ? NOTHING : m_values[index];
}

void JsonValue::Set(const char *name, const JsonValue &value)
{
    const int index = IndexOf(name);
    if (index >= 0)
    {
        m_values[index] = value;
        return;
    }
    m_names.push_back(name);
    m_values.push_back(value);
}

JsonValue &JsonValue::ObjectAt(const char *name)
{
    if (!Get(name).IsObject())
    {
        Set(name, Object());
    }
    return m_values[IndexOf(name)];
}

JsonValue &JsonValue::ArrayAt(const char *name)
{
    if (!Get(name).IsArray())
    {
        Set(name, Array());
    }
    return m_values[IndexOf(name)];
}

void JsonValue::Remove(const char *name)
{
    const int index = IndexOf(name);
    if (index >= 0)
    {
        m_names.erase(m_names.begin() + index);
        m_values.erase(m_values.begin() + index);
    }
}

static void append_utf8(std::string &text, unsigned code)
{
    if (code < 0x80)
    {
        text += (char)code;
    }
    else if (code < 0x800)
    {
        text += (char)(0xC0 | (code >> 6));
        text += (char)(0x80 | (code & 0x3F));
    }
    else if (code < 0x10000)
    {
        text += (char)(0xE0 | (code >> 12));
        text += (char)(0x80 | ((code >> 6) & 0x3F));
        text += (char)(0x80 | (code & 0x3F));
    }
    else
    {
        text += (char)(0xF0 | (code >> 18));
        text += (char)(0x80 | ((code >> 12) & 0x3F));
        text += (char)(0x80 | ((code >> 6) & 0x3F));
        text += (char)(0x80 | (code & 0x3F));
    }
}

class JsonReader
{
  public:
    JsonReader(const std::string &text, ParseError &error) : m_text(text), m_position(0), m_error(error)
    {
    }

    bool ReadDocument(JsonValue &value)
    {
        // The byte order mark
        if (m_text.compare(0, 3, "\xEF\xBB\xBF") == 0)
        {
            m_position = 3;
        }
        if (!ReadValue(value, 0))
        {
            return false;
        }
        SkipSpaces();
        return m_position == m_text.size() || Fail("there is something after the end");
    }

  private:
    bool Fail(const std::string &message)
    {
        m_error.message = message;
        m_error.line = 1;
        for (size_t i = 0; i < m_position && i < m_text.size(); i++)
        {
            m_error.line += (m_text[i] == '\n') ? 1 : 0;
        }
        return false;
    }

    // '\0' at the end
    char Next() const
    {
        return (m_position < m_text.size()) ? m_text[m_position] : '\0';
    }

    void SkipSpaces()
    {
        while (Next() == ' ' || Next() == '\t' || Next() == '\r' || Next() == '\n')
        {
            m_position++;
        }
    }

    // After any spaces. False, without moving, if something else is next.
    bool Take(char c)
    {
        SkipSpaces();
        const bool taken = (Next() == c && c != '\0');
        m_position += taken ? 1 : 0;
        return taken;
    }

    bool ReadValue(JsonValue &value, int depth)
    {
        if (depth >= JSON_MAX_DEPTH)
        {
            return Fail("nested too deep");
        }
        if (Take('{'))
        {
            value = JsonValue::Object();
            return ReadMembers(value, '}', depth);
        }
        if (Take('['))
        {
            value = JsonValue::Array();
            return ReadMembers(value, ']', depth);
        }
        if (Next() == '"')
        {
            value = JsonValue::Text("");
            return ReadText(value.m_text);
        }
        return ReadWord(value);
    }

    // Up to and including the closing bracket. An object's have names.
    bool ReadMembers(JsonValue &parent, char closing, int depth)
    {
        if (Take(closing))
        {
            return true;
        }
        do
        {
            if (parent.IsObject() && !ReadName(parent))
            {
                return false;
            }
            parent.m_values.push_back(JsonValue());
            if (!ReadValue(parent.m_values[parent.m_values.size() - 1], depth + 1))
            {
                return false;
            }
        } while (Take(','));
        return Take(closing) || Fail(Say("a , or %1 is missing before this", std::string(1, closing)));
    }

    bool ReadName(JsonValue &parent)
    {
        SkipSpaces();
        if (Next() != '"')
        {
            return Fail(Next() == '}' ? "there is a , too many before this }" : "a name in quotes is missing here");
        }
        std::string name;
        if (!ReadText(name))
        {
            return false;
        }
        if (!Take(':'))
        {
            return Fail(Say("a : is missing after \"%1\"", name));
        }
        parent.m_names.push_back(name);
        return true;
    }

    bool ReadWord(JsonValue &value)
    {
        const size_t start = m_position;
        while (Next() != '\0' && strchr(",:[]{}\" \t\r\n", Next()) == NULL)
        {
            m_position++;
        }
        const std::string word = m_text.substr(start, m_position - start);
        if (word == "true" || word == "false")
        {
            value = JsonValue::Bool(word == "true");
            return true;
        }
        if (word == "null")
        {
            value = JsonValue();
            return true;
        }
        if (IsNumber(word))
        {
            value = JsonValue(JsonValue::TYPE_NUMBER);
            value.m_text = word;
            return true;
        }
        if (word.empty())
        {
            return Fail(Next() == ']' ? "there is a , too many before this ]" : "a value is missing here");
        }
        return Fail(Say("\"%1\" isn't a value: text needs quotes", word));
    }

    static bool IsNumber(const std::string &word)
    {
        size_t i = 0;
        i += (i < word.size() && word[i] == '-') ? 1 : 0;
        const size_t whole = CountDigits(word, i);
        if (whole == 0 || (whole > 1 && word[i] == '0'))
        {
            return false;
        }
        i += whole;
        if (i < word.size() && word[i] == '.')
        {
            const size_t decimals = CountDigits(word, i + 1);
            if (decimals == 0)
            {
                return false;
            }
            i += 1 + decimals;
        }
        if (i < word.size() && (word[i] == 'e' || word[i] == 'E'))
        {
            i++;
            i += (i < word.size() && (word[i] == '-' || word[i] == '+')) ? 1 : 0;
            const size_t exponent = CountDigits(word, i);
            if (exponent == 0)
            {
                return false;
            }
            i += exponent;
        }
        return i == word.size();
    }

    static size_t CountDigits(const std::string &word, size_t start)
    {
        size_t end = start;
        while (end < word.size() && word[end] >= '0' && word[end] <= '9')
        {
            end++;
        }
        return end - start;
    }

    bool ReadText(std::string &text)
    {
        m_position++; // "
        while (Next() != '"')
        {
            const char c = Next();
            if (c == '\0' || c == '\n')
            {
                return Fail("a text has no closing quote");
            }
            m_position++;
            if (c != '\\')
            {
                text += c;
            }
            else if (!ReadEscape(text))
            {
                return false;
            }
        }
        m_position++;
        return true;
    }

    // After the backslash
    bool ReadEscape(std::string &text)
    {
        static const char names[] = "\"\\/bfnrt";
        static const char characters[] = "\"\\/\b\f\n\r\t";
        const char name = Next();
        if (name == 'u')
        {
            m_position++;
            return ReadUnicode(text);
        }
        const char *const found = (name == '\0') ? NULL : strchr(names, name);
        // "E:\backup" would be valid, and not what anybody meant
        const bool in_path = IsAbsolutePath(NormalizePath(text));
        if (found == NULL || (in_path && strchr("bfnrt", name) != NULL))
        {
            return Fail("a \\ in a text is written \\\\, or / in a path");
        }
        m_position++;
        text += characters[found - names];
        return true;
    }

    bool ReadUnicode(std::string &text)
    {
        unsigned code = 0;
        if (!ReadHex(code))
        {
            return false;
        }
        // The first half of a character past 16 bits
        if (code >= 0xD800 && code < 0xDC00 && m_text.compare(m_position, 2, "\\u") == 0)
        {
            unsigned second = 0;
            m_position += 2;
            if (!ReadHex(second))
            {
                return false;
            }
            const bool pair = second >= 0xDC00 && second < 0xE000;
            code = pair ? 0x10000 + ((code - 0xD800) << 10) + (second - 0xDC00) : '?';
        }
        append_utf8(text, (code == 0 || (code >= 0xD800 && code < 0xE000)) ? '?' : code);
        return true;
    }

    bool ReadHex(unsigned &code)
    {
        for (int i = 0; i < 4; i++)
        {
            static const char digits[] = "0123456789abcdef";
            const char digit = (Next() >= 'A' && Next() <= 'F') ? (char)(Next() - 'A' + 'a') : Next();
            const char *const found = (digit == '\0') ? NULL : strchr(digits, digit);
            if (found == NULL)
            {
                return Fail("\\u needs four hexadecimal digits");
            }
            code = code * 16 + (unsigned)(found - digits);
            m_position++;
        }
        return true;
    }

    const std::string &m_text;
    size_t m_position;
    ParseError &m_error;
};

bool ParseJson(const std::string &text, JsonValue &value, ParseError &error)
{
    value = JsonValue();
    return JsonReader(text, error).ReadDocument(value);
}

class JsonWriter
{
  public:
    static std::string Write(const JsonValue &value, int depth, size_t used)
    {
        const std::string line = WriteLine(value);
        const bool has_members = !value.m_values.empty();
        if (!has_members || (IsFlat(value) && used + line.size() <= LINE_LENGTH_MAX))
        {
            return line;
        }
        const std::string indent((depth + 1) * 2, ' ');
        std::string text = value.IsObject() ? "{" : "[";
        for (size_t i = 0; i < value.m_values.size(); i++)
        {
            const std::string start = indent + Name(value, i);
            text += (i == 0) ? "\r\n" : ",\r\n";
            text += start + Write(value.m_values[i], depth + 1, start.size());
        }
        return text + "\r\n" + std::string(depth * 2, ' ') + (value.IsObject() ? "}" : "]");
    }

  private:
    static std::string WriteLine(const JsonValue &value)
    {
        if (value.IsText())
        {
            return Quote(value.m_text);
        }
        if (!value.IsArray() && !value.IsObject())
        {
            return (value.m_type == JsonValue::TYPE_NULL) ? "null" : value.m_text;
        }
        std::string text = value.IsObject() ? "{" : "[";
        for (size_t i = 0; i < value.m_values.size() && IsFlat(value); i++)
        {
            text += (i == 0) ? "" : ", ";
            text += Name(value, i) + WriteLine(value.m_values[i]);
        }
        return text + (value.IsObject() ? "}" : "]");
    }

    // Fit for one line: only plain values, and in an object also lists of them
    static bool IsFlat(const JsonValue &value)
    {
        for (size_t i = 0; i < value.m_values.size(); i++)
        {
            const JsonValue &member = value.m_values[i];
            const bool is_list = value.IsObject() && member.IsArray() && IsFlat(member);
            if (!member.m_values.empty() && !is_list)
            {
                return false;
            }
        }
        return true;
    }

    // Of an object's member, with its colon
    static std::string Name(const JsonValue &parent, size_t index)
    {
        return parent.IsObject() ? Quote(parent.m_names[index]) + ": " : "";
    }

    static std::string Quote(const std::string &text)
    {
        std::string quoted = "\"";
        for (size_t i = 0; i < text.size(); i++)
        {
            const unsigned char c = (unsigned char)text[i];
            if (c == '"' || c == '\\')
            {
                quoted += '\\';
                quoted += (char)c;
            }
            else if (c == '\n')
            {
                quoted += "\\n";
            }
            else if (c < 0x20)
            {
                quoted += FormatText("\\u%04x", c);
            }
            else
            {
                quoted += (char)c;
            }
        }
        return quoted + "\"";
    }
};

std::string WriteJson(const JsonValue &value)
{
    return JsonWriter::Write(value, 0, 0) + "\r\n";
}
