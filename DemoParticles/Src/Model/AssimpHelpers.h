#pragma once

#include <assimp/matrix4x4.h>
#include <assimp/vector3.h>
#include <assimp/color4.h>
#include <SimpleMath.h>

namespace AssimpHelpers
{
    inline DirectX::SimpleMath::Matrix FromMatrix(const aiMatrix4x4& m)
    {
        return DirectX::SimpleMath::Matrix(
            m.a1, m.a2, m.a3, m.a4,
            m.b1, m.b2, m.b3, m.b4,
            m.c1, m.c2, m.c3, m.c4,
            m.d1, m.d2, m.d3, m.d4);
    }

    inline DirectX::SimpleMath::Vector3 FromVector(const aiVector3D& v)
    {
        return { v.x, v.y, v.z };
    }

    inline DirectX::SimpleMath::Color FromColor(const aiColor4D& c)
    {
        return DirectX::SimpleMath::Color(c.r, c.g, c.b, c.a);
    }
} // namespace AssimpHelpers
