#include "menu_jump.h"

int MenuJump::From(int selected, int target) const
{
    int item = (target < 0) ? 0 : (target >= m_count) ? m_count - 1 : target;
    const int back = (item > selected) ? -1 : 1;
    while (item != selected && !m_enabled[item])
    {
        item += back;
    }
    return item;
}
