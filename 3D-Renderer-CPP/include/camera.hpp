#ifndef CAMERA_HPP
#define CAMERA_HPP

#include "matrix.hpp"

class Camera {
private:
    double cameraZ;
    double fovY;
    double aspectRatio;
    double nearPlane;
    double farPlane;

public:
    Camera(double cameraZ, double fovY, double aspectRatio, double nearPlane, double farPlane);

    Mat4 getViewMatrix() const;

    Mat4 getProjectionMatrix() const;

    Vec4 getViewDirection() const;

    Vec4 getPosition() const;
};

#endif