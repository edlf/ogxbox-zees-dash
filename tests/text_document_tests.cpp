#include "text_document.h"
#include <gtest/gtest.h>

static TextDocument make_document(const char *text)
{
    TextDocument document;
    document.Load(text);
    return document;
}

TEST(TextDocument, KeepsWhatItDoesntTouch)
{
    const char *const texts[] = {"", "one", "one\r\n", "a\nb\r\n\r\nc", "\n", "\r"};
    for (int i = 0; i < 6; i++)
    {
        EXPECT_EQ(texts[i], make_document(texts[i]).Text());
    }
}

TEST(TextDocument, TypesAtTheCursor)
{
    TextDocument document = make_document("ac");
    document.MoveRight();
    document.Insert('b');
    EXPECT_EQ("abc", document.Text());
    EXPECT_EQ(2u, document.CursorColumn());
    EXPECT_TRUE(document.IsChanged());
}

TEST(TextDocument, NewLinesEndLikeTheOthers)
{
    TextDocument unix_text = make_document("one\ntwo");
    unix_text.MoveLines(1);
    unix_text.MoveToLineEnd();
    unix_text.BreakLine();
    EXPECT_EQ("one\ntwo\n", unix_text.Text());

    TextDocument new_text;
    new_text.BreakLine();
    EXPECT_EQ("\r\n", new_text.Text());
}

TEST(TextDocument, BreaksALineInTwo)
{
    TextDocument document = make_document("onetwo\r\nthree");
    for (int i = 0; i < 3; i++)
    {
        document.MoveRight();
    }
    document.BreakLine();
    EXPECT_EQ("one\r\ntwo\r\nthree", document.Text());
    EXPECT_EQ(1u, document.CursorLine());
    EXPECT_EQ(0u, document.CursorColumn());
}

TEST(TextDocument, DeletingALineBreakJoinsLines)
{
    TextDocument document = make_document("one\r\ntwo");
    document.MoveLines(1);
    document.DeleteBefore();
    EXPECT_EQ("onetwo", document.Text());
    EXPECT_EQ(3u, document.CursorColumn());
}

TEST(TextDocument, NothingToDeleteChangesNothing)
{
    TextDocument document = make_document("a");
    document.DeleteBefore();
    document.MoveToLineEnd();
    document.DeleteNext();
    EXPECT_FALSE(document.IsChanged());
}

TEST(TextDocument, KeepsTheColumnAcrossShorterLines)
{
    TextDocument document = make_document("longer\na\nlonger");
    document.MoveToLineEnd();
    document.MoveLines(1);
    EXPECT_EQ(1u, document.CursorColumn());
    document.MoveLines(5);
    EXPECT_EQ(2u, document.CursorLine());
    EXPECT_EQ(6u, document.CursorColumn());
}

TEST(TextDocument, LeftAndRightCrossLines)
{
    TextDocument document = make_document("a\nb");
    document.MoveRight();
    document.MoveRight();
    EXPECT_EQ(1u, document.CursorLine());
    document.MoveLeft();
    EXPECT_EQ(0u, document.CursorLine());
    EXPECT_EQ(1u, document.CursorColumn());
}
