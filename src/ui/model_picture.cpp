#include "model_picture.h"
#include <string.h>

static const DWORD MODEL_VERTEX = D3DFVF_XYZ | D3DFVF_NORMAL | D3DFVF_DIFFUSE;
static const FLOAT CAMERA_DISTANCE = 3.0f;
static const FLOAT FIELD_OF_VIEW = 0.75f; // Radians
// Models are no larger than 1 around their middle
static const FLOAT NEAREST = CAMERA_DISTANCE - 1.05f;
static const FLOAT FARTHEST = CAMERA_DISTANCE + 1.05f;
static const D3DCOLOR AMBIENT_LIGHT = D3DCOLOR_XRGB(60, 60, 60);
static const size_t INDEXES_AT_ONCE = 30000; // Whole lines and triangles

ModelPicture::ModelPicture() : m_vertices(NULL), m_indexes(NULL), m_depth(NULL)
{
}

ModelPicture::~ModelPicture()
{
    Clear();
}

void ModelPicture::Clear()
{
    if (m_vertices != NULL)
    {
        m_vertices->Release();
        m_vertices = NULL;
    }
    if (m_indexes != NULL)
    {
        m_indexes->Release();
        m_indexes = NULL;
    }
    if (m_depth != NULL)
    {
        m_depth->Release();
        m_depth = NULL;
    }
    m_parts.clear();
}

bool ModelPicture::Load(LPDIRECT3DDEVICE8 device, const Model &model)
{
    Clear();
    const UINT vertices_size = (UINT)(model.vertices.size() * sizeof(ModelVertex));
    const UINT indexes_size = (UINT)(model.indexes.size() * sizeof(WORD));
    if (vertices_size == 0 || indexes_size == 0)
    {
        return false;
    }
    if (FAILED(device->CreateVertexBuffer(vertices_size, 0, 0, 0, &m_vertices)))
    {
        m_vertices = NULL;
        return false;
    }
    if (FAILED(device->CreateIndexBuffer(indexes_size, 0, D3DFMT_INDEX16, 0, &m_indexes)))
    {
        m_indexes = NULL;
        Clear();
        return false;
    }
    if (!MakeDepth(device))
    {
        Clear();
        return false;
    }
    BYTE *data = NULL;
    m_vertices->Lock(0, 0, &data, 0);
    memcpy(data, &model.vertices[0], vertices_size);
    m_vertices->Unlock();
    m_indexes->Lock(0, 0, &data, 0);
    memcpy(data, &model.indexes[0], indexes_size);
    m_indexes->Unlock();
    m_parts = model.parts;
    return true;
}

bool ModelPicture::MakeDepth(LPDIRECT3DDEVICE8 device)
{
    LPDIRECT3DSURFACE8 screen = NULL;
    D3DSURFACE_DESC size;
    device->GetRenderTarget(&screen);
    screen->GetDesc(&size);
    screen->Release();
    if (FAILED(device->CreateDepthStencilSurface(size.Width, size.Height, D3DFMT_LIN_D16, D3DMULTISAMPLE_NONE, &m_depth)))
    {
        m_depth = NULL;
        return false;
    }
    return true;
}

void ModelPicture::SetView(LPDIRECT3DDEVICE8 device, const ModelView &view)
{
    D3DXMATRIX turn;
    D3DXMATRIX tilt;
    D3DXMATRIX camera;
    D3DXMATRIX projection;
    D3DXMatrixRotationY(&turn, view.turn);
    D3DXMatrixRotationX(&tilt, view.tilt);
    D3DXMatrixTranslation(&camera, 0.0f, 0.0f, CAMERA_DISTANCE);
    D3DXMatrixPerspectiveFovLH(&projection, FIELD_OF_VIEW, view.aspect, NEAREST, FARTHEST);
    projection._11 *= view.zoom;
    projection._22 *= view.zoom;
    const D3DXMATRIX world = turn * tilt;
    device->SetTransform(D3DTS_WORLD, &world);
    device->SetTransform(D3DTS_VIEW, &camera);
    device->SetTransform(D3DTS_PROJECTION, &projection);
}

// The weaker one from behind shows the insides
void ModelPicture::SetLights(LPDIRECT3DDEVICE8 device)
{
    static const D3DVECTOR directions[] = {{0.4f, -0.6f, 0.7f}, {-0.4f, 0.6f, -0.7f}};
    static const FLOAT strengths[] = {0.8f, 0.3f};
    for (DWORD i = 0; i < 2; i++)
    {
        D3DLIGHT8 light;
        memset(&light, 0, sizeof(light));
        light.Type = D3DLIGHT_DIRECTIONAL;
        light.Diffuse.r = strengths[i];
        light.Diffuse.g = strengths[i];
        light.Diffuse.b = strengths[i];
        light.Direction = directions[i];
        device->SetLight(i, &light);
        device->LightEnable(i, TRUE);
    }
    D3DMATERIAL8 material;
    memset(&material, 0, sizeof(material));
    device->SetMaterial(&material);
    device->SetRenderState(D3DRS_AMBIENT, AMBIENT_LIGHT);
    device->SetRenderState(D3DRS_COLORVERTEX, TRUE);
    device->SetRenderState(D3DRS_DIFFUSEMATERIALSOURCE, D3DMCS_COLOR1);
    device->SetRenderState(D3DRS_AMBIENTMATERIALSOURCE, D3DMCS_COLOR1);
    device->SetRenderState(D3DRS_NORMALIZENORMALS, TRUE);
}

void ModelPicture::DrawPart(LPDIRECT3DDEVICE8 device, const ModelPart &part)
{
    device->SetRenderState(D3DRS_LIGHTING, !part.is_lines);
    const UINT corners = part.is_lines ? 2 : 3;
    for (size_t done = 0; done < part.index_count; done += INDEXES_AT_ONCE)
    {
        const size_t left = part.index_count - done;
        const UINT count = (UINT)(left < INDEXES_AT_ONCE ? left : INDEXES_AT_ONCE);
        device->DrawIndexedPrimitive(
            part.is_lines ? D3DPT_LINELIST : D3DPT_TRIANGLELIST, 0, (UINT)part.vertex_count, (UINT)(part.first_index + done), count / corners);
    }
}

// Everything else draws flat and without lights, so that is put back
void ModelPicture::Render(LPDIRECT3DDEVICE8 device, const ModelView &view) const
{
    LPDIRECT3DSURFACE8 screen = NULL;
    device->GetRenderTarget(&screen);
    device->SetRenderTarget(screen, m_depth);
    device->Clear(0, NULL, D3DCLEAR_ZBUFFER, 0, 1.0f, 0);
    SetView(device, view);
    SetLights(device);
    DrawParts(device);
    device->LightEnable(0, FALSE);
    device->LightEnable(1, FALSE);
    device->SetRenderState(D3DRS_LIGHTING, FALSE);
    device->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    device->SetRenderTarget(screen, NULL);
    screen->Release();
}

void ModelPicture::DrawParts(LPDIRECT3DDEVICE8 device) const
{
    device->SetTexture(0, NULL);
    device->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    device->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
    device->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    device->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
    device->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
    device->SetVertexShader(MODEL_VERTEX);
    device->SetStreamSource(0, m_vertices, sizeof(ModelVertex));
    for (size_t i = 0; i < m_parts.size(); i++)
    {
        device->SetIndices(m_indexes, (UINT)m_parts[i].first_vertex);
        DrawPart(device, m_parts[i]);
    }
    device->SetStreamSource(0, NULL, 0);
    device->SetIndices(NULL, 0);
}
