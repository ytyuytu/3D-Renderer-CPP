#include <cmath>

#include "pipeline.hpp"
#include "mesh.hpp"

Mat4 computeMVP(Mat4 model, Mat4 view, Mat4 projection) {
    Mat4 viewModel = multiply(view, model);
    Mat4 mvp = multiply(projection, viewModel);

    return mvp;
}

bool projectVertex(Vec4 vertex,Mat4 mvp,int imageWidth, int imageHeight,ScreenVertex& result) {
    Vec4 projected = multiply(mvp, vertex);

    if (projected.w <= 0.0) {
        return false;
    }

    double ndcX = projected.x / projected.w;
    double ndcY = projected.y / projected.w;
    double ndcZ = projected.z / projected.w;

    result.x = (ndcX + 1.0) * 0.5 * (imageWidth - 1);
    result.y = (1.0 - ndcY) * 0.5 * (imageHeight - 1);
    result.z = ndcZ;

    return true;
}

double calculateLighting(Vertex vertex, const Light& light, Vec4 cameraPosition, const Material& material) {
    double lightDistance;
    double diffuse;
    double specular;
    double lighting;
    double ambient;
    double dotProduct;
    double reflectDotView;

    Vec4 lightDir = subtract(light.position, vertex.position);

    lightDistance = length(lightDir);

    if (lightDistance == 0.0) {
        return material.ambient;
    }

    lightDir = normalize(lightDir);

    Vec4 viewDir = subtract(cameraPosition, vertex.position);
    viewDir = normalize(viewDir);


    ambient = material.ambient * light.ambient;

    dotProduct = dot(vertex.normal, lightDir);

    diffuse = material.diffuse * light.diffuse * (dotProduct > 0.0 ? dotProduct : 0.0);

    specular = 0.0;

    if (dotProduct > 0.0) {
        Vec4 reflectDir = {
            2.0 * dotProduct * vertex.normal.x - lightDir.x,
            2.0 * dotProduct * vertex.normal.y - lightDir.y,
            2.0 * dotProduct * vertex.normal.z - lightDir.z,
            0.0
        };

        reflectDir = normalize(reflectDir);

        reflectDotView = dot(reflectDir, viewDir);

        specular = material.specular * light.specular * std::pow((reflectDotView > 0.0 ? reflectDotView : 0.0), material.shininess);
    }

    lighting = ambient + diffuse + specular;

    return (lighting > 1.0) ? 1.0 : lighting;
}