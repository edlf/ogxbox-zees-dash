#include "model.h"
#include <gtest/gtest.h>
#include <string.h>

typedef std::vector<unsigned char> ModelFile;

static const unsigned int LINE_STRIP = 4;
static const unsigned int TRIANGLE_LIST = 5;
static const unsigned int TRIANGLE_STRIP = 6;
static const unsigned int QUAD_LIST = 8;

static void add_dword(ModelFile &file, unsigned int value)
{
    for (int i = 0; i < 4; i++)
    {
        file.push_back((unsigned char)(value >> (8 * i)));
    }
}

static void add_float(ModelFile &file, float value)
{
    unsigned int bits;
    memcpy(&bits, &value, sizeof(bits));
    add_dword(file, bits);
}

// A square's corners, with the indexes 0 to 3
static void add_square(ModelFile &file)
{
    static const float corners[] = {0, 0, 0, 2, 0, 0, 0, 2, 0, 2, 2, 0};
    for (int i = 0; i < 12; i++)
    {
        add_float(file, corners[i]);
    }
}

static void add_indexes(ModelFile &file)
{
    for (int i = 0; i < 4; i++)
    {
        file.push_back((unsigned char)i);
        file.push_back(0);
    }
}

static ModelFile xm_square(unsigned int shape)
{
    ModelFile file;
    const unsigned int header[] = {shape, 1, 0x002, 12, 4, 4};
    for (int i = 0; i < 6; i++)
    {
        add_dword(file, header[i]);
    }
    add_square(file);
    add_indexes(file);
    return file;
}

static ModelFile xbg_square()
{
    static const size_t indexes = 16 + 0xC0;
    static const size_t subset = indexes + 8;
    static const size_t vertices = subset + 0x98;
    ModelFile file;
    add_dword(file, 0x02474258);
    add_dword(file, 1);
    add_dword(file, vertices - 16);
    add_dword(file, 48);
    for (int i = 0; i < 16; i++)
    {
        add_float(file, (i % 5 == 0) ? 1.0f : 0.0f);
    }
    const unsigned int mesh[] = {1, 0, 0, 4, 0x10001, indexes, 0, 4, 0x002, 12, TRIANGLE_STRIP, 1, subset};
    for (int i = 0; i < 13; i++)
    {
        add_dword(file, mesh[i]);
    }
    file.resize(indexes);
    add_indexes(file);
    add_float(file, 1.0f);
    add_float(file, 0.5f);
    file.resize(vertices - 8);
    add_dword(file, 0);
    add_dword(file, 4);
    add_square(file);
    return file;
}

TEST(Model, FitsAroundTheMiddle)
{
    Model model;
    ASSERT_TRUE(ReadXmModel(xm_square(TRIANGLE_STRIP), model));
    ASSERT_EQ(4u, model.vertices.size());
    EXPECT_NEAR(-0.7071f, model.vertices[0].x, 0.001f);
    EXPECT_NEAR(0.7071f, model.vertices[3].y, 0.001f);
}

TEST(Model, IsNotReadIfAVertexIsNowhere)
{
    static const unsigned char not_a_number[] = {0, 0, 0xC0, 0x7F};
    static const size_t second_vertex = 24 + 12;
    ModelFile file = xm_square(TRIANGLE_STRIP);
    std::copy(not_a_number, not_a_number + 4, file.begin() + second_vertex);
    Model model;
    EXPECT_FALSE(ReadXmModel(file, model));
}

TEST(Model, TurnsStripsIntoTriangles)
{
    static const unsigned short expected[] = {0, 1, 2, 1, 3, 2};
    Model model;
    ASSERT_TRUE(ReadXmModel(xm_square(TRIANGLE_STRIP), model));
    EXPECT_EQ(std::vector<unsigned short>(expected, expected + 6), model.indexes);
}

TEST(Model, TurnsQuadsIntoTriangles)
{
    static const unsigned short expected[] = {0, 1, 2, 0, 2, 3};
    Model model;
    ASSERT_TRUE(ReadXmModel(xm_square(QUAD_LIST), model));
    EXPECT_EQ(std::vector<unsigned short>(expected, expected + 6), model.indexes);
}

TEST(Model, HasLines)
{
    static const unsigned short expected[] = {0, 1, 1, 2, 2, 3};
    Model model;
    ASSERT_TRUE(ReadXmModel(xm_square(LINE_STRIP), model));
    ASSERT_EQ(1u, model.parts.size());
    EXPECT_TRUE(model.parts[0].is_lines);
    EXPECT_EQ(std::vector<unsigned short>(expected, expected + 6), model.indexes);
}

TEST(Model, GetsNormalsIfItHasNone)
{
    Model model;
    ASSERT_TRUE(ReadXmModel(xm_square(TRIANGLE_LIST), model));
    EXPECT_GT(model.vertices[0].normal_z, 0.0f);
    EXPECT_FLOAT_EQ(0.0f, model.vertices[0].normal_x);
}

TEST(Model, IsReadFromAnXbg)
{
    Model model;
    ASSERT_TRUE(ReadXbgModel(xbg_square(), model));
    EXPECT_EQ(4u, model.vertices.size());
    EXPECT_EQ(6u, model.indexes.size());
    EXPECT_EQ(0xFFFF7F00u, model.vertices[0].color);
}

TEST(Model, IsNotReadIfTheEndIsMissing)
{
    Model model;
    ModelFile xbg = xbg_square();
    ModelFile xm = xm_square(TRIANGLE_LIST);
    xbg.pop_back();
    xm.pop_back();
    EXPECT_FALSE(ReadXbgModel(xbg, model));
    EXPECT_FALSE(ReadXmModel(xm, model));
}

static void set_dword(ModelFile &file, size_t offset, unsigned int value)
{
    memcpy(&file[offset], &value, sizeof(value));
}

// Each frame but the last has what is at link to the next
static ModelFile xbg_frames(unsigned int count, size_t link)
{
    static const size_t header = 16;
    static const size_t frame = 0xC0;
    ModelFile file(header + count * frame);
    set_dword(file, 0, 0x02474258);
    set_dword(file, 4, count);
    for (unsigned int i = 0; i + 1 < count; i++)
    {
        set_dword(file, header + i * frame + link, (unsigned int)(header + (i + 1) * frame));
    }
    return file;
}

TEST(Model, IsNotReadIfItsFramesAreTooDeep)
{
    static const size_t child = 0xB4;
    Model model;
    EXPECT_FALSE(ReadXbgModel(xbg_frames(4096, child), model));
}

// Frames that all have the square's mesh
static ModelFile xbg_squares(unsigned int count, unsigned int index_count)
{
    static const size_t header = 16;
    static const size_t frame = 0xC0;
    static const size_t next = 0xB8;
    ModelFile file = xbg_frames(count, next);
    const unsigned int subset = (unsigned int)file.size();
    const unsigned int indexes = subset + 0x98;
    file.resize(indexes + index_count * 2);
    set_dword(file, subset + 0x94, index_count);
    const unsigned int vertices = (unsigned int)file.size();
    set_dword(file, 8, vertices - header);
    add_square(file);
    const unsigned int mesh[] = {1, 0, 0, 4, 0x10001, indexes, 0, index_count, 0x002, 12, TRIANGLE_STRIP, 1, subset};
    for (unsigned int i = 0; i < count; i++)
    {
        memcpy(&file[header + i * frame + 0x40], mesh, sizeof(mesh));
    }
    return file;
}

TEST(Model, IsNotReadIfItUsesTheSameIndexesTooOften)
{
    Model model;
    ReadXbgModel(xbg_squares(1000, 10000), model);
    EXPECT_LE(model.vertices.size(), 1000u);
}

TEST(Model, IsNotReadFromAnythingElse)
{
    Model model;
    EXPECT_FALSE(ReadXbgModel(ModelFile(), model));
    EXPECT_FALSE(ReadXbgModel(ModelFile(1000), model));
    EXPECT_FALSE(ReadXmModel(ModelFile(1000), model));
}
