#include "model.h"
#include <math.h>
#include <string.h>

typedef std::vector<unsigned char> FileBytes;

static const unsigned int XBG_MAGIC = 0x02474258; // "XBG" and its version
static const size_t XBG_HEADER_SIZE = 16;
static const size_t FRAME_SIZE = 0xC0;
static const size_t FRAME_MESH = 0x40;
static const size_t FRAME_CHILD = 0xB4;
static const size_t FRAME_NEXT = 0xB8;
static const size_t FRAMES_MAX = 4096;
static const int DEPTH_MAX = 64; // Each level takes some of the stack
static const size_t SUBSET_SIZE = 0x98;
static const size_t SUBSET_INDEXES = 0x90;
static const size_t XM_HEADER_SIZE = 24;

static const size_t VERTICES_MAX = 65536;
// All meshes' together. A small file can use the same ones again and again.
static const size_t MODEL_VERTICES_MAX = 250000;
static const size_t MODEL_INDEXES_MAX = 500000;
static const size_t VERTEX_SIZE_MAX = 256;

// What a vertex has, as Direct3D numbers it
static const unsigned int VERTEX_POSITION = 0x00E;
static const unsigned int VERTEX_NORMAL = 0x010;
static const unsigned int VERTEX_DIFFUSE = 0x040;

// How vertices make shapes, as the Xbox numbers it
enum Shape
{
    SHAPE_LINES = 2,
    SHAPE_LINE_LOOP = 3,
    SHAPE_LINE_STRIP = 4,
    SHAPE_TRIANGLES = 5,
    SHAPE_TRIANGLE_STRIP = 6,
    SHAPE_TRIANGLE_FAN = 7,
    SHAPE_QUADS = 8,
    SHAPE_QUAD_STRIP = 9,
    SHAPE_POLYGON = 10
};

struct Matrix
{
    float m[4][4];
};

static const Matrix IDENTITY = {{{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}, {0, 0, 0, 1}}};

struct Mesh
{
    size_t vertices; // Where they are in the file
    size_t vertex_count;
    size_t vertex_size;
    unsigned int vertex_kind;
    size_t indexes;
    size_t index_count;
    unsigned int shape;
};

struct IndexRange
{
    size_t start;
    size_t count;
    unsigned int color;
};

static unsigned int dword_at(const FileBytes &file, size_t offset)
{
    return file[offset] | (file[offset + 1] << 8) | (file[offset + 2] << 16) | ((unsigned int)file[offset + 3] << 24);
}

static float float_at(const FileBytes &file, size_t offset)
{
    float value;
    memcpy(&value, &file[offset], sizeof(value));
    return value;
}

static bool holds(const FileBytes &file, size_t offset, size_t size)
{
    return offset <= file.size() && size <= file.size() - offset;
}

static Matrix multiply(const Matrix &a, const Matrix &b)
{
    Matrix product;
    for (int row = 0; row < 4; row++)
    {
        for (int column = 0; column < 4; column++)
        {
            product.m[row][column] = a.m[row][0] * b.m[0][column] + a.m[row][1] * b.m[1][column] + a.m[row][2] * b.m[2][column] + a.m[row][3] * b.m[3][column];
        }
    }
    return product;
}

// Finds the shapes in a mesh and adds them to the model
class MeshReader
{
  public:
    MeshReader(const FileBytes &file, const Mesh &mesh, Model &model) : m_file(file), m_mesh(mesh), m_model(model)
    {
    }

    bool IsValid() const
    {
        return m_mesh.vertex_count <= VERTICES_MAX && m_mesh.vertex_size >= 12 && m_mesh.vertex_size <= VERTEX_SIZE_MAX &&
               NormalOffset() + (HasNormals() ? 12 : 0) + (HasColors() ? 4 : 0) <= m_mesh.vertex_size &&
               holds(m_file, m_mesh.vertices, m_mesh.vertex_count * m_mesh.vertex_size) && m_mesh.index_count <= MODEL_INDEXES_MAX &&
               holds(m_file, m_mesh.indexes, m_mesh.index_count * 2) && m_mesh.shape >= SHAPE_LINES && m_mesh.shape <= SHAPE_POLYGON;
    }

    // Ranges are within the mesh's indexes
    void Add(const std::vector<IndexRange> &ranges, const Matrix &place)
    {
        m_part.first_vertex = m_model.vertices.size();
        m_part.vertex_count = m_mesh.vertex_count;
        m_part.first_index = m_model.indexes.size();
        m_part.is_lines = m_mesh.shape <= SHAPE_LINE_STRIP;
        for (size_t i = 0; i < m_mesh.vertex_count; i++)
        {
            m_model.vertices.push_back(ReadVertex(i, place));
        }
        for (size_t i = 0; i < ranges.size(); i++)
        {
            AddShapes(ranges[i]);
            Paint(ranges[i]);
        }
        m_part.index_count = m_model.indexes.size() - m_part.first_index;
        if (m_part.index_count > 0)
        {
            m_model.parts.push_back(m_part);
        }
        if (!HasNormals() && !m_part.is_lines)
        {
            FindNormals();
        }
    }

  private:
    bool HasNormals() const
    {
        return (m_mesh.vertex_kind & VERTEX_NORMAL) != 0;
    }
    bool HasColors() const
    {
        return (m_mesh.vertex_kind & VERTEX_DIFFUSE) != 0;
    }
    // After the position, which can have blending weights
    size_t NormalOffset() const
    {
        const unsigned int position = m_mesh.vertex_kind & VERTEX_POSITION;
        return (position <= 2) ? 12 : 12 + 4 * (position / 2 - (position >= 6 ? 2 : 1));
    }

    ModelVertex ReadVertex(size_t index, const Matrix &place) const
    {
        const size_t at = m_mesh.vertices + index * m_mesh.vertex_size;
        const float x = float_at(m_file, at);
        const float y = float_at(m_file, at + 4);
        const float z = float_at(m_file, at + 8);
        const float (&m)[4][4] = place.m;
        ModelVertex vertex = {x * m[0][0] + y * m[1][0] + z * m[2][0] + m[3][0],
                              x * m[0][1] + y * m[1][1] + z * m[2][1] + m[3][1],
                              x * m[0][2] + y * m[1][2] + z * m[2][2] + m[3][2],
                              0,
                              0,
                              0,
                              0xFFFFFFFF};
        const size_t normal = at + NormalOffset();
        if (HasNormals())
        {
            const float nx = float_at(m_file, normal);
            const float ny = float_at(m_file, normal + 4);
            const float nz = float_at(m_file, normal + 8);
            vertex.normal_x = nx * m[0][0] + ny * m[1][0] + nz * m[2][0];
            vertex.normal_y = nx * m[0][1] + ny * m[1][1] + nz * m[2][1];
            vertex.normal_z = nx * m[0][2] + ny * m[1][2] + nz * m[2][2];
        }
        if (HasColors())
        {
            vertex.color = dword_at(m_file, normal + (HasNormals() ? 12 : 0)) | 0xFF000000;
        }
        return vertex;
    }

    unsigned int IndexAt(size_t place) const
    {
        const size_t at = m_mesh.indexes + place * 2;
        return m_file[at] | (m_file[at + 1] << 8);
    }

    void AddLine(size_t a, size_t b)
    {
        if (IndexAt(a) < m_mesh.vertex_count && IndexAt(b) < m_mesh.vertex_count)
        {
            m_model.indexes.push_back((unsigned short)IndexAt(a));
            m_model.indexes.push_back((unsigned short)IndexAt(b));
        }
    }

    // Strips join their pieces with empty triangles
    void AddTriangle(size_t a, size_t b, size_t c)
    {
        const unsigned int first = IndexAt(a);
        const unsigned int second = IndexAt(b);
        const unsigned int third = IndexAt(c);
        const bool is_empty = first == second || second == third || first == third;
        if (!is_empty && first < m_mesh.vertex_count && second < m_mesh.vertex_count && third < m_mesh.vertex_count)
        {
            m_model.indexes.push_back((unsigned short)first);
            m_model.indexes.push_back((unsigned short)second);
            m_model.indexes.push_back((unsigned short)third);
        }
    }

    void AddShapes(const IndexRange &range)
    {
        const size_t end = range.start + range.count;
        const bool is_list = m_mesh.shape == SHAPE_LINES || m_mesh.shape == SHAPE_TRIANGLES || m_mesh.shape == SHAPE_QUADS || m_mesh.shape == SHAPE_QUAD_STRIP;
        const size_t corners = m_part.is_lines ? 2 : (m_mesh.shape == SHAPE_QUADS || m_mesh.shape == SHAPE_QUAD_STRIP) ? 4 : 3;
        const size_t step = (m_mesh.shape == SHAPE_QUAD_STRIP) ? 2 : is_list ? corners : 1;
        for (size_t i = range.start; i + corners <= end; i += step)
        {
            AddShape(range.start, i);
        }
        if (m_mesh.shape == SHAPE_LINE_LOOP && range.count > 2)
        {
            AddLine(end - 1, range.start);
        }
    }

    void AddShape(size_t start, size_t i)
    {
        switch (m_mesh.shape)
        {
        case SHAPE_LINES:
        case SHAPE_LINE_LOOP:
        case SHAPE_LINE_STRIP:
            AddLine(i, i + 1);
            break;
        case SHAPE_TRIANGLES:
            AddTriangle(i, i + 1, i + 2);
            break;
        case SHAPE_TRIANGLE_STRIP: {
            // Every other one is the other way around
            const size_t turned = (i - start) % 2;
            AddTriangle(i, i + 1 + turned, i + 2 - turned);
            break;
        }
        case SHAPE_QUADS:
            AddTriangle(i, i + 1, i + 2);
            AddTriangle(i, i + 2, i + 3);
            break;
        case SHAPE_QUAD_STRIP:
            AddTriangle(i, i + 1, i + 3);
            AddTriangle(i, i + 3, i + 2);
            break;
        default:
            AddTriangle(start, i + 1, i + 2);
            break;
        }
    }

    void Paint(const IndexRange &range)
    {
        for (size_t i = range.start; i < range.start + range.count && !HasColors(); i++)
        {
            if (IndexAt(i) < m_mesh.vertex_count)
            {
                m_model.vertices[m_part.first_vertex + IndexAt(i)].color = range.color;
            }
        }
    }

    // The sum of the triangles' around each vertex, larger ones counting more
    void FindNormals()
    {
        for (size_t i = m_part.first_index; i < m_model.indexes.size(); i += 3)
        {
            ModelVertex &a = m_model.vertices[m_part.first_vertex + m_model.indexes[i]];
            ModelVertex &b = m_model.vertices[m_part.first_vertex + m_model.indexes[i + 1]];
            ModelVertex &c = m_model.vertices[m_part.first_vertex + m_model.indexes[i + 2]];
            const float ux = b.x - a.x, uy = b.y - a.y, uz = b.z - a.z;
            const float vx = c.x - a.x, vy = c.y - a.y, vz = c.z - a.z;
            ModelVertex *const corners[] = {&a, &b, &c};
            for (int corner = 0; corner < 3; corner++)
            {
                corners[corner]->normal_x += uy * vz - uz * vy;
                corners[corner]->normal_y += uz * vx - ux * vz;
                corners[corner]->normal_z += ux * vy - uy * vx;
            }
        }
    }

    const FileBytes &m_file;
    const Mesh &m_mesh;
    Model &m_model;
    ModelPart m_part;
};

// The meshes of an .xbg are in a tree of frames, each placed in its parent
class XbgReader
{
  public:
    XbgReader(const FileBytes &file, Model &model) : m_file(file), m_model(model), m_frame_count(0), m_vertices(0), m_index_count(0)
    {
    }

    bool Read()
    {
        if (m_file.size() < XBG_HEADER_SIZE || dword_at(m_file, 0) != XBG_MAGIC)
        {
            return false;
        }
        m_frame_count = dword_at(m_file, 4);
        m_vertices = XBG_HEADER_SIZE + (size_t)dword_at(m_file, 8);
        m_is_read.resize(m_frame_count <= FRAMES_MAX ? m_frame_count : 0);
        return m_frame_count > 0 && m_frame_count <= FRAMES_MAX && holds(m_file, XBG_HEADER_SIZE, m_frame_count * FRAME_SIZE) &&
               ReadFrames(XBG_HEADER_SIZE, IDENTITY, 0);
    }

  private:
    // The frame at place, those next to it, and what is in them. No place is none.
    bool ReadFrames(size_t place, const Matrix &parent, int depth)
    {
        if (depth > DEPTH_MAX)
        {
            return false;
        }
        while (place != 0)
        {
            const size_t index = (place - XBG_HEADER_SIZE) / FRAME_SIZE;
            if (place < XBG_HEADER_SIZE || (place - XBG_HEADER_SIZE) % FRAME_SIZE != 0 || index >= m_frame_count || m_is_read[index])
            {
                return false;
            }
            m_is_read[index] = true;
            Matrix own;
            memcpy(own.m, &m_file[place], sizeof(own.m));
            const Matrix matrix = multiply(own, parent);
            if (!ReadMesh(place + FRAME_MESH, matrix) || !ReadFrames(dword_at(m_file, place + FRAME_CHILD), matrix, depth + 1))
            {
                return false;
            }
            place = dword_at(m_file, place + FRAME_NEXT);
        }
        return true;
    }

    bool ReadMesh(size_t place, const Matrix &matrix)
    {
        const Mesh mesh = {m_vertices + dword_at(m_file, place + 4),
                           dword_at(m_file, place + 12),
                           dword_at(m_file, place + 36),
                           dword_at(m_file, place + 32),
                           dword_at(m_file, place + 20),
                           dword_at(m_file, place + 28),
                           dword_at(m_file, place + 40)};
        if (mesh.vertex_count == 0 || mesh.index_count == 0)
        {
            return true;
        }
        MeshReader reader(m_file, mesh, m_model);
        std::vector<IndexRange> ranges;
        if (!reader.IsValid() || m_model.vertices.size() + mesh.vertex_count > MODEL_VERTICES_MAX || !ReadSubsets(place, mesh, ranges))
        {
            return false;
        }
        reader.Add(ranges, matrix);
        return true;
    }

    bool ReadSubsets(size_t place, const Mesh &mesh, std::vector<IndexRange> &ranges)
    {
        const size_t count = dword_at(m_file, place + 44);
        const size_t subsets = dword_at(m_file, place + 48);
        if (count > m_file.size() / SUBSET_SIZE || !holds(m_file, subsets, count * SUBSET_SIZE))
        {
            return false;
        }
        for (size_t i = 0; i < count; i++)
        {
            const size_t subset = subsets + i * SUBSET_SIZE;
            const IndexRange range = {dword_at(m_file, subset + SUBSET_INDEXES), dword_at(m_file, subset + SUBSET_INDEXES + 4), ReadColor(subset)};
            if (range.start > mesh.index_count || range.count > mesh.index_count - range.start)
            {
                return false;
            }
            m_index_count += range.count;
            if (m_index_count > MODEL_INDEXES_MAX)
            {
                return false;
            }
            ranges.push_back(range);
        }
        return true;
    }

    unsigned int ReadColor(size_t place) const
    {
        unsigned int color = 0xFF;
        for (int i = 0; i < 3; i++)
        {
            const float value = float_at(m_file, place + i * 4);
            color = (color << 8) | (value >= 1 ? 255 : value > 0 ? (unsigned int)(value * 255) : 0);
        }
        return color;
    }

    const FileBytes &m_file;
    Model &m_model;
    size_t m_frame_count;
    size_t m_vertices;
    size_t m_index_count; // Of all meshes
    std::vector<bool> m_is_read;
};

static float larger(float a, float b)
{
    return (a > b) ? a : b;
}

static float smaller(float a, float b)
{
    return (a < b) ? a : b;
}

// False if there is nothing to see
static bool fit(Model &model)
{
    if (model.parts.empty())
    {
        return false;
    }
    ModelVertex low = model.vertices[0];
    ModelVertex high = low;
    for (size_t i = 1; i < model.vertices.size(); i++)
    {
        const ModelVertex &vertex = model.vertices[i];
        low.x = smaller(low.x, vertex.x);
        low.y = smaller(low.y, vertex.y);
        low.z = smaller(low.z, vertex.z);
        high.x = larger(high.x, vertex.x);
        high.y = larger(high.y, vertex.y);
        high.z = larger(high.z, vertex.z);
    }
    const float x = (low.x + high.x) / 2;
    const float y = (low.y + high.y) / 2;
    const float z = (low.z + high.z) / 2;
    float squared = 0;
    for (size_t i = 0; i < model.vertices.size(); i++)
    {
        ModelVertex &vertex = model.vertices[i];
        vertex.x -= x;
        vertex.y -= y;
        vertex.z -= z;
        const float distance = vertex.x * vertex.x + vertex.y * vertex.y + vertex.z * vertex.z;
        // Damaged numbers aren't smaller than anything
        if (!(distance < 1e30f))
        {
            return false;
        }
        squared = larger(squared, distance);
    }
    if (squared == 0)
    {
        return false;
    }
    const float scale = 1 / sqrtf(squared);
    for (size_t i = 0; i < model.vertices.size(); i++)
    {
        model.vertices[i].x *= scale;
        model.vertices[i].y *= scale;
        model.vertices[i].z *= scale;
    }
    return true;
}

bool ReadXbgModel(const FileBytes &file, Model &model)
{
    model = Model();
    return XbgReader(file, model).Read() && fit(model);
}

bool ReadXmModel(const FileBytes &file, Model &model)
{
    model = Model();
    if (file.size() < XM_HEADER_SIZE)
    {
        return false;
    }
    Mesh mesh;
    mesh.shape = dword_at(file, 0);
    mesh.vertex_kind = dword_at(file, 8);
    mesh.vertex_size = dword_at(file, 12);
    mesh.vertex_count = dword_at(file, 16);
    mesh.index_count = dword_at(file, 20);
    mesh.vertices = XM_HEADER_SIZE;
    MeshReader reader(file, mesh, model);
    if (mesh.vertex_count > VERTICES_MAX || mesh.vertex_size > VERTEX_SIZE_MAX)
    {
        return false;
    }
    mesh.indexes = XM_HEADER_SIZE + mesh.vertex_count * mesh.vertex_size;
    if (!reader.IsValid())
    {
        return false;
    }
    const IndexRange all = {0, mesh.index_count, 0xFFFFFFFF};
    reader.Add(std::vector<IndexRange>(1, all), IDENTITY);
    return fit(model);
}
