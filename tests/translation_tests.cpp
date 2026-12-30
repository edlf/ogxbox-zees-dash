#include "translations.h"
#include <gtest/gtest.h>
#include <vector>

class TranslationTest : public testing::Test
{
  protected:
    // texts are in order
    template <size_t Count> void Use(const Translation (&texts)[Count])
    {
        m_table.texts = texts;
        m_table.count = Count;
        UseTranslations(m_table);
    }

    void TearDown()
    {
        UseEnglish();
    }

  private:
    TranslationTable m_table;
};

TEST_F(TranslationTest, TextsAreEnglishWithoutALanguage)
{
    EXPECT_STREQ("Settings", Translated("Settings"));
}

TEST_F(TranslationTest, MissingTextsStayEnglish)
{
    static const Translation texts[] = {{"Settings", "Einstellungen"}, {"Sound", "Ton"}};
    Use(texts);
    EXPECT_STREQ("Ton", Translated("Sound"));
    EXPECT_STREQ("Clock", Translated("Clock"));
    EXPECT_STREQ("Theme", Translated("Theme"));
}

TEST_F(TranslationTest, UpperAndLowerCaseAreDifferentTexts)
{
    static const Translation texts[] = {{"Files", "Dateien"}, {"files", "Akten"}};
    Use(texts);
    EXPECT_STREQ("Dateien", Translated("Files"));
    EXPECT_STREQ("Akten", Translated("files"));
}

TEST_F(TranslationTest, WideTextsAreTranslatedToo)
{
    static const Translation texts[] = {{"Yes", "S\xED"}};
    Use(texts);
    EXPECT_EQ(L"S\x00ED", Translated(L"Yes"));
}

TEST_F(TranslationTest, PlacesCanBeInAnotherOrder)
{
    static const Translation texts[] = {{"%1 of %2", "%2: %1"}};
    Use(texts);
    EXPECT_EQ("ten: one", Say("%1 of %2", "one", "ten"));
}

TEST_F(TranslationTest, WhatIsFilledInIsNotFilledAgain)
{
    EXPECT_EQ("Copy %2 to E", Say("Copy %1 to %2", "%2", "E"));
}

TEST_F(TranslationTest, TheLanguagesAreLatin1)
{
    UseTranslations(FRENCH);
    EXPECT_STREQ("R\xE9glages", Translated("Settings"));
}

// The printf conversions in order, and none of %1 to %4
static std::vector<std::string> conversions_in(const std::string &text)
{
    std::vector<std::string> conversions;
    size_t start = text.find('%');
    while (start != std::string::npos && start + 1 < text.size())
    {
        const size_t end = text.find_first_of("diuxXscS%", start + 1);
        const bool is_place = text[start + 1] >= '1' && text[start + 1] <= '4';
        if (!is_place && end != std::string::npos)
        {
            conversions.push_back(text.substr(start, end - start + 1));
        }
        start = text.find('%', (is_place || end == std::string::npos) ? start + 2 : end + 1);
    }
    return conversions;
}

// Which of %1 to %4 it has, in any order
static std::string places_in(const std::string &text)
{
    std::string places;
    for (char place = '1'; place <= '4'; place++)
    {
        places += (text.find(std::string("%") + place) != std::string::npos) ? place : '-';
    }
    return places;
}

static size_t count_of(const std::string &text, char character)
{
    size_t count = 0;
    for (size_t i = 0; i < text.size(); i++)
    {
        count += (text[i] == character) ? 1 : 0;
    }
    return count;
}

class LanguageTest : public testing::TestWithParam<const TranslationTable *>
{
};

TEST_P(LanguageTest, TheTextsAreInOrder)
{
    const TranslationTable &table = *GetParam();
    for (size_t i = 1; i < table.count; i++)
    {
        EXPECT_LT(strcmp(table.texts[i - 1].english, table.texts[i].english), 0) << table.texts[i].english;
    }
}

TEST_P(LanguageTest, WhatIsFilledInHasItsPlace)
{
    const TranslationTable &table = *GetParam();
    for (size_t i = 0; i < table.count; i++)
    {
        const Translation &text = table.texts[i];
        EXPECT_EQ(conversions_in(text.english), conversions_in(text.translated)) << text.english;
        EXPECT_EQ(places_in(text.english), places_in(text.translated)) << text.english;
    }
}

// The compiler writes ? for a character the program's texts can't have
TEST_P(LanguageTest, EveryCharacterIsInTheFonts)
{
    const TranslationTable &table = *GetParam();
    for (size_t i = 0; i < table.count; i++)
    {
        const std::string translated = table.texts[i].translated;
        EXPECT_FALSE(translated.empty()) << table.texts[i].english;
        EXPECT_EQ(count_of(table.texts[i].english, '?'), count_of(translated, '?')) << table.texts[i].english;
        for (size_t at = 0; at < translated.size(); at++)
        {
            const unsigned char character = (unsigned char)translated[at];
            EXPECT_TRUE(character < 0x80 || character >= 0xA0) << table.texts[i].english;
        }
    }
}

INSTANTIATE_TEST_CASE_P(Shipped, LanguageTest, testing::Values(&FRENCH, &GERMAN, &SPANISH));
