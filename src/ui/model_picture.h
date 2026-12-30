#ifndef MODEL_PICTURE_H_
#define MODEL_PICTURE_H_

#include <xtl.h>
#include "model.h"

// From where a model is seen
struct ModelView
{
    FLOAT turn; // Radians, around the upright axis
    FLOAT tilt;
    FLOAT zoom;   // 1 fits it
    FLOAT aspect; // The screen's width for each of its height, as it looks
};

// A 3D model for Renderer::DrawModel()
class ModelPicture
{
  public:
    ModelPicture();
    ~ModelPicture();

    // False, and empty, if there isn't enough memory
    bool Load(LPDIRECT3DDEVICE8 device, const Model &model);
    void Clear();
    bool IsEmpty() const
    {
        return m_vertices == NULL;
    }
    // On the whole screen, over what is there
    void Render(LPDIRECT3DDEVICE8 device, const ModelView &view) const;

  private:
    ModelPicture(const ModelPicture &);
    ModelPicture &operator=(const ModelPicture &);

    // The dashboard's own screens have no depth
    bool MakeDepth(LPDIRECT3DDEVICE8 device);
    void DrawParts(LPDIRECT3DDEVICE8 device) const;
    static void SetView(LPDIRECT3DDEVICE8 device, const ModelView &view);
    static void SetLights(LPDIRECT3DDEVICE8 device);
    static void DrawPart(LPDIRECT3DDEVICE8 device, const ModelPart &part);

    LPDIRECT3DVERTEXBUFFER8 m_vertices;
    LPDIRECT3DINDEXBUFFER8 m_indexes;
    LPDIRECT3DSURFACE8 m_depth;
    std::vector<ModelPart> m_parts;
};

#endif // MODEL_PICTURE_H_
