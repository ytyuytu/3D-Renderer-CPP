#ifndef MATRIX_HPP
#define MATRIX_HPP

#include "vector.hpp"

struct Mat4 {
    double values[4][4];
};

Mat4 identityMatrix();
Mat4 rotationY(double angle);
Mat4 multiply(Mat4 first, Mat4 second);
Vec4 multiply(Mat4 matrix, Vec4 vector);
Mat4 rotationZ(double angle);
Mat4 rotationX(double angle);

#endif
