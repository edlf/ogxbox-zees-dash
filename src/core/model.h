#ifndef MODEL_H_
#define MODEL_H_

// A 3D model from a file: the XDK's .xbg, or .xm, a plain dump of one mesh.
// No XDK headers.

#include <stddef.h>
#include <vector>

struct ModelVertex
{
    float x, y, z;
    float normal_x, normal_y, normal_z;
    unsigned int color; // 0xAARRGGBB
};

// Up to 65536 vertices, which its indexes count from the first of
struct ModelPart
{
    size_t first_vertex;
    size_t vertex_count;
    size_t first_index;
    size_t index_count;
    bool is_lines; // Two indexes for each line, or three for each triangle
};

struct Model
{
    std::vector<ModelVertex> vertices;
    std::vector<unsigned short> indexes;
    std::vector<ModelPart> parts;
};

// Around the middle, no further from it than 1. False if it isn't one, or
// it's damaged.
bool ReadXbgModel(const std::vector<unsigned char> &file, Model &model);
bool ReadXmModel(const std::vector<unsigned char> &file, Model &model);

#endif // MODEL_H_
