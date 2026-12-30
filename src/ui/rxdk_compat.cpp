// What VS2015+ and its use of the XDK's 2003 STL need that the XDK's
// libraries lack.

#include <exception>
#include <stdlib.h>

// Float to int with /arch:SSE. Without SSE2 (the Xbox's Pentium III) the
// runtime's version is just _ftol2.
extern "C" void __cdecl _ftol2();

extern "C" __declspec(naked) void __cdecl _ftol2_sse()
{
    __asm jmp _ftol2
}

// Without exceptions the STL reports errors (a bad index, a string that is too
// long) through these. They are bugs, so stop there.
namespace std
{
void __cdecl _Throw(const exception &)
{
    abort();
}
_Prhand _Raise_handler = 0;
} // namespace std

// For numbers below 2^63 the same as the signed one
extern "C" __declspec(naked) void __cdecl _ftoul2_legacy()
{
    __asm jmp _ftol2
}

extern "C" void __cdecl _chkstk();

// alloca() of eax bytes with the result on 16 bytes, for libopus
extern "C" __declspec(naked) void __cdecl _alloca_probe_16()
{
    __asm
    {
        push ecx
        lea ecx, [esp + 8] // The stack before the call
        sub ecx, eax
        and ecx, 15
        add eax, ecx
        pop ecx
        jmp _chkstk
    }
}
