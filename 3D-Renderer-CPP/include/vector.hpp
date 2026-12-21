#ifndef VECTOR_HPP
#define VECTOR_HPP

struct Vec4 {
    double x;
    double y;
    double z;
    double w;
};

Vec4 add(Vec4 first, Vec4 second);
Vec4 subtract(Vec4 first, Vec4 second);
Vec4 multiply(Vec4 vector, double number);
double dot(Vec4 first, Vec4 second);
Vec4 cross(Vec4 first, Vec4 second);
double length(Vec4   vector);
Vec4 normalize(Vec4 vector);

#endif
