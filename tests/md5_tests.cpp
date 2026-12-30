#include "md5.h"
#include <gtest/gtest.h>

TEST(Md5, IsWrittenInHexadecimal)
{
    Md5 md5;
    md5.Add("abc", 3);
    EXPECT_EQ("900150983cd24fb0d6963f7d28e17f72", md5.HexDigest());
}
