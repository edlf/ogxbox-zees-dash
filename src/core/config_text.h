#ifndef CONFIG_TEXT_H_
#define CONFIG_TEXT_H_

// Config.json is UTF-8, the dashboard's text Latin-1. No XDK headers.

#include "json_document.h"
#include <string>

// The fallback if it's empty or something else
std::string ReadConfigText(const JsonValue &parent, const char *name, const std::string &fallback = "");
std::string ReadConfigText(const JsonValue &value);
JsonValue MakeConfigText(const std::string &text);

#endif // CONFIG_TEXT_H_
