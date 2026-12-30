#ifndef PARSE_ERROR_H_
#define PARSE_ERROR_H_

#include <string>

// What is wrong with a file somebody edited
struct ParseError
{
    int line; // From 1
    std::string message;
};

#endif // PARSE_ERROR_H_
