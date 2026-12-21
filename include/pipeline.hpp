#ifndef PIPELINE_HPP
#define PIPELINE_HPP

#include "vector.hpp"
#include "matrix.hpp"
#include "mesh.hpp"


struct ScreenVertex {
    double x;
    double y;
    double z;

    Vec4 worldPosition;
    Vec4 normal;

    double lighting;
};


Mat4 computeMVP(Mat4 model, Mat4 view, Mat4 projection);
bool projectVertex(Vec4 vertex,Mat4 mvp,int imageWidth,int imageHeight,ScreenVertex& result);
double calculateLighting(Vertex vertex, const Light& light, Vec4 cameraPosition, const Material& material);

#endif