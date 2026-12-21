#ifndef MESH_HPP
#define MESH_HPP

#include <vector>
#include "vector.hpp"

struct Vertex {
    Vec4 position;
    Vec4 normal;
};

struct Triangle {
    int a;
    int b;
    int c;
};

struct Light {
    Vec4 position;

    double ambient;
    double diffuse;
    double specular;
};


struct Material {
    double ambient;
    double diffuse;
    double specular;
    double shininess;
};


class Mesh {
private:
    std::vector<Vertex> vertices;
    std::vector<Triangle> triangles;
	Material material;

public:
    void addVertex(Vertex vertex);
    void addTriangle(Triangle triangle);
	void setMaterial(Material material);
    const Material& getMaterial() const;
    const std::vector<Vertex>& getVertices() const;
    const std::vector<Triangle>& getTriangles() const;
    int getVertexCount() const;
    int getTriangleCount() const;
};

Mesh createCube(double halfSize, Material material);
Mesh createTorus(double majorRadius, double minorRadius, int majorSegments, int minorSegments, Material material);
Mesh createHeart(double scale, double thickness, int segments, Material material);

#endif