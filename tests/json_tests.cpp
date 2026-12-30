#include "json_document.h"
#include <gtest/gtest.h>

static JsonValue parse(const std::string &text)
{
    JsonValue value;
    ParseError error;
    EXPECT_TRUE(ParseJson(text, value, error)) << error.line << ": " << error.message;
    return value;
}

static int error_line(const std::string &text)
{
    JsonValue value;
    ParseError error;
    return ParseJson(text, value, error) ? 0 : error.line;
}

static std::string error_message(const std::string &text)
{
    JsonValue value;
    ParseError error;
    return ParseJson(text, value, error) ? "" : error.message;
}

TEST(Json, ReadsEveryKindOfValue)
{
    const JsonValue value = parse("\xEF\xBB\xBF {\"a\": \"x\", \"B\": [1, -2.5e+3, true, null], \"c\": {}}");
    EXPECT_EQ("x", value.Get("a").AsText());
    ASSERT_EQ(4u, value.Get("b").Values().size()); // Without case
    EXPECT_EQ(1, value.Get("b").Values()[0].AsInt(9, 0, 5));
    EXPECT_EQ(9, value.Get("b").Values()[1].AsInt(9, -9999, 9999)); // Not whole
    EXPECT_TRUE(value.Get("b").Values()[2].AsBool(false));
    EXPECT_TRUE(value.Get("c").IsObject());
    EXPECT_FALSE(value.Has("d"));
    EXPECT_EQ("none", value.Get("d").Get("e").AsText("none"));
    EXPECT_EQ(9, parse("77").AsInt(9, 0, 5));
}

TEST(Json, ReadsEscapes)
{
    EXPECT_EQ("a\"b\\c/d\ne\tf", parse("\"a\\\"b\\\\c\\/d\\ne\\tf\"").AsText());
    EXPECT_EQ("A\xC3\xA9\xE2\x82\xAC\xF0\x9F\x98\x80", parse("\"\\u0041\\u00e9\\u20AC\\uD83D\\uDE00\"").AsText());
    EXPECT_EQ("?x", parse("\"\\uD83Dx\"").AsText()); // Half a character
}

TEST(Json, SaysWhereItsWrong)
{
    EXPECT_EQ(3, error_line("{\n\"a\": 1,\n\"b\" 2}"));
    EXPECT_EQ(2, error_line("[1,\n]"));
    EXPECT_NE(std::string::npos, error_message("[1,\n]").find("too many"));
    EXPECT_NE(std::string::npos, error_message("{\"a\": 1,}").find("too many"));
    EXPECT_NE(std::string::npos, error_message("{\"a\": yes}").find("quotes"));
    EXPECT_NE(0, error_line(""));
    EXPECT_NE(0, error_line("[1 2]"));
    EXPECT_NE(0, error_line("[1] 2"));
    EXPECT_NE(0, error_line("[1}"));
    EXPECT_NE(0, error_line("01"));
    EXPECT_NE(0, error_line("1."));
    EXPECT_NE(0, error_line("\"a\nb\""));
    EXPECT_NE(0, error_line("\"\\u12G4\""));
}

TEST(Json, SingleBackslashesInPathsAreFound)
{
    EXPECT_NE(std::string::npos, error_message("\"E:\\Games\"").find("in a path"));
    EXPECT_NE(std::string::npos, error_message("\"E:\\backup\"").find("in a path"));
    EXPECT_NE(std::string::npos, error_message("\"usb0:\\\\a\\new\"").find("in a path"));
    EXPECT_EQ("E:\\backup", parse("\"E:\\\\backup\"").AsText());
}

TEST(Json, WritesWhatItReads)
{
    const std::string source = "{\r\n"
                               "  \"short\": {\"a\": 1.50, \"b\": [\"x\\\\y\", null]},\r\n"
                               "  \"text\": \"tab\\u0009 line\\n\\\"\xC3\xA9\\\"\",\r\n"
                               "  \"none\": [],\r\n"
                               "  \"items\": [\r\n"
                               "    {\"c\": true},\r\n"
                               "    {}\r\n"
                               "  ]\r\n"
                               "}\r\n";
    const JsonValue value = parse(source);
    const std::string written = WriteJson(value);
    EXPECT_EQ(written, WriteJson(parse(written)));
    EXPECT_NE(std::string::npos, written.find("1.50"));
    EXPECT_NE(std::string::npos, written.find("\"tab\\u0009 line\\n\\\"\xC3\xA9\\\"\""));
    EXPECT_NE(std::string::npos, written.find("\"none\": []"));
    EXPECT_NE(std::string::npos, written.find("    {\"c\": true},\r\n    {}\r\n  ]"));
}

TEST(Json, ChangesMembersInPlace)
{
    JsonValue value = parse("{\"a\": 1, \"b\": 2}");
    value.Set("A", JsonValue::Text("new"));
    value.ObjectAt("b").Set("c", JsonValue::Bool(true));
    value.Set("d", JsonValue::Number(-3));
    EXPECT_EQ("new", value.Get("a").AsText());
    EXPECT_TRUE(value.Get("b").Get("c").AsBool(false));
    EXPECT_EQ(-3, value.Get("d").AsInt(0, -5, 5));
    EXPECT_EQ(3u, value.Values().size());
}

TEST(Json, SurvivesEveryTruncation)
{
    const std::string source = "{\"a\\n\\u00e9\": [1.5e3, true, null, {\"b\": \"c\"}], \"d\": {}}";
    for (size_t length = 0; length < source.size(); length++)
    {
        EXPECT_NE(0, error_line(source.substr(0, length))) << length;
    }
    EXPECT_EQ(0, error_line(source));
}

TEST(Json, DeepNestingIsRefusedNotCrashed)
{
    EXPECT_NE(0, error_line(std::string(100000, '[')));
}
