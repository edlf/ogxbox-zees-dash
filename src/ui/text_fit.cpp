#include "text_fit.h"

static const wchar_t ELLIPSIS[] = L"...";

static bool fits(const Renderer &ui, Font font, const std::wstring &text, int width)
{
    return ui.TextWidth(font, text.c_str()) <= width;
}

std::wstring FitText(const Renderer &ui, Font font, const std::wstring &text, int width)
{
    if (fits(ui, font, text, width))
    {
        return text;
    }
    size_t length = 0;
    size_t too_long = text.size();
    while (too_long - length > 1)
    {
        const size_t middle = (length + too_long) / 2;
        const bool is_enough = fits(ui, font, text.substr(0, middle) + ELLIPSIS, width);
        length = is_enough ? middle : length;
        too_long = is_enough ? too_long : middle;
    }
    return text.substr(0, length) + ELLIPSIS;
}

std::wstring FitPath(const Renderer &ui, Font font, const std::wstring &text, int width)
{
    if (fits(ui, font, text, width))
    {
        return text;
    }
    size_t start = 1;
    while (start < text.size() && !fits(ui, font, ELLIPSIS + text.substr(start), width))
    {
        start++;
    }
    return ELLIPSIS + text.substr(start);
}

// How much of text, from start, goes on one line
static size_t line_length(const Renderer &ui, Font font, const std::wstring &text, size_t start, int width)
{
    size_t length = 1;
    size_t last_space = 0;
    while (start + length <= text.size())
    {
        if (!fits(ui, font, text.substr(start, length), width))
        {
            return (last_space > 0) ? last_space : (length > 1) ? length - 1 : 1;
        }
        if (start + length == text.size() || text[start + length] == L'\n')
        {
            return length;
        }
        if (text[start + length] == L' ')
        {
            last_space = length;
        }
        length++;
    }
    return text.size() - start;
}

std::vector<std::wstring> WrapText(const Renderer &ui, Font font, const std::wstring &text, int width)
{
    std::vector<std::wstring> lines;
    size_t start = 0;
    while (start < text.size())
    {
        if (text[start] == L'\n')
        {
            lines.push_back(L"");
            start++;
            continue;
        }
        const size_t length = line_length(ui, font, text, start, width);
        lines.push_back(text.substr(start, length));
        start += length;
        if (start < text.size() && (text[start] == L' ' || text[start] == L'\n'))
        {
            start++;
        }
    }
    return lines;
}
