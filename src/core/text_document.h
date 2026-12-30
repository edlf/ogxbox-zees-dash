#ifndef TEXT_DOCUMENT_H_
#define TEXT_DOCUMENT_H_

#include <string>
#include <vector>

// Text being edited, with a cursor. What isn't touched stays byte for byte as it
// was, line endings too. No XDK headers.
class TextDocument
{
  public:
    TextDocument();

    // The cursor goes to the start, and it counts as saved
    void Load(const std::string &text);
    std::string Text() const;
    bool IsChanged() const
    {
        return m_changed;
    }
    void SetSaved()
    {
        m_changed = false;
    }

    size_t LineCount() const
    {
        return m_lines.size();
    }
    const std::string &Line(size_t index) const
    {
        return m_lines[index].text;
    }
    size_t CursorLine() const
    {
        return m_line;
    }
    size_t CursorColumn() const
    {
        return m_column;
    }

    void Insert(char character);
    void BreakLine();
    // Before the cursor, at a line's start the line break
    void DeleteBefore();
    // At the cursor
    void DeleteNext();

    // Left and right go on in the next line
    void MoveLeft();
    void MoveRight();
    // Up is negative; keeps to the column across shorter lines
    void MoveLines(int count);
    void MoveToLineStart();
    void MoveToLineEnd();

  private:
    struct TextLine
    {
        std::string text;
        std::string ending; // Empty for the last
    };

    void SetColumn(size_t column);

    std::vector<TextLine> m_lines; // At least one
    size_t m_line;
    size_t m_column;
    size_t m_wanted_column;
    bool m_changed;
};

#endif // TEXT_DOCUMENT_H_
