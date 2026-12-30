#include "http_messages.h"
#include <gtest/gtest.h>

static HttpUrl parsed(const std::string &text)
{
    HttpUrl url;
    EXPECT_TRUE(ParseHttpUrl(text, url)) << text;
    return url;
}

TEST(HttpUrl, HasAHostAPortAndAPath)
{
    const HttpUrl url = parsed("http://web.example:8080/a/file.xml?b=1#top");
    EXPECT_EQ("web.example", url.host);
    EXPECT_EQ(8080, url.port);
    EXPECT_EQ("/a/file.xml?b=1", url.path);
}

TEST(HttpUrl, NeedsOnlyTheHost)
{
    EXPECT_EQ("http://web.example/", FormatHttpUrl(parsed(" web.example ")));
}

TEST(HttpUrl, CantBeSomethingElse)
{
    HttpUrl url;
    EXPECT_FALSE(ParseHttpUrl("https://web.example/", url));
    EXPECT_FALSE(ParseHttpUrl("http://web.example:x/", url));
    EXPECT_FALSE(ParseHttpUrl("http://web.example/a b", url));
    EXPECT_FALSE(ParseHttpUrl("", url));
}

TEST(HttpUrl, FollowsRedirections)
{
    const HttpUrl url = parsed("http://a.example:81/x/y?z=/");
    EXPECT_EQ("http://b.example/", ResolveHttpUrl(url, "http://b.example/"));
    EXPECT_EQ("http://a.example:81/login?next=http://b.example/", ResolveHttpUrl(url, "/login?next=http://b.example/"));
    EXPECT_EQ("http://b.example/c", ResolveHttpUrl(url, "//b.example/c"));
    EXPECT_EQ("http://a.example:81/c", ResolveHttpUrl(url, "/c"));
    EXPECT_EQ("http://a.example:81/x/c", ResolveHttpUrl(url, "c"));
}

TEST(HttpHeader, HasTheStatusTheSizeAndTheLocation)
{
    const HttpHeader header = ParseHttpHeader("HTTP/1.1 302 Found\r\ncontent-length: 12\r\nLocation: /a:b\r\n\r\n");
    EXPECT_EQ(302, header.status);
    EXPECT_TRUE(header.has_size);
    EXPECT_EQ(12u, header.size);
    EXPECT_EQ("/a:b", header.location);
}

TEST(HttpHeader, IsNothingElse)
{
    EXPECT_EQ(0, ParseHttpHeader("220 ready\r\n").status);
    EXPECT_FALSE(ParseHttpHeader("HTTP/1.0 200 OK\r\n\r\n").has_size);
}
