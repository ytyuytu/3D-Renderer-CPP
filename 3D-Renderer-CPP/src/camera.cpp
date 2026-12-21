#include "camera.hpp"

#include <cmath>
#include <stdexcept>

Camera::Camera(double cameraZ,double fovY,double aspectRatio,double nearPlane,double farPlane) {
    if (aspectRatio <= 0.0 ||nearPlane <= 0.0 ||farPlane <= nearPlane ||fovY <= 0.0 ||fovY >= 3.14159265358979323846) {
        throw std::invalid_argument("Invalid camera parameters");
    }
    this->cameraZ = cameraZ;
    this->fovY = fovY;
    this->aspectRatio = aspectRatio;
    this->nearPlane = nearPlane;
    this->farPlane = farPlane;
}

Mat4 Camera::getViewMatrix() const {
    Mat4 result = identityMatrix();

    result.values[2][3] = -cameraZ;

    return result;
}

Mat4 Camera::getProjectionMatrix() const {
    Mat4 result{};

    double scale = 1.0 / (std::sin(fovY / 2.0) / std::cos(fovY / 2.0));

    result.values[0][0] = scale / aspectRatio;
    result.values[1][1] = scale;
    result.values[2][2] = (farPlane + nearPlane) / (nearPlane - farPlane);
    result.values[2][3] = (2.0 * farPlane * nearPlane) / (nearPlane - farPlane);
    result.values[3][2] = -1.0;

    return result;
}


Vec4 Camera::getViewDirection() const {
    return { 0.0, 0.0, 1.0, 0.0 };
}


Vec4 Camera::getPosition() const {
	return { 0.0, 0.0, cameraZ, 1.0 };
}