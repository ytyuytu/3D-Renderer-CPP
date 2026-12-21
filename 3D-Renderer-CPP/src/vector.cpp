
#include "vector.hpp"

#include <cmath>
#include <stdexcept>

Vec4 add(Vec4 first, Vec4 second) {
    return {
        first.x + second.x,
        first.y + second.y,
        first.z + second.z,
        first.w + second.w
    };
}

Vec4 subtract(Vec4 first, Vec4 second) {
    return {
        first.x - second.x,
        first.y - second.y,
        first.z - second.z,
        first.w - second.w
    };
}

Vec4 multiply(Vec4 vector, double number) {
    return {
        vector.x * number,
        vector.y * number,
        vector.z * number,
        vector.w * number
    };
}

double dot(Vec4 first, Vec4 second) {
    return first.x * second.x +
           first.y * second.y +
           first.z * second.z + 
           first.w * second.w;
}

double length(Vec4 vector) {
    return std::sqrt(
        vector.x * vector.x +
        vector.y * vector.y +
        vector.z * vector.z +
        vector.w * vector.w
    );
}

Vec4 normalize(Vec4 vector) {
    double vectorLength = length(vector);

    if (vectorLength == 0.0) {
        throw std::runtime_error("Cannot normalize a zero vector");
    }

    return {
        vector.x / vectorLength,
        vector.y / vectorLength,
        vector.z / vectorLength,
        vector.w
    };
}

Vec4 cross(Vec4 first, Vec4 second) {
    return {
        first.y * second.z - first.z * second.y,
        first.z * second.x - first.x * second.z,
        first.x * second.y - first.y * second.x,
        0.0
    };
}

