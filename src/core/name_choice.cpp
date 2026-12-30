#include "name_choice.h"
#include "text_utils.h"

int FindName(const char *const *names, int count, const std::string &name)
{
    const std::string wanted = Trim(name);
    for (int i = 0; i < count; i++)
    {
        if (EqualsIgnoreCase(wanted, names[i]))
        {
            return i;
        }
    }
    return 0;
}
