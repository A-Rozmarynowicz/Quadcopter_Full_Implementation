#ifndef UTILITIES_INC_VECTORS_HPP_
#define UTILITIES_INC_VECTORS_HPP_

struct Vector3D
{
    float x, y, z;

    Vector3D operator+(const Vector3D& v) const
    {
        return Vector3D{x + v.x, y + v.y, z + v.z};
    }

    Vector3D operator-(const Vector3D& v) const
    {
        return Vector3D{x - v.x, y - v.y, z - v.z};
    }

    Vector3D operator*(float f) const
    {
        return Vector3D{x * f, y * f, z * f};
    }
};


#endif /* UTILITIES_INC_VECTORS_HPP_ */
