#ifndef PRETEND_XBE_H_
#define PRETEND_XBE_H_

#include <string>

// The dashboard looks at its own .xbe before it restarts. One with only a
// title, unless there is a file already.
void WritePretendXbe(const std::string &pc_path);

#endif // PRETEND_XBE_H_
