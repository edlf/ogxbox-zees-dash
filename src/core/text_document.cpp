#include "text_document.h"

static const char DEFAULT_ENDING[] = "\r\n";

TextDocument::TextDocument()
{
    Load("");
}

void TextDocument::Load(const std::string &text)
{
    m_lines.clear();
    size_t start = 0;
    while (start <= text.size())
    {
        const size_t newline = text.find('\n', start);
        TextLine line;
        if (newline == std::string::npos)
        {
            line.text = text.substr(start);
            m_lines.push_back(line);
            break;
        }
        const bool has_return = newline > start && text[newline - 1] == '\r';
        const size_t end = has_return ? newline - 1 : newline;
        line.text = text.substr(start, end - start);
        line.ending = has_return ? "\r\n" : "\n";
        m_lines.push_back(line);
        start = newline + 1;
    }
    m_line = 0;
    SetColumn(0);
    m_changed = false;
}

std::string TextDocument::Text() const
{
    std::string text;
    for (size_t i = 0; i < m_lines.size(); i++)
    {
        text += m_lines[i].text + m_lines[i].ending;
    }
    return text;
}

void TextDocument::SetColumn(size_t column)
{
    m_column = column;
    m_wanted_column = column;
}

void TextDocument::Insert(char character)
{
    m_lines[m_line].text.insert(m_column, 1, character);
    SetColumn(m_column + 1);
    m_changed = true;
}

// The new line ends like its neighbors
void TextDocument::BreakLine()
{
    TextLine rest;
    TextLine &line = m_lines[m_line];
    rest.text = line.text.substr(m_column);
    rest.ending = line.ending;
    line.text.erase(m_column);
    if (line.ending.empty())
    {
        line.ending = (m_line > 0) ? m_lines[m_line - 1].ending : DEFAULT_ENDING;
    }
    m_lines.insert(m_lines.begin() + m_line + 1, rest);
    m_line++;
    SetColumn(0);
    m_changed = true;
}

void TextDocument::DeleteBefore()
{
    if (m_line == 0 && m_column == 0)
    {
        return;
    }
    MoveLeft();
    DeleteNext();
}

void TextDocument::DeleteNext()
{
    TextLine &line = m_lines[m_line];
    if (m_column < line.text.size())
    {
        line.text.erase(m_column, 1);
        m_changed = true;
        return;
    }
    if (m_line + 1 < m_lines.size())
    {
        const TextLine next = m_lines[m_line + 1];
        line.text += next.text;
        line.ending = next.ending;
        m_lines.erase(m_lines.begin() + m_line + 1);
        m_changed = true;
    }
}

void TextDocument::MoveLeft()
{
    if (m_column > 0)
    {
        SetColumn(m_column - 1);
    }
    else if (m_line > 0)
    {
        m_line--;
        MoveToLineEnd();
    }
}

void TextDocument::MoveRight()
{
    if (m_column < m_lines[m_line].text.size())
    {
        SetColumn(m_column + 1);
    }
    else if (m_line + 1 < m_lines.size())
    {
        m_line++;
        SetColumn(0);
    }
}

void TextDocument::MoveLines(int count)
{
    const int last = (int)m_lines.size() - 1;
    const int line = (int)m_line + count;
    m_line = (line < 0) ? 0 : (line > last) ? last : line;
    const size_t length = m_lines[m_line].text.size();
    m_column = (m_wanted_column < length) ? m_wanted_column : length;
}

void TextDocument::MoveToLineStart()
{
    SetColumn(0);
}

void TextDocument::MoveToLineEnd()
{
    SetColumn(m_lines[m_line].text.size());
}
