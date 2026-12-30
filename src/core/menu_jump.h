#ifndef MENU_JUMP_H_
#define MENU_JUMP_H_

// No XDK headers.

// Where a jump from the selected item towards the target ends in a menu: at the
// target, or before it if that is disabled. A target past an end is the end.
class MenuJump
{
  public:
    MenuJump(const bool *enabled, int count) : m_enabled(enabled), m_count(count)
    {
    }
    // selected has to be enabled
    int From(int selected, int target) const;

  private:
    const bool *m_enabled;
    int m_count;
};

#endif // MENU_JUMP_H_
