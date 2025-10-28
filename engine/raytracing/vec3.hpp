#pragma once

struct vec3
{
  public:
    float x, y, z;
    vec3() : x(0), y(0), z(0)
    {
    }

    // Constructor
    vec3(float x, float y, float z)
    {
        this->x = x;
        this->y = y;
        this->z = z;
    }

    // Need to add.
    vec3 addVec(struct vec3& b)
    {
        return vec3(x + b.x, y + b.y, z + b.z);
    };

    // Need to subtract.
    vec3 subVec(struct vec3& b)
    {
        return vec3(x - b.x, y - b.y, z - b.z);
    };

    // Need to multiply. (I think this might be wrong and not to be confused withthe dot product)
    vec3 multiplyVec(struct vec3& b)
    {
        return vec3(x * b.x, y * b.y, z * b.z);
    };

    // Scalar
    vec3 scaleVec(float t)
    {
        return vec3(x * t, y * t, z * t);
    };

    // Dot product
    float dotProdVec(struct vec3& b)
    {
        return float(x * b.x + y * b.y + z * b.z);
    };
};
