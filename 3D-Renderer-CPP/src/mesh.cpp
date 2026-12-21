#include "mesh.hpp"
#include "vector"

#include <array>
#include <cmath>
#include <algorithm>


void Mesh::addVertex(Vertex vertex) {
    vertices.push_back(vertex);
}

void Mesh::addTriangle(Triangle triangle) {
    triangles.push_back(triangle);
}

const std::vector<Vertex>& Mesh::getVertices() const {
    return vertices;
}

const std::vector<Triangle>& Mesh::getTriangles() const {
    return triangles;
}

int Mesh::getVertexCount() const {
    return vertices.size();
}

int Mesh::getTriangleCount() const {
    return triangles.size();
}

Mesh createCube(double halfSize, Material material) {
    Mesh cube;
    cube.setMaterial(material);

    std::array<Vec4, 8> positions = { {
        { -halfSize, -halfSize, -halfSize, 1.0 },
        {  halfSize, -halfSize, -halfSize, 1.0 },
        {  halfSize,  halfSize, -halfSize, 1.0 },
        { -halfSize,  halfSize, -halfSize, 1.0 },
        { -halfSize, -halfSize,  halfSize, 1.0 },
        {  halfSize, -halfSize,  halfSize, 1.0 },
        {  halfSize,  halfSize,  halfSize, 1.0 },
        { -halfSize,  halfSize,  halfSize, 1.0 }
    } };

    const Triangle triangles[] = {
        { 0, 1, 2 },
        { 0, 2, 3 },
        { 4, 7, 6 },
        { 4, 6, 5 },
        { 0, 4, 5 },
        { 0, 5, 1 },
        { 2, 6, 7 },
        { 2, 7, 3 },
        { 1, 5, 6 },
        { 1, 6, 2 },
        { 3, 7, 4 },
        { 3, 4, 0 }
    };

    std::array<Vec4, 8> normalSums = {};

    for (const Triangle& triangle : triangles) {

        Vec4 a = positions[triangle.a];
        Vec4 b = positions[triangle.b];
        Vec4 c = positions[triangle.c];

        Vec4 ab = { b.x - a.x, b.y - a.y, b.z - a.z, 0.0};

        Vec4 ac = {c.x - a.x, c.y - a.y, c.z - a.z, 0.0};

        Vec4 normal = normalize(cross(ab, ac));

        normal.x = -normal.x;
        normal.y = -normal.y;
        normal.z = -normal.z;


        normalSums[triangle.a].x += normal.x;
        normalSums[triangle.a].y += normal.y;
        normalSums[triangle.a].z += normal.z;

        normalSums[triangle.b].x += normal.x;
        normalSums[triangle.b].y += normal.y;
        normalSums[triangle.b].z += normal.z;

        normalSums[triangle.c].x += normal.x;
        normalSums[triangle.c].y += normal.y;
        normalSums[triangle.c].z += normal.z;
    }

    for (int i = 0; i < 8; i++) {
        Vec4 normal = normalize(normalSums[i]);

        cube.addVertex({ positions[i], normal });
    }

    for (const Triangle& triangle : triangles) {
        cube.addTriangle(triangle);
    }

    return cube;
}

const Material& Mesh::getMaterial() const {
	return material;
}

void Mesh::setMaterial(Material material) {
	this->material = material;
}


Mesh createTorus(double majorRadius, double minorRadius,int majorSegments, int minorSegments,Material material) {
    Mesh torus;torus.setMaterial(material);

    if (majorSegments < 3 || minorSegments < 3 ||
        majorRadius <= 0.0 || minorRadius <= 0.0) {
        return torus;
    }

    const double PI = 3.14159265358979323846;

    for (int i = 0; i < majorSegments; i++) {
        double u = 2.0 * PI * i / majorSegments;

        for (int j = 0; j < minorSegments; j++) {
            double v = 2.0 * PI * j / minorSegments;

            double cosU = std::cos(u);
            double sinU = std::sin(u);
            double cosV = std::cos(v);
            double sinV = std::sin(v);

            Vec4 position = {
                (majorRadius + minorRadius * cosV) * cosU,
                (majorRadius + minorRadius * cosV) * sinU,
                minorRadius * sinV,
                1.0
            };

            Vec4 normal = {
                cosU * cosV,
                sinU * cosV,
                sinV,
                0.0
            };

            torus.addVertex({ position, normal });
        }
    }

    for (int i = 0; i < majorSegments; i++) {
        int nextI = (i + 1) % majorSegments;

        for (int j = 0; j < minorSegments; j++) {
            int nextJ = (j + 1) % minorSegments;

            int p00 = i * minorSegments + j;
            int p10 = nextI * minorSegments + j;
            int p01 = i * minorSegments + nextJ;
            int p11 = nextI * minorSegments + nextJ;

            torus.addTriangle({ p00, p01, p10 });
            torus.addTriangle({ p10, p01, p11 });
        }
    }

    return torus;
}


Mesh createHeart(double scale,double thickness,int segments,Material material) {
    Mesh heart;
    heart.setMaterial(material);

    const double PI = 3.14159265358979323846;
    const double HALF_THICKNESS = thickness / 2.0;

    if (segments < 3 || scale <= 0.0 || thickness <= 0.0) {
        return heart;
    }


    int frontCenter = 0;
    int backCenter = 1;

    heart.addVertex({{0.0, -0.2 * scale, HALF_THICKNESS, 1.0},{0.0, 0.0, 1.0, 0.0}});

    heart.addVertex({{0.0, -0.2 * scale, -HALF_THICKNESS, 1.0},{0.0, 0.0, -1.0, 0.0}});

    for (int i = 0; i < segments; i++) {
        double t = 2.0 * PI * i / segments;

        double x = 16.0 * std::pow(std::sin(t), 3);
        double y = 13.0 * std::cos(t)- 5.0 * std::cos(2.0 * t) - 2.0 * std::cos(3.0 * t) - std::cos(4.0 * t);

        x *= scale / 32.0;
        y *= scale / 32.0;

        heart.addVertex({{x, y, HALF_THICKNESS, 1.0},{0.0, 0.0, 1.0, 0.0}});

        heart.addVertex({{x, y, -HALF_THICKNESS, 1.0},{0.0, 0.0, -1.0, 0.0}});
    }

    for (int i = 0; i < segments; i++) {
        int next = (i + 1) % segments;

        int front0 = 2 + 2 * i;
        int back0 = front0 + 1;

        int front1 = 2 + 2 * next;
        int back1 = front1 + 1;
        heart.addTriangle({ frontCenter, front0, front1 });

        heart.addTriangle({ backCenter, back1, back0 });

        Vertex a = heart.getVertices()[front0];
        Vertex b = heart.getVertices()[front1];

        double dx = b.position.x - a.position.x;
        double dy = b.position.y - a.position.y;

        Vec4 sideNormal = normalize({ -dy, dx, 0.0, 0.0 });


        heart.addVertex({ a.position, sideNormal });

        heart.addVertex({b.position, sideNormal });

        heart.addVertex({{b.position.x, b.position.y, -HALF_THICKNESS, 1.0}, sideNormal });

        heart.addVertex({{a.position.x, a.position.y, -HALF_THICKNESS, 1.0}, sideNormal });

        int side = heart.getVertexCount() - 4;

        heart.addTriangle({ side, side + 3, side + 1 });
        heart.addTriangle({ side + 1, side + 3, side + 2 });
    }

    return heart;
}