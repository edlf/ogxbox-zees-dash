#ifndef JSON_DOCUMENT_H_
#define JSON_DOCUMENT_H_

// A small JSON reader and writer for Config.json and the dashboard's own files.
// Members keep their order, and those nobody asks for stay, so saving a file
// that was edited by hand loses nothing. Their names are compared without case.
// Text is UTF-8. No XDK headers.

#include "parse_error.h"
#include <string>
#include <vector>

class JsonValue
{
  public:
    // null
    JsonValue() : m_type(TYPE_NULL)
    {
    }
    static JsonValue Text(const std::string &text);
    static JsonValue Number(int number);
    static JsonValue Bool(bool value);
    static JsonValue Array();
    static JsonValue Object();

    bool IsText() const
    {
        return m_type == TYPE_TEXT;
    }
    bool IsArray() const
    {
        return m_type == TYPE_ARRAY;
    }
    bool IsObject() const
    {
        return m_type == TYPE_OBJECT;
    }

    // The fallback if it's something else, or a number out of the limits
    std::string AsText(const std::string &fallback = "") const;
    int AsInt(int fallback, int minimum, int maximum) const;
    bool AsBool(bool fallback) const;

    // An array's values, or an object's
    const std::vector<JsonValue> &Values() const
    {
        return m_values;
    }
    // An object's members', in the order of Values()
    const std::vector<std::string> &Names() const
    {
        return m_names;
    }
    void Add(const JsonValue &value);
    // An array's, with an index it has
    JsonValue &At(size_t index)
    {
        return m_values[index];
    }
    void Insert(size_t index, const JsonValue &value);
    void RemoveAt(size_t index);

    bool Has(const char *name) const;
    // null if there is no such member, or this isn't an object
    const JsonValue &Get(const char *name) const;
    // Replaces the member, or adds it at the end
    void Set(const char *name, const JsonValue &value);
    void Remove(const char *name);
    // The member as an object or an array, made if it isn't one
    JsonValue &ObjectAt(const char *name);
    JsonValue &ArrayAt(const char *name);

  private:
    friend class JsonReader;
    friend class JsonWriter;

    enum Type
    {
        TYPE_NULL,
        TYPE_BOOL,
        TYPE_NUMBER,
        TYPE_TEXT,
        TYPE_ARRAY,
        TYPE_OBJECT
    };

    explicit JsonValue(Type type) : m_type(type)
    {
    }
    // -1 if there is none
    int IndexOf(const char *name) const;

    Type m_type;
    std::string m_text;               // A number and a bool as they are written
    std::vector<std::string> m_names; // An object's, one for each value
    std::vector<JsonValue> m_values;
};

// False with what is wrong in error
bool ParseJson(const std::string &text, JsonValue &value, ParseError &error);
// Indented, with short arrays and objects on one line
std::string WriteJson(const JsonValue &value);

#endif // JSON_DOCUMENT_H_
