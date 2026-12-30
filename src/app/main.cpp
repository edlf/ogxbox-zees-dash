#include "app.h"

void __cdecl main()
{
    // Too big for the stack, and it lives as long as the program
    static App app;
    app.Run();
}
