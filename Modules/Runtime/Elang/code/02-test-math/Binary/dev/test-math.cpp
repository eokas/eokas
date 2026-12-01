// Target standard: C++20 (sema-driven backend)
#include <cstdint>
#include <string>
#include <vector>
#include <functional>
#include <utility>
#include <iostream>

namespace eokas_rt {

    // Generated from eokas module: eokas.math
    const float epsilon = 1e-05;

    const float pi = 3.14159;

    const float piMul2 = 6.28319;

    const float piDiv2 = 1.5708;

    const float degreesPerRadian = 57.2958;

    const float radiansPerDegree = 0.0174533;

    float abs(float x) {
        return ((x < 0) ? (0 - x) : x);
    }

    float min(float a, float b) {
        return ((a < b) ? a : b);
    }

    float max(float a, float b) {
        return ((a > b) ? a : b);
    }

    float clamp(float x, float a, float b) {
        return min(max(x, a), b);
    }

    float lerp(float a, float b, float t) {
        return (a + ((b - a) * t));
    }

    float radianToAngle(float radian) {
        return (radian * degreesPerRadian);
    }

    float angleToRadian(float degree) {
        return (degree * radiansPerDegree);
    }

    float sqrt(float x) {
        if ((x <= 0))
        {
            return 0;
        }
        float g = x;
        float i = 0;
        while ((i < 16))
        {
            g = (0.5 * (g + (x / g)));
            i = (i + 1);
        }
        return g;
    }

    float wrapPi(float x) {
        float t = x;
        while ((t > pi))
        {
            t = (t - piMul2);
        }
        while ((t < (0 - pi)))
        {
            t = (t + piMul2);
        }
        return t;
    }

    float sin(float x) {
        float t = wrapPi(x);
        if ((t > piDiv2))
        {
            t = (pi - t);
        }
        if ((t < (0 - piDiv2)))
        {
            t = ((0 - pi) - t);
        }
        const float t2 = (t * t);
        float term = t;
        float sum = t;
        float k = 1;
        while ((k < 10))
        {
            term = (((0 - term) * t2) / ((2 * k) * ((2 * k) + 1)));
            sum = (sum + term);
            k = (k + 1);
        }
        return sum;
    }

    float cos(float x) {
        return sin((x + piDiv2));
    }

    float tan(float x) {
        const float c = cos(x);
        if ((abs(c) <= epsilon))
        {
            return 0;
        }
        return (sin(x) / c);
    }


    // Generated from eokas module: eokas.math.vector
    struct Vec2 {
        float x = 0;
        float y = 0;
        Vec2 neg() const {
            return Vec2{.x = (0 - (*this).x), .y = (0 - (*this).y)};
        }
        Vec2 add(Vec2 rhs) const {
            return Vec2{.x = ((*this).x + rhs.x), .y = ((*this).y + rhs.y)};
        }
        Vec2 sub(Vec2 rhs) const {
            return Vec2{.x = ((*this).x - rhs.x), .y = ((*this).y - rhs.y)};
        }
        Vec2 mul(Vec2 rhs) const {
            return Vec2{.x = ((*this).x * rhs.x), .y = ((*this).y * rhs.y)};
        }
        Vec2 scale(float t) const {
            return Vec2{.x = ((*this).x * t), .y = ((*this).y * t)};
        }
        float dot(Vec2 rhs) const {
            return (((*this).x * rhs.x) + ((*this).y * rhs.y));
        }
        float sqrMagnitude() const {
            return (((*this).x * (*this).x) + ((*this).y * (*this).y));
        }
        float magnitude() const {
            return sqrt((*this).sqrMagnitude());
        }
        Vec2 normalized() const {
            const float len = (*this).magnitude();
            if ((len <= epsilon))
            {
                return Vec2{};
            }
            return (*this).scale((1 / len));
        }
        bool equals(Vec2 rhs) const {
            return ((abs(((*this).x - rhs.x)) <= epsilon) && (abs(((*this).y - rhs.y)) <= epsilon));
        }
    };

    struct Vec3 {
        float x = 0;
        float y = 0;
        float z = 0;
        Vec3 neg() const {
            return Vec3{.x = (0 - (*this).x), .y = (0 - (*this).y), .z = (0 - (*this).z)};
        }
        Vec3 add(Vec3 rhs) const {
            return Vec3{.x = ((*this).x + rhs.x), .y = ((*this).y + rhs.y), .z = ((*this).z + rhs.z)};
        }
        Vec3 sub(Vec3 rhs) const {
            return Vec3{.x = ((*this).x - rhs.x), .y = ((*this).y - rhs.y), .z = ((*this).z - rhs.z)};
        }
        Vec3 mul(Vec3 rhs) const {
            return Vec3{.x = ((*this).x * rhs.x), .y = ((*this).y * rhs.y), .z = ((*this).z * rhs.z)};
        }
        Vec3 scale(float t) const {
            return Vec3{.x = ((*this).x * t), .y = ((*this).y * t), .z = ((*this).z * t)};
        }
        float dot(Vec3 rhs) const {
            return ((((*this).x * rhs.x) + ((*this).y * rhs.y)) + ((*this).z * rhs.z));
        }
        Vec3 cross(Vec3 rhs) const {
            return Vec3{.x = (((*this).y * rhs.z) - ((*this).z * rhs.y)), .y = (((*this).z * rhs.x) - ((*this).x * rhs.z)), .z = (((*this).x * rhs.y) - ((*this).y * rhs.x))};
        }
        float sqrMagnitude() const {
            return ((((*this).x * (*this).x) + ((*this).y * (*this).y)) + ((*this).z * (*this).z));
        }
        float magnitude() const {
            return sqrt((*this).sqrMagnitude());
        }
        Vec3 normalized() const {
            const float len = (*this).magnitude();
            if ((len <= epsilon))
            {
                return Vec3{};
            }
            return (*this).scale((1 / len));
        }
        bool equals(Vec3 rhs) const {
            return (((abs(((*this).x - rhs.x)) <= epsilon) && (abs(((*this).y - rhs.y)) <= epsilon)) && (abs(((*this).z - rhs.z)) <= epsilon));
        }
    };

    struct Vec4 {
        float x = 0;
        float y = 0;
        float z = 0;
        float w = 0;
        Vec4 neg() const {
            return Vec4{.x = (0 - (*this).x), .y = (0 - (*this).y), .z = (0 - (*this).z), .w = (0 - (*this).w)};
        }
        Vec4 add(Vec4 rhs) const {
            return Vec4{.x = ((*this).x + rhs.x), .y = ((*this).y + rhs.y), .z = ((*this).z + rhs.z), .w = ((*this).w + rhs.w)};
        }
        Vec4 sub(Vec4 rhs) const {
            return Vec4{.x = ((*this).x - rhs.x), .y = ((*this).y - rhs.y), .z = ((*this).z - rhs.z), .w = ((*this).w - rhs.w)};
        }
        Vec4 mul(Vec4 rhs) const {
            return Vec4{.x = ((*this).x * rhs.x), .y = ((*this).y * rhs.y), .z = ((*this).z * rhs.z), .w = ((*this).w * rhs.w)};
        }
        Vec4 scale(float t) const {
            return Vec4{.x = ((*this).x * t), .y = ((*this).y * t), .z = ((*this).z * t), .w = ((*this).w * t)};
        }
        float dot(Vec4 rhs) const {
            return (((((*this).x * rhs.x) + ((*this).y * rhs.y)) + ((*this).z * rhs.z)) + ((*this).w * rhs.w));
        }
        float sqrMagnitude() const {
            return (((((*this).x * (*this).x) + ((*this).y * (*this).y)) + ((*this).z * (*this).z)) + ((*this).w * (*this).w));
        }
        float magnitude() const {
            return sqrt((*this).sqrMagnitude());
        }
        Vec4 normalized() const {
            const float len = (*this).magnitude();
            if ((len <= epsilon))
            {
                return Vec4{};
            }
            return (*this).scale((1 / len));
        }
        bool equals(Vec4 rhs) const {
            return ((((abs(((*this).x - rhs.x)) <= epsilon) && (abs(((*this).y - rhs.y)) <= epsilon)) && (abs(((*this).z - rhs.z)) <= epsilon)) && (abs(((*this).w - rhs.w)) <= epsilon));
        }
    };

    const Vec2 vec2Zero = Vec2{};

    const Vec2 vec2One = Vec2{.x = 1, .y = 1};

    const Vec2 vec2Right = Vec2{.x = 1, .y = 0};

    const Vec2 vec2Up = Vec2{.x = 0, .y = 1};

    const Vec3 vec3Zero = Vec3{};

    const Vec3 vec3One = Vec3{.x = 1, .y = 1, .z = 1};

    const Vec3 vec3Right = Vec3{.x = 1, .y = 0, .z = 0};

    const Vec3 vec3Up = Vec3{.x = 0, .y = 1, .z = 0};

    const Vec3 vec3Forward = Vec3{.x = 0, .y = 0, .z = 1};

    const Vec4 vec4Zero = Vec4{};

    const Vec4 vec4One = Vec4{.x = 1, .y = 1, .z = 1, .w = 1};


    // Generated from eokas module: eokas.math.matrix
    float det3(float a00, float a01, float a02, float a10, float a11, float a12, float a20, float a21, float a22) {
        return (((a00 * ((a11 * a22) - (a12 * a21))) - (a01 * ((a10 * a22) - (a12 * a20)))) + (a02 * ((a10 * a21) - (a11 * a20))));
    }

    struct Mat2 {
        float m00 = 0;
        float m01 = 0;
        float m10 = 0;
        float m11 = 0;
        Mat2 add(Mat2 rhs) const {
            return Mat2{.m00 = ((*this).m00 + rhs.m00), .m01 = ((*this).m01 + rhs.m01), .m10 = ((*this).m10 + rhs.m10), .m11 = ((*this).m11 + rhs.m11)};
        }
        Mat2 sub(Mat2 rhs) const {
            return Mat2{.m00 = ((*this).m00 - rhs.m00), .m01 = ((*this).m01 - rhs.m01), .m10 = ((*this).m10 - rhs.m10), .m11 = ((*this).m11 - rhs.m11)};
        }
        Mat2 mul(Mat2 rhs) const {
            return Mat2{.m00 = (((*this).m00 * rhs.m00) + ((*this).m01 * rhs.m10)), .m01 = (((*this).m00 * rhs.m01) + ((*this).m01 * rhs.m11)), .m10 = (((*this).m10 * rhs.m00) + ((*this).m11 * rhs.m10)), .m11 = (((*this).m10 * rhs.m01) + ((*this).m11 * rhs.m11))};
        }
        Mat2 scale(float t) const {
            return Mat2{.m00 = ((*this).m00 * t), .m01 = ((*this).m01 * t), .m10 = ((*this).m10 * t), .m11 = ((*this).m11 * t)};
        }
        Mat2 transpose() const {
            return Mat2{.m00 = (*this).m00, .m01 = (*this).m10, .m10 = (*this).m01, .m11 = (*this).m11};
        }
        float determinant() const {
            return (((*this).m00 * (*this).m11) - ((*this).m01 * (*this).m10));
        }
        Mat2 inverse() const {
            const float det = (*this).determinant();
            if ((abs(det) <= epsilon))
            {
                return Mat2{};
            }
            const float inv = (1 / det);
            return Mat2{.m00 = ((*this).m11 * inv), .m01 = ((0 - (*this).m01) * inv), .m10 = ((0 - (*this).m10) * inv), .m11 = ((*this).m00 * inv)};
        }
        bool equals(Mat2 rhs) const {
            return ((((abs(((*this).m00 - rhs.m00)) <= epsilon) && (abs(((*this).m01 - rhs.m01)) <= epsilon)) && (abs(((*this).m10 - rhs.m10)) <= epsilon)) && (abs(((*this).m11 - rhs.m11)) <= epsilon));
        }
    };

    struct Mat3 {
        float m00 = 0;
        float m01 = 0;
        float m02 = 0;
        float m10 = 0;
        float m11 = 0;
        float m12 = 0;
        float m20 = 0;
        float m21 = 0;
        float m22 = 0;
        Mat3 add(Mat3 rhs) const {
            return Mat3{.m00 = ((*this).m00 + rhs.m00), .m01 = ((*this).m01 + rhs.m01), .m02 = ((*this).m02 + rhs.m02), .m10 = ((*this).m10 + rhs.m10), .m11 = ((*this).m11 + rhs.m11), .m12 = ((*this).m12 + rhs.m12), .m20 = ((*this).m20 + rhs.m20), .m21 = ((*this).m21 + rhs.m21), .m22 = ((*this).m22 + rhs.m22)};
        }
        Mat3 sub(Mat3 rhs) const {
            return Mat3{.m00 = ((*this).m00 - rhs.m00), .m01 = ((*this).m01 - rhs.m01), .m02 = ((*this).m02 - rhs.m02), .m10 = ((*this).m10 - rhs.m10), .m11 = ((*this).m11 - rhs.m11), .m12 = ((*this).m12 - rhs.m12), .m20 = ((*this).m20 - rhs.m20), .m21 = ((*this).m21 - rhs.m21), .m22 = ((*this).m22 - rhs.m22)};
        }
        Mat3 mul(Mat3 rhs) const {
            return Mat3{.m00 = ((((*this).m00 * rhs.m00) + ((*this).m01 * rhs.m10)) + ((*this).m02 * rhs.m20)), .m01 = ((((*this).m00 * rhs.m01) + ((*this).m01 * rhs.m11)) + ((*this).m02 * rhs.m21)), .m02 = ((((*this).m00 * rhs.m02) + ((*this).m01 * rhs.m12)) + ((*this).m02 * rhs.m22)), .m10 = ((((*this).m10 * rhs.m00) + ((*this).m11 * rhs.m10)) + ((*this).m12 * rhs.m20)), .m11 = ((((*this).m10 * rhs.m01) + ((*this).m11 * rhs.m11)) + ((*this).m12 * rhs.m21)), .m12 = ((((*this).m10 * rhs.m02) + ((*this).m11 * rhs.m12)) + ((*this).m12 * rhs.m22)), .m20 = ((((*this).m20 * rhs.m00) + ((*this).m21 * rhs.m10)) + ((*this).m22 * rhs.m20)), .m21 = ((((*this).m20 * rhs.m01) + ((*this).m21 * rhs.m11)) + ((*this).m22 * rhs.m21)), .m22 = ((((*this).m20 * rhs.m02) + ((*this).m21 * rhs.m12)) + ((*this).m22 * rhs.m22))};
        }
        Mat3 scale(float t) const {
            return Mat3{.m00 = ((*this).m00 * t), .m01 = ((*this).m01 * t), .m02 = ((*this).m02 * t), .m10 = ((*this).m10 * t), .m11 = ((*this).m11 * t), .m12 = ((*this).m12 * t), .m20 = ((*this).m20 * t), .m21 = ((*this).m21 * t), .m22 = ((*this).m22 * t)};
        }
        Mat3 transpose() const {
            return Mat3{.m00 = (*this).m00, .m01 = (*this).m10, .m02 = (*this).m20, .m10 = (*this).m01, .m11 = (*this).m11, .m12 = (*this).m21, .m20 = (*this).m02, .m21 = (*this).m12, .m22 = (*this).m22};
        }
        float determinant() const {
            return ((((*this).m00 * (((*this).m11 * (*this).m22) - ((*this).m12 * (*this).m21))) - ((*this).m01 * (((*this).m10 * (*this).m22) - ((*this).m12 * (*this).m20)))) + ((*this).m02 * (((*this).m10 * (*this).m21) - ((*this).m11 * (*this).m20))));
        }
        Mat3 inverse() const {
            const float det = (*this).determinant();
            if ((abs(det) <= epsilon))
            {
                return Mat3{};
            }
            const float inv = (1 / det);
            const float c00 = (((*this).m11 * (*this).m22) - ((*this).m12 * (*this).m21));
            const float c01 = (((*this).m02 * (*this).m21) - ((*this).m01 * (*this).m22));
            const float c02 = (((*this).m01 * (*this).m12) - ((*this).m02 * (*this).m11));
            const float c10 = (((*this).m12 * (*this).m20) - ((*this).m10 * (*this).m22));
            const float c11 = (((*this).m00 * (*this).m22) - ((*this).m02 * (*this).m20));
            const float c12 = (((*this).m02 * (*this).m10) - ((*this).m00 * (*this).m12));
            const float c20 = (((*this).m10 * (*this).m21) - ((*this).m11 * (*this).m20));
            const float c21 = (((*this).m01 * (*this).m20) - ((*this).m00 * (*this).m21));
            const float c22 = (((*this).m00 * (*this).m11) - ((*this).m01 * (*this).m10));
            return Mat3{.m00 = (c00 * inv), .m01 = (c01 * inv), .m02 = (c02 * inv), .m10 = (c10 * inv), .m11 = (c11 * inv), .m12 = (c12 * inv), .m20 = (c20 * inv), .m21 = (c21 * inv), .m22 = (c22 * inv)};
        }
        bool equals(Mat3 rhs) const {
            return (((((((((abs(((*this).m00 - rhs.m00)) <= epsilon) && (abs(((*this).m01 - rhs.m01)) <= epsilon)) && (abs(((*this).m02 - rhs.m02)) <= epsilon)) && (abs(((*this).m10 - rhs.m10)) <= epsilon)) && (abs(((*this).m11 - rhs.m11)) <= epsilon)) && (abs(((*this).m12 - rhs.m12)) <= epsilon)) && (abs(((*this).m20 - rhs.m20)) <= epsilon)) && (abs(((*this).m21 - rhs.m21)) <= epsilon)) && (abs(((*this).m22 - rhs.m22)) <= epsilon));
        }
    };

    struct Mat4 {
        float m00 = 0;
        float m01 = 0;
        float m02 = 0;
        float m03 = 0;
        float m10 = 0;
        float m11 = 0;
        float m12 = 0;
        float m13 = 0;
        float m20 = 0;
        float m21 = 0;
        float m22 = 0;
        float m23 = 0;
        float m30 = 0;
        float m31 = 0;
        float m32 = 0;
        float m33 = 0;
        Mat4 add(Mat4 rhs) const {
            return Mat4{.m00 = ((*this).m00 + rhs.m00), .m01 = ((*this).m01 + rhs.m01), .m02 = ((*this).m02 + rhs.m02), .m03 = ((*this).m03 + rhs.m03), .m10 = ((*this).m10 + rhs.m10), .m11 = ((*this).m11 + rhs.m11), .m12 = ((*this).m12 + rhs.m12), .m13 = ((*this).m13 + rhs.m13), .m20 = ((*this).m20 + rhs.m20), .m21 = ((*this).m21 + rhs.m21), .m22 = ((*this).m22 + rhs.m22), .m23 = ((*this).m23 + rhs.m23), .m30 = ((*this).m30 + rhs.m30), .m31 = ((*this).m31 + rhs.m31), .m32 = ((*this).m32 + rhs.m32), .m33 = ((*this).m33 + rhs.m33)};
        }
        Mat4 sub(Mat4 rhs) const {
            return Mat4{.m00 = ((*this).m00 - rhs.m00), .m01 = ((*this).m01 - rhs.m01), .m02 = ((*this).m02 - rhs.m02), .m03 = ((*this).m03 - rhs.m03), .m10 = ((*this).m10 - rhs.m10), .m11 = ((*this).m11 - rhs.m11), .m12 = ((*this).m12 - rhs.m12), .m13 = ((*this).m13 - rhs.m13), .m20 = ((*this).m20 - rhs.m20), .m21 = ((*this).m21 - rhs.m21), .m22 = ((*this).m22 - rhs.m22), .m23 = ((*this).m23 - rhs.m23), .m30 = ((*this).m30 - rhs.m30), .m31 = ((*this).m31 - rhs.m31), .m32 = ((*this).m32 - rhs.m32), .m33 = ((*this).m33 - rhs.m33)};
        }
        Mat4 mul(Mat4 rhs) const {
            return Mat4{.m00 = (((((*this).m00 * rhs.m00) + ((*this).m01 * rhs.m10)) + ((*this).m02 * rhs.m20)) + ((*this).m03 * rhs.m30)), .m01 = (((((*this).m00 * rhs.m01) + ((*this).m01 * rhs.m11)) + ((*this).m02 * rhs.m21)) + ((*this).m03 * rhs.m31)), .m02 = (((((*this).m00 * rhs.m02) + ((*this).m01 * rhs.m12)) + ((*this).m02 * rhs.m22)) + ((*this).m03 * rhs.m32)), .m03 = (((((*this).m00 * rhs.m03) + ((*this).m01 * rhs.m13)) + ((*this).m02 * rhs.m23)) + ((*this).m03 * rhs.m33)), .m10 = (((((*this).m10 * rhs.m00) + ((*this).m11 * rhs.m10)) + ((*this).m12 * rhs.m20)) + ((*this).m13 * rhs.m30)), .m11 = (((((*this).m10 * rhs.m01) + ((*this).m11 * rhs.m11)) + ((*this).m12 * rhs.m21)) + ((*this).m13 * rhs.m31)), .m12 = (((((*this).m10 * rhs.m02) + ((*this).m11 * rhs.m12)) + ((*this).m12 * rhs.m22)) + ((*this).m13 * rhs.m32)), .m13 = (((((*this).m10 * rhs.m03) + ((*this).m11 * rhs.m13)) + ((*this).m12 * rhs.m23)) + ((*this).m13 * rhs.m33)), .m20 = (((((*this).m20 * rhs.m00) + ((*this).m21 * rhs.m10)) + ((*this).m22 * rhs.m20)) + ((*this).m23 * rhs.m30)), .m21 = (((((*this).m20 * rhs.m01) + ((*this).m21 * rhs.m11)) + ((*this).m22 * rhs.m21)) + ((*this).m23 * rhs.m31)), .m22 = (((((*this).m20 * rhs.m02) + ((*this).m21 * rhs.m12)) + ((*this).m22 * rhs.m22)) + ((*this).m23 * rhs.m32)), .m23 = (((((*this).m20 * rhs.m03) + ((*this).m21 * rhs.m13)) + ((*this).m22 * rhs.m23)) + ((*this).m23 * rhs.m33)), .m30 = (((((*this).m30 * rhs.m00) + ((*this).m31 * rhs.m10)) + ((*this).m32 * rhs.m20)) + ((*this).m33 * rhs.m30)), .m31 = (((((*this).m30 * rhs.m01) + ((*this).m31 * rhs.m11)) + ((*this).m32 * rhs.m21)) + ((*this).m33 * rhs.m31)), .m32 = (((((*this).m30 * rhs.m02) + ((*this).m31 * rhs.m12)) + ((*this).m32 * rhs.m22)) + ((*this).m33 * rhs.m32)), .m33 = (((((*this).m30 * rhs.m03) + ((*this).m31 * rhs.m13)) + ((*this).m32 * rhs.m23)) + ((*this).m33 * rhs.m33))};
        }
        Mat4 scale(float t) const {
            return Mat4{.m00 = ((*this).m00 * t), .m01 = ((*this).m01 * t), .m02 = ((*this).m02 * t), .m03 = ((*this).m03 * t), .m10 = ((*this).m10 * t), .m11 = ((*this).m11 * t), .m12 = ((*this).m12 * t), .m13 = ((*this).m13 * t), .m20 = ((*this).m20 * t), .m21 = ((*this).m21 * t), .m22 = ((*this).m22 * t), .m23 = ((*this).m23 * t), .m30 = ((*this).m30 * t), .m31 = ((*this).m31 * t), .m32 = ((*this).m32 * t), .m33 = ((*this).m33 * t)};
        }
        Mat4 transpose() const {
            return Mat4{.m00 = (*this).m00, .m01 = (*this).m10, .m02 = (*this).m20, .m03 = (*this).m30, .m10 = (*this).m01, .m11 = (*this).m11, .m12 = (*this).m21, .m13 = (*this).m31, .m20 = (*this).m02, .m21 = (*this).m12, .m22 = (*this).m22, .m23 = (*this).m32, .m30 = (*this).m03, .m31 = (*this).m13, .m32 = (*this).m23, .m33 = (*this).m33};
        }
        float determinant() const {
            const float a00 = (*this).m00;
            const float a01 = (*this).m01;
            const float a02 = (*this).m02;
            const float a03 = (*this).m03;
            const float a10 = (*this).m10;
            const float a11 = (*this).m11;
            const float a12 = (*this).m12;
            const float a13 = (*this).m13;
            const float a20 = (*this).m20;
            const float a21 = (*this).m21;
            const float a22 = (*this).m22;
            const float a23 = (*this).m23;
            const float a30 = (*this).m30;
            const float a31 = (*this).m31;
            const float a32 = (*this).m32;
            const float a33 = (*this).m33;
            return ((((a00 * det3(a11, a12, a13, a21, a22, a23, a31, a32, a33)) - (a01 * det3(a10, a12, a13, a20, a22, a23, a30, a32, a33))) + (a02 * det3(a10, a11, a13, a20, a21, a23, a30, a31, a33))) - (a03 * det3(a10, a11, a12, a20, a21, a22, a30, a31, a32)));
        }
        Mat4 inverse() const {
            const float det = (*this).determinant();
            if ((abs(det) <= epsilon))
            {
                return Mat4{};
            }
            const float inv = (1 / det);
            const float a00 = (*this).m00;
            const float a01 = (*this).m01;
            const float a02 = (*this).m02;
            const float a03 = (*this).m03;
            const float a10 = (*this).m10;
            const float a11 = (*this).m11;
            const float a12 = (*this).m12;
            const float a13 = (*this).m13;
            const float a20 = (*this).m20;
            const float a21 = (*this).m21;
            const float a22 = (*this).m22;
            const float a23 = (*this).m23;
            const float a30 = (*this).m30;
            const float a31 = (*this).m31;
            const float a32 = (*this).m32;
            const float a33 = (*this).m33;
            return Mat4{.m00 = (det3(a11, a12, a13, a21, a22, a23, a31, a32, a33) * inv), .m01 = ((0 - det3(a01, a02, a03, a21, a22, a23, a31, a32, a33)) * inv), .m02 = (det3(a01, a02, a03, a11, a12, a13, a31, a32, a33) * inv), .m03 = ((0 - det3(a01, a02, a03, a11, a12, a13, a21, a22, a23)) * inv), .m10 = ((0 - det3(a10, a12, a13, a20, a22, a23, a30, a32, a33)) * inv), .m11 = (det3(a00, a02, a03, a20, a22, a23, a30, a32, a33) * inv), .m12 = ((0 - det3(a00, a02, a03, a10, a12, a13, a30, a32, a33)) * inv), .m13 = (det3(a00, a02, a03, a10, a12, a13, a20, a22, a23) * inv), .m20 = (det3(a10, a11, a13, a20, a21, a23, a30, a31, a33) * inv), .m21 = ((0 - det3(a00, a01, a03, a20, a21, a23, a30, a31, a33)) * inv), .m22 = (det3(a00, a01, a03, a10, a11, a13, a30, a31, a33) * inv), .m23 = ((0 - det3(a00, a01, a03, a10, a11, a13, a20, a21, a23)) * inv), .m30 = ((0 - det3(a10, a11, a12, a20, a21, a22, a30, a31, a32)) * inv), .m31 = (det3(a00, a01, a02, a20, a21, a22, a30, a31, a32) * inv), .m32 = ((0 - det3(a00, a01, a02, a10, a11, a12, a30, a31, a32)) * inv), .m33 = (det3(a00, a01, a02, a10, a11, a12, a20, a21, a22) * inv)};
        }
        bool equals(Mat4 rhs) const {
            return ((((((((((((((((abs(((*this).m00 - rhs.m00)) <= epsilon) && (abs(((*this).m01 - rhs.m01)) <= epsilon)) && (abs(((*this).m02 - rhs.m02)) <= epsilon)) && (abs(((*this).m03 - rhs.m03)) <= epsilon)) && (abs(((*this).m10 - rhs.m10)) <= epsilon)) && (abs(((*this).m11 - rhs.m11)) <= epsilon)) && (abs(((*this).m12 - rhs.m12)) <= epsilon)) && (abs(((*this).m13 - rhs.m13)) <= epsilon)) && (abs(((*this).m20 - rhs.m20)) <= epsilon)) && (abs(((*this).m21 - rhs.m21)) <= epsilon)) && (abs(((*this).m22 - rhs.m22)) <= epsilon)) && (abs(((*this).m23 - rhs.m23)) <= epsilon)) && (abs(((*this).m30 - rhs.m30)) <= epsilon)) && (abs(((*this).m31 - rhs.m31)) <= epsilon)) && (abs(((*this).m32 - rhs.m32)) <= epsilon)) && (abs(((*this).m33 - rhs.m33)) <= epsilon));
        }
    };

    Mat2 mat2Identity() {
        return Mat2{.m00 = 1, .m01 = 0, .m10 = 0, .m11 = 1};
    }

    Mat3 mat3Identity() {
        return Mat3{.m00 = 1, .m01 = 0, .m02 = 0, .m10 = 0, .m11 = 1, .m12 = 0, .m20 = 0, .m21 = 0, .m22 = 1};
    }

    Mat4 mat4Identity() {
        return Mat4{.m00 = 1, .m01 = 0, .m02 = 0, .m03 = 0, .m10 = 0, .m11 = 1, .m12 = 0, .m13 = 0, .m20 = 0, .m21 = 0, .m22 = 1, .m23 = 0, .m30 = 0, .m31 = 0, .m32 = 0, .m33 = 1};
    }

    Mat3 mat3Translate(Vec2 dir) {
        Mat3 m = mat3Identity();
        m.m20 = dir.x;
        m.m21 = dir.y;
        return m;
    }

    Mat3 mat3Rotate(float angle) {
        const float c = cos(angle);
        const float s = sin(angle);
        Mat3 m = mat3Identity();
        m.m00 = c;
        m.m01 = s;
        m.m10 = (0 - s);
        m.m11 = c;
        return m;
    }

    Mat3 mat3Scale(Vec2 scale) {
        Mat3 m = mat3Identity();
        m.m00 = scale.x;
        m.m11 = scale.y;
        return m;
    }

    Mat4 mat4Translate(Vec3 dir) {
        Mat4 m = mat4Identity();
        m.m30 = dir.x;
        m.m31 = dir.y;
        m.m32 = dir.z;
        return m;
    }

    Mat4 mat4RotateAxis(Vec3 axis, float angle) {
        const Vec3 n = axis.normalized();
        const float c = cos(angle);
        const float s = sin(angle);
        const float t = (1 - c);
        Mat4 m = mat4Identity();
        m.m00 = (((n.x * n.x) * t) + c);
        m.m01 = (((n.x * n.y) * t) + (n.z * s));
        m.m02 = (((n.x * n.z) * t) - (n.y * s));
        m.m10 = (((n.y * n.x) * t) - (n.z * s));
        m.m11 = (((n.y * n.y) * t) + c);
        m.m12 = (((n.y * n.z) * t) + (n.x * s));
        m.m20 = (((n.z * n.x) * t) + (n.y * s));
        m.m21 = (((n.z * n.y) * t) - (n.x * s));
        m.m22 = (((n.z * n.z) * t) + c);
        return m;
    }

    Mat4 mat4Scale(Vec3 scale) {
        Mat4 m = mat4Identity();
        m.m00 = scale.x;
        m.m11 = scale.y;
        m.m22 = scale.z;
        return m;
    }

    Vec4 mat4MulVec(Vec4 v, Mat4 m) {
        return Vec4{.x = ((((v.x * m.m00) + (v.y * m.m10)) + (v.z * m.m20)) + (v.w * m.m30)), .y = ((((v.x * m.m01) + (v.y * m.m11)) + (v.z * m.m21)) + (v.w * m.m31)), .z = ((((v.x * m.m02) + (v.y * m.m12)) + (v.z * m.m22)) + (v.w * m.m32)), .w = ((((v.x * m.m03) + (v.y * m.m13)) + (v.z * m.m23)) + (v.w * m.m33))};
    }


    // Generated from eokas module: eokas.math.quat
    struct Quat {
        float x = 0;
        float y = 0;
        float z = 0;
        float w = 1;
        Quat add(Quat rhs) const {
            return Quat{.x = ((*this).x + rhs.x), .y = ((*this).y + rhs.y), .z = ((*this).z + rhs.z), .w = ((*this).w + rhs.w)};
        }
        Quat mul(Quat rhs) const {
            return Quat{.x = (((((*this).w * rhs.x) + ((*this).x * rhs.w)) + ((*this).y * rhs.z)) - ((*this).z * rhs.y)), .y = (((((*this).w * rhs.y) - ((*this).x * rhs.z)) + ((*this).y * rhs.w)) + ((*this).z * rhs.x)), .z = (((((*this).w * rhs.z) + ((*this).x * rhs.y)) - ((*this).y * rhs.x)) + ((*this).z * rhs.w)), .w = (((((*this).w * rhs.w) - ((*this).x * rhs.x)) - ((*this).y * rhs.y)) - ((*this).z * rhs.z))};
        }
        Quat conjugate() const {
            return Quat{.x = (0 - (*this).x), .y = (0 - (*this).y), .z = (0 - (*this).z), .w = (*this).w};
        }
        float sqrMagnitude() const {
            return (((((*this).x * (*this).x) + ((*this).y * (*this).y)) + ((*this).z * (*this).z)) + ((*this).w * (*this).w));
        }
        float magnitude() const {
            return sqrt((*this).sqrMagnitude());
        }
        Quat inverse() const {
            const float mag = (*this).magnitude();
            if ((mag <= epsilon))
            {
                return Quat{};
            }
            const float inv = (1 / mag);
            return Quat{.x = ((0 - (*this).x) * inv), .y = ((0 - (*this).y) * inv), .z = ((0 - (*this).z) * inv), .w = ((*this).w * inv)};
        }
        bool equals(Quat rhs) const {
            return ((((abs(((*this).x - rhs.x)) <= epsilon) && (abs(((*this).y - rhs.y)) <= epsilon)) && (abs(((*this).z - rhs.z)) <= epsilon)) && (abs(((*this).w - rhs.w)) <= epsilon));
        }
    };

    Quat quatIdentity() {
        return Quat{};
    }

    Quat quatAxisAngle(Vec3 axis, float angle) {
        const Vec3 n = axis.normalized();
        const float half = (angle * 0.5);
        const float s = sin(half);
        return Quat{.x = (n.x * s), .y = (n.y * s), .z = (n.z * s), .w = cos(half)};
    }

    Vec3 quatRotateVec3(Quat q, Vec3 v) {
        const Quat p = Quat{.x = v.x, .y = v.y, .z = v.z, .w = 0};
        const Quat r = q.mul(p).mul(q.conjugate());
        return Vec3{.x = r.x, .y = r.y, .z = r.z};
    }


    // Generated from eokas module: app.main
    bool almostEq(float a, float b) {
        const float d = (a - b);
        return (abs(d) <= 0.001);
    }

    std::int32_t testScalar() {
        if ((!almostEq(min(3, 7), 3)))
        {
            return 101LL;
        }
        if ((!almostEq(max(3, 7), 7)))
        {
            return 102LL;
        }
        if ((!almostEq(clamp(5, 0, 3), 3)))
        {
            return 103LL;
        }
        if ((!almostEq(clamp((-1), 0, 3), 0)))
        {
            return 104LL;
        }
        if ((!almostEq(lerp(0, 10, 0.25), 2.5)))
        {
            return 105LL;
        }
        if ((!almostEq(sqrt(25), 5)))
        {
            return 106LL;
        }
        if ((!almostEq(sin(0), 0)))
        {
            return 107LL;
        }
        if ((!almostEq(cos(0), 1)))
        {
            return 108LL;
        }
        if ((!almostEq(cos(pi), (-1))))
        {
            return 109LL;
        }
        if ((!almostEq(radianToAngle(pi), 180)))
        {
            return 110LL;
        }
        if ((!almostEq(angleToRadian(180), pi)))
        {
            return 111LL;
        }
        if ((!almostEq(abs((-4)), 4)))
        {
            return 112LL;
        }
        if ((!almostEq(tan(0), 0)))
        {
            return 113LL;
        }
        if ((!almostEq(sin(pi), 0)))
        {
            return 114LL;
        }
        if ((!almostEq(sin(piDiv2), 1)))
        {
            return 115LL;
        }
        return 0LL;
    }

    std::int32_t testVec2() {
        const Vec2 a = Vec2{.x = 3, .y = 4};
        if ((!almostEq(a.sqrMagnitude(), 25)))
        {
            return 201LL;
        }
        if ((!almostEq(a.magnitude(), 5)))
        {
            return 202LL;
        }
        const Vec2 s = Vec2{.x = 1, .y = 2}.add(Vec2{.x = 3, .y = 4});
        if ((!s.equals(Vec2{.x = 4, .y = 6})))
        {
            return 203LL;
        }
        const Vec2 d = Vec2{.x = 4, .y = 6}.sub(Vec2{.x = 1, .y = 2});
        if ((!d.equals(Vec2{.x = 3, .y = 4})))
        {
            return 204LL;
        }
        const Vec2 p = Vec2{.x = 2, .y = 3}.mul(Vec2{.x = 4, .y = 5});
        if ((!p.equals(Vec2{.x = 8, .y = 15})))
        {
            return 205LL;
        }
        if ((!almostEq(vec2Right.dot(vec2Up), 0)))
        {
            return 206LL;
        }
        if ((!Vec2{.x = 1, .y = (-2)}.neg().equals(Vec2{.x = (-1), .y = 2})))
        {
            return 207LL;
        }
        if ((!Vec2{.x = 1, .y = 2}.scale(3).equals(Vec2{.x = 3, .y = 6})))
        {
            return 208LL;
        }
        const Vec2 n = a.normalized();
        if ((!almostEq(n.magnitude(), 1)))
        {
            return 209LL;
        }
        if ((!vec2Zero.equals(Vec2{})))
        {
            return 210LL;
        }
        if ((!vec2One.equals(Vec2{.x = 1, .y = 1})))
        {
            return 211LL;
        }
        return 0LL;
    }

    std::int32_t testVec3() {
        const Vec3 crossed = vec3Right.cross(vec3Up);
        if ((!crossed.equals(vec3Forward)))
        {
            return 301LL;
        }
        const Vec3 s = Vec3{.x = 1, .y = 2, .z = 3}.add(Vec3{.x = 4, .y = 5, .z = 6});
        if ((!s.equals(Vec3{.x = 5, .y = 7, .z = 9})))
        {
            return 302LL;
        }
        const Vec3 v = Vec3{.x = 0, .y = 3, .z = 4};
        if ((!almostEq(v.magnitude(), 5)))
        {
            return 303LL;
        }
        if ((!almostEq(vec3Right.dot(vec3Up), 0)))
        {
            return 304LL;
        }
        const Vec3 n = v.normalized();
        if ((!almostEq(n.magnitude(), 1)))
        {
            return 305LL;
        }
        if ((!vec3One.equals(Vec3{.x = 1, .y = 1, .z = 1})))
        {
            return 306LL;
        }
        return 0LL;
    }

    std::int32_t testVec4() {
        const Vec4 s = Vec4{.x = 1, .y = 2, .z = 3, .w = 4}.add(Vec4{.x = 4, .y = 3, .z = 2, .w = 1});
        if ((!s.equals(Vec4{.x = 5, .y = 5, .z = 5, .w = 5})))
        {
            return 401LL;
        }
        if ((!almostEq(Vec4{.x = 1, .y = 0, .z = 0, .w = 0}.dot(Vec4{.x = 0, .y = 1, .z = 0, .w = 0}), 0)))
        {
            return 402LL;
        }
        const Vec4 v = Vec4{.x = 0, .y = 0, .z = 3, .w = 4};
        if ((!almostEq(v.magnitude(), 5)))
        {
            return 403LL;
        }
        if ((!vec4One.equals(Vec4{.x = 1, .y = 1, .z = 1, .w = 1})))
        {
            return 404LL;
        }
        return 0LL;
    }

    std::int32_t testMatrix() {
        const Mat2 i2 = mat2Identity();
        const Mat2 a2 = Mat2{.m00 = 1, .m01 = 2, .m10 = 3, .m11 = 4};
        if ((!i2.mul(a2).equals(a2)))
        {
            return 501LL;
        }
        const Mat2 t2 = a2.transpose();
        if ((!t2.equals(Mat2{.m00 = 1, .m01 = 3, .m10 = 2, .m11 = 4})))
        {
            return 502LL;
        }
        const Mat2 d = Mat2{.m00 = 4, .m01 = 0, .m10 = 0, .m11 = 2};
        if ((!almostEq(d.determinant(), 8)))
        {
            return 503LL;
        }
        const Mat2 inv2 = d.inverse();
        if ((!inv2.equals(Mat2{.m00 = 0.25, .m01 = 0, .m10 = 0, .m11 = 0.5})))
        {
            return 504LL;
        }
        if ((!d.mul(inv2).equals(mat2Identity())))
        {
            return 505LL;
        }
        const Mat3 i3 = mat3Identity();
        const Mat3 a3 = Mat3{.m00 = 1, .m01 = 2, .m02 = 0, .m10 = 0, .m11 = 1, .m12 = 0, .m20 = 0, .m21 = 0, .m22 = 1};
        if ((!i3.mul(a3).equals(a3)))
        {
            return 506LL;
        }
        const Mat3 t3 = a3.transpose();
        if (((!almostEq(t3.m01, 0)) || (!almostEq(t3.m10, 2))))
        {
            return 507LL;
        }
        const Mat3 inv3 = a3.inverse();
        if ((!a3.mul(inv3).equals(mat3Identity())))
        {
            return 508LL;
        }
        const Mat4 i4 = mat4Identity();
        const Vec4 p = Vec4{.x = 1, .y = 2, .z = 3, .w = 1};
        const Vec4 idp = mat4MulVec(p, i4);
        if ((!idp.equals(p)))
        {
            return 509LL;
        }
        const Mat4 tr = mat4Translate(Vec3{.x = 10, .y = 20, .z = 30});
        const Vec4 tp = mat4MulVec(p, tr);
        if (((((!almostEq(tp.x, 11)) || (!almostEq(tp.y, 22))) || (!almostEq(tp.z, 33))) || (!almostEq(tp.w, 1))))
        {
            return 510LL;
        }
        const Mat4 sc = mat4Scale(Vec3{.x = 2, .y = 3, .z = 4});
        const Vec4 sp = mat4MulVec(Vec4{.x = 1, .y = 1, .z = 1, .w = 1}, sc);
        if ((((!almostEq(sp.x, 2)) || (!almostEq(sp.y, 3))) || (!almostEq(sp.z, 4))))
        {
            return 511LL;
        }
        return 0LL;
    }

    std::int32_t testQuat() {
        const Quat id = quatIdentity();
        if (((((!almostEq(id.x, 0)) || (!almostEq(id.y, 0))) || (!almostEq(id.z, 0))) || (!almostEq(id.w, 1))))
        {
            return 601LL;
        }
        const Quat c = id.conjugate();
        if ((!c.equals(id)))
        {
            return 602LL;
        }
        const Quat q = quatAxisAngle(vec3Forward, angleToRadian(90));
        const Vec3 rotated = quatRotateVec3(q, vec3Right);
        if ((!rotated.equals(vec3Up)))
        {
            return 603LL;
        }
        const Quat qid = q.mul(quatIdentity());
        if ((!qid.equals(q)))
        {
            return 604LL;
        }
        const float mag = q.magnitude();
        if ((!almostEq(mag, 1)))
        {
            return 605LL;
        }
        return 0LL;
    }

    std::int32_t eokas_entry(const std::vector<std::string>& args) {
        const std::int32_t s = testScalar();
        if ((s != 0LL))
        {
            return s;
        }
        const std::int32_t v2 = testVec2();
        if ((v2 != 0LL))
        {
            return v2;
        }
        const std::int32_t v3 = testVec3();
        if ((v3 != 0LL))
        {
            return v3;
        }
        const std::int32_t v4 = testVec4();
        if ((v4 != 0LL))
        {
            return v4;
        }
        const std::int32_t m = testMatrix();
        if ((m != 0LL))
        {
            return m;
        }
        const std::int32_t q = testQuat();
        if ((q != 0LL))
        {
            return q;
        }
        return 0LL;
        return 0;
    }


} // namespace eokas_rt

int main(int argc, char** argv) {
    std::vector<std::string> args;
    for (int i = 1; i < argc; ++i)
        args.emplace_back(argv[i]);
    return static_cast<int>(eokas_rt::eokas_entry(args));
}

