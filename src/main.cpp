
#include <iostream>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <string>

#include "vector.hpp"
#include "matrix.hpp"
#include "mesh.hpp"
#include "camera.hpp"
#include "pipeline.hpp"
#include "rasterizer.hpp"
#include "image.hpp"

const double PI = 3.14159265358979323846;

const int IMAGE_WIDTH = 800;
const int IMAGE_HEIGHT = 600;

const double CAMERA_Z = 7.0;
const double FOV_Y = PI / 3.0;
const double NEAR_PLANE = 0.1;
const double FAR_PLANE = 100.0;

const int FRAME_COUNT = 120;
const double ROTATION_SPEED = 2.0 * PI / FRAME_COUNT;

const double TORUS_MAJOR_RADIUS = 2.0;
const double TORUS_MINOR_RADIUS = 0.7;

const int MAJOR_SEGMENTS = 64;
const int MINOR_SEGMENTS = 32;
const bool LIGHTING_MODE_PHONG = true;


const double HEART_SCALE = 4.0;
const double HEART_THICKNESS = 0.5;
const int HEART_SEGMENTS = 100;

int main() {
    Image image(IMAGE_WIDTH, IMAGE_HEIGHT);

    double aspectRatio = static_cast<double>(IMAGE_WIDTH) / IMAGE_HEIGHT;

    Camera camera(CAMERA_Z,FOV_Y,aspectRatio,NEAR_PLANE,FAR_PLANE);

    Material torusMaterial = { 0.2, 0.8, 0.5, 32.0 };

    Material heartMaterial = { 0.2, 0.8, 0.5, 32.0 };

    Mesh mesh = createTorus(TORUS_MAJOR_RADIUS, TORUS_MINOR_RADIUS, MAJOR_SEGMENTS, MINOR_SEGMENTS, torusMaterial);

    Light light = {{0.0, 5.0, 5.0, 1.0}, 0.2, 0.8, 0.5};

    Color objectColor = { 60, 20, 220 };

	LightingContext lightingContext = { light, camera.getPosition(), mesh.getMaterial() };

    const auto& vertices = mesh.getVertices();
    const auto& triangles = mesh.getTriangles();

    for (int frameNumber = 0;frameNumber < FRAME_COUNT;frameNumber++) {

        image.clear({ 0, 0, 0 });
        image.clearDepth();

        double rotationAngle = frameNumber * ROTATION_SPEED;

        Mat4 rotateX = rotationX(rotationAngle * 0.3);
        Mat4 rotateY = rotationY(rotationAngle);
        Mat4 rotateZ = rotationZ(rotationAngle * 0.5);

        Mat4 modelMatrix = multiply(multiply(rotateY, rotateX), rotateZ);

        Mat4 viewMatrix = camera.getViewMatrix();
        Mat4 projectionMatrix = camera.getProjectionMatrix();

        Mat4 mvp = computeMVP(modelMatrix,viewMatrix,projectionMatrix);

		ScreenVertex screen0, screen1, screen2;

        for (const Triangle& triangle : triangles) {
            Vec4 local0 = vertices[triangle.a].position;
            Vec4 local1 = vertices[triangle.b].position;
            Vec4 local2 = vertices[triangle.c].position;

            screen0.worldPosition = multiply(modelMatrix, local0);
            screen1.worldPosition = multiply(modelMatrix, local1);
            screen2.worldPosition = multiply(modelMatrix, local2);

            if (!isFrontFace(screen0.worldPosition, screen1.worldPosition, screen2.worldPosition, camera.getViewDirection())) {
                continue;
            }

            bool visible0 = projectVertex(local0, mvp, IMAGE_WIDTH, IMAGE_HEIGHT, screen0);
            bool visible1 = projectVertex(local1, mvp, IMAGE_WIDTH, IMAGE_HEIGHT, screen1);
            bool visible2 = projectVertex(local2, mvp, IMAGE_WIDTH, IMAGE_HEIGHT, screen2);

            if (!visible0 || !visible1 || !visible2) {
                continue;
            }
            screen0.normal = vertices[triangle.a].normal;
            screen1.normal = vertices[triangle.b].normal;
            screen2.normal = vertices[triangle.c].normal;
            screen0.normal = normalize(multiply(modelMatrix, screen0.normal));
            screen1.normal = normalize(multiply(modelMatrix, screen1.normal));
            screen2.normal = normalize(multiply(modelMatrix, screen2.normal));

            drawTriangle(image, screen0, screen1, screen2, objectColor, LIGHTING_MODE_PHONG, lightingContext);

        }

        std::ostringstream filename;

        filename << "output/frame_"
            << std::setw(4)
            << std::setfill('0')
            << frameNumber
            << ".ppm";

        image.savePPM(filename.str());
    }

    std::cout << "Rendering completed.\n";
    std::cout << "Frames: " << FRAME_COUNT << "\n";
    std::cout << "Vertices: " << mesh.getVertexCount() << "\n";
    std::cout << "Triangles: " << mesh.getTriangleCount() << "\n";


    return 0;
}
