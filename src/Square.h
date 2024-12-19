#ifndef SQUARE_H
#define SQUARE_H
#include "Vec3.h"
#include <vector>
#include "Mesh.h"
#include <cmath>

struct RaySquareIntersection{
    bool intersectionExists;
    float t;
    float u,v;
    Vec3 intersection;
    Vec3 normal;
};


class Square : public Mesh {
public:
    Vec3 m_normal;
    Vec3 m_bottom_left;
    Vec3 m_right_vector;
    Vec3 m_up_vector;

    Square() : Mesh() {}
    Square(Vec3 const & bottomLeft , Vec3 const & rightVector , Vec3 const & upVector , float width=1. , float height=1. ,
           float uMin = 0.f , float uMax = 1.f , float vMin = 0.f , float vMax = 1.f) : Mesh() {
        setQuad(bottomLeft, rightVector, upVector, width, height, uMin, uMax, vMin, vMax);
    }

    void setQuad( Vec3 const & bottomLeft , Vec3 const & rightVector , Vec3 const & upVector , float width=1. , float height=1. ,
                  float uMin = 0.f , float uMax = 1.f , float vMin = 0.f , float vMax = 1.f) {
        m_right_vector = rightVector;
        m_up_vector = upVector;
        m_normal = Vec3::cross(rightVector , upVector);
        m_bottom_left = bottomLeft;

        m_normal.normalize();
        m_right_vector.normalize();
        m_up_vector.normalize();

        m_right_vector = m_right_vector*width;
        m_up_vector = m_up_vector*height;

        vertices.clear();
        vertices.resize(4);
        vertices[0].position = bottomLeft;                                      vertices[0].u = uMin; vertices[0].v = vMin;
        vertices[1].position = bottomLeft + m_right_vector;                     vertices[1].u = uMax; vertices[1].v = vMin;
        vertices[2].position = bottomLeft + m_right_vector + m_up_vector;       vertices[2].u = uMax; vertices[2].v = vMax;
        vertices[3].position = bottomLeft + m_up_vector;                        vertices[3].u = uMin; vertices[3].v = vMax;
        vertices[0].normal = vertices[1].normal = vertices[2].normal = vertices[3].normal = m_normal;
        triangles.clear();
        triangles.resize(2);
        triangles[0][0] = 0;
        triangles[0][1] = 1;
        triangles[0][2] = 2;
        triangles[1][0] = 0;
        triangles[1][1] = 2;
        triangles[1][2] = 3;


    }

    RaySquareIntersection intersect(const Ray &ray) const {
        RaySquareIntersection intersection;
        intersection.intersectionExists = false;
        Vec3 m_bottom_left = vertices[0].position;
        Vec3 m_right_vector =   vertices[1].position - vertices[0].position;
        Vec3 m_up_vector =  vertices[3].position - vertices[0].position;
        Vec3 m_normal = Vec3::cross(m_right_vector, m_up_vector);
        m_normal.normalize();

        Vec3 d = ray.direction();
        Vec3 o = ray.origin();
        Vec3 a = m_bottom_left;

        float denom = Vec3::dot(m_normal, d);
        if (std::abs(denom) < 1e-6 && denom<0.0) {
            // Le rayon est parallèle au plan du carré
            return intersection;
        }

        float t = Vec3::dot(a - o, m_normal) / denom;
        if (t < 0) {
            // Intersection derrière la caméra
            return intersection;
        }

        Vec3 p = o + t * d;

        Vec3 ap = p - a;
        float u = Vec3::dot(ap, m_right_vector) / Vec3::dot(m_right_vector, m_right_vector);
        float v = Vec3::dot(ap, m_up_vector) / Vec3::dot(m_up_vector, m_up_vector);

        if (u >= 0.f && u <= 1.f && v >= 0.f && v <= 1.f) {
            intersection.intersectionExists = true;
            intersection.t = t;
            intersection.intersection = p;
            intersection.normal = m_normal;
            intersection.u = u;
            intersection.v = v;
        }

        return intersection;
    }



};
#endif // SQUARE_H
