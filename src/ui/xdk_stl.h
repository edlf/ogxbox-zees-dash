// Included before everything else (/FI): with _HAS_EXCEPTIONS=0 the XDK's STL
// only declares std::exception, and its typeinfo.h expects ::exception.
#ifndef XDK_STL_H_
#define XDK_STL_H_

#include <exception>
using std::exception;

// The XDK has no stdint.h, and Visual Studio's defines some of what it has again
#pragma warning(push)
#pragma warning(disable : 4005)
#include <stdint.h>
#include <stdarg.h>
#include <wchar.h>
#pragma warning(pop)

#endif // XDK_STL_H_
