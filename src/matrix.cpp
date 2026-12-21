#include "matrix.hpp"

#include <cmath>

Mat4 identityMatrix() {
    Mat4 result{};

    for (int row = 0; row < 4; row++) {
        result.values[row][row] = 1.0;
    }

    return result;
}

Mat4 rotationY(double angle) {
    Mat4 result = identityMatrix();

    double cosine = std::cos(angle);
    double sine = std::sin(angle);

    result.values[0][0] = cosine;
    result.values[0][2] = sine;
    result.values[2][0] = -sine;
    result.values[2][2] = cosine;

    return result;
}

Mat4 multiply(Mat4 first, Mat4 second) {
    Mat4 result{};

    for (int row = 0; row < 4; row++) {
        for (int column = 0; column < 4; column++) {
            for (int index = 0; index < 4; index++) {
                result.values[row][column] += first.values[row][index] * second.values[index][column];
            }
        }
    }

    return result;
}

Vec4 multiply(Mat4 matrix, Vec4 vector) {
    Vec4 result{};

    double coordinates[4] = {vector.x, vector.y, vector.z, vector.w};
    double output[4] = {};

    for (int row = 0; row < 4; row++) {
        for (int column = 0; column < 4; column++) {
            output[row] += matrix.values[row][column] * coordinates[column];
        }
    }

    result.x = output[0];
    result.y = output[1];
    result.z = output[2];
    result.w = output[3];

    return result;
}

Mat4 rotationZ(double angle) {
    Mat4 result = identityMatrix();

    result.values[0][0] = std::cos(angle);
    result.values[0][1] = -std::sin(angle);
    result.values[1][0] = std::sin(angle);
    result.values[1][1] = std::cos(angle);

    return result;
}

Mat4 rotationX(double angle) {
    Mat4 result = identityMatrix();

    result.values[1][1] = cos(angle);
    result.values[1][2] = -sin(angle);
    result.values[2][1] = sin(angle);
    result.values[2][2] = cos(angle);

    return result;
}