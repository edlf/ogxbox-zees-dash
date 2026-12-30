#include <xtl.h>
#include <math.h>

D3DXMATRIX D3DXMATRIX::operator*(const D3DXMATRIX &other) const
{
    D3DXMATRIX product;
    for (int row = 0; row < 4; row++)
    {
        for (int column = 0; column < 4; column++)
        {
            product.m[row][column] = 0.0f;
            for (int i = 0; i < 4; i++)
            {
                product.m[row][column] += m[row][i] * other.m[i][column];
            }
        }
    }
    return product;
}

static void set_identity(D3DXMATRIX &matrix)
{
    for (int i = 0; i < 16; i++)
    {
        matrix.m[i / 4][i % 4] = (i / 4 == i % 4) ? 1.0f : 0.0f;
    }
}

void D3DXMatrixRotationX(D3DXMATRIX *matrix, float angle)
{
    set_identity(*matrix);
    matrix->_22 = cosf(angle);
    matrix->_23 = sinf(angle);
    matrix->_32 = -sinf(angle);
    matrix->_33 = cosf(angle);
}

void D3DXMatrixRotationY(D3DXMATRIX *matrix, float angle)
{
    set_identity(*matrix);
    matrix->_11 = cosf(angle);
    matrix->_13 = -sinf(angle);
    matrix->_31 = sinf(angle);
    matrix->_33 = cosf(angle);
}

void D3DXMatrixTranslation(D3DXMATRIX *matrix, float x, float y, float z)
{
    set_identity(*matrix);
    matrix->_41 = x;
    matrix->_42 = y;
    matrix->_43 = z;
}

void D3DXMatrixPerspectiveFovLH(D3DXMATRIX *matrix, float field_of_view, float aspect, float nearest, float farthest)
{
    set_identity(*matrix);
    matrix->_22 = 1.0f / tanf(field_of_view / 2.0f);
    matrix->_11 = matrix->_22 / aspect;
    matrix->_33 = farthest / (farthest - nearest);
    matrix->_34 = 1.0f;
    matrix->_43 = -nearest * matrix->_33;
    matrix->_44 = 0.0f;
}
