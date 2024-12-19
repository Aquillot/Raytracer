#ifndef TRIANGLE_H
#define TRIANGLE_H
#include "Vec3.h"
#include "Ray.h"
#include "Plane.h"

struct RayTriangleIntersection{
    bool intersectionExists;
    float t;
    float w0,w1,w2;
    unsigned int tIndex;
    Vec3 intersection;
    Vec3 normal;
};

class Triangle {
private:
    Vec3 m_c[3] , m_normal;
    float area;
public:
    Triangle() {}
    Triangle( Vec3 const & c0 , Vec3 const & c1 , Vec3 const & c2 ) {
        m_c[0] = c0;
        m_c[1] = c1;
        m_c[2] = c2;
        updateAreaAndNormal();
    }
    void updateAreaAndNormal() {
        Vec3 nNotNormalized = Vec3::cross( m_c[1] - m_c[0] , m_c[2] - m_c[0] );
        float norm = nNotNormalized.length();
        m_normal = nNotNormalized / norm;
        area = norm / 2.f;
    }
    void setC0( Vec3 const & c0 ) { m_c[0] = c0; } // remember to update the area and normal afterwards!
    void setC1( Vec3 const & c1 ) { m_c[1] = c1; } // remember to update the area and normal afterwards!
    void setC2( Vec3 const & c2 ) { m_c[2] = c2; } // remember to update the area and normal afterwards!
    Vec3 const & normal() const { return m_normal; }
    Vec3 projectOnSupportPlane( Vec3 const & p ) const {
        Vec3 result;
        //TODO completer
        return result;
    }
    float squareDistanceToSupportPlane( Vec3 const & p ) const {
        float result;
        //TODO completer
        return result;
    }
    float distanceToSupportPlane( Vec3 const & p ) const { return sqrt( squareDistanceToSupportPlane(p) ); }
    bool isParallelTo( Line const & L ) const {
        bool result;
        //TODO completer
        return result;
    }
    Vec3 getIntersectionPointWithSupportPlane( Line const & L ) const {
        // you should check first that the line is not parallel to the plane!
        Vec3 result;
        Vec3 d = L.direction();Vec3 o = L.origin();
        float denom = Vec3::dot(m_normal, d);
        if (std::abs(denom) < 1e-6) {
            throw std::runtime_error("La ligne est parallèle au plan !");
        }
        float t = Vec3::dot(m_c[0] - o, m_normal) / denom;
        result = o + t * d; // Point d'intersection
        return result;
    }
    void computeBarycentricCoordinates(Vec3 const &p, float &u0, float &u1, float &u2) const {
        Vec3 v0 = m_c[1] - m_c[0];
        Vec3 v1 = m_c[2] - m_c[0];
        Vec3 v2 = p - m_c[0];

        float d00 = Vec3::dot(v0, v0);
        float d01 = Vec3::dot(v0, v1);
        float d11 = Vec3::dot(v1, v1);
        float d20 = Vec3::dot(v2, v0);
        float d21 = Vec3::dot(v2, v1);

        float denomBary = d00 * d11 - d01 * d01;
        if (std::abs(denomBary) < 1e-6) {
            throw std::runtime_error("Triangle dégénéré !");
        }

        u1 = (d11 * d20 - d01 * d21) / denomBary; // v (barycentrique)
        u2 = (d00 * d21 - d01 * d20) / denomBary; // w (barycentrique)
        u0 = 1.0f - u1 - u2;                     // u (barycentrique)
    }


    RayTriangleIntersection getIntersection(Ray const &ray) const {
        RayTriangleIntersection result;
        result.intersectionExists = false;

        // Étape 1 : Vérifier que le rayon n'est pas parallèle au plan
        Vec3 d = ray.direction();
        Vec3 p = ray.origin();
        float denom = Vec3::dot(m_normal, d);
        if (std::abs(denom) < 1e-6) return result;

        // Étape 2 : Obtenir le point d'intersection avec le plan
        Vec3 intersection;
        try {
            Line rayLine(p, d);
            intersection = getIntersectionPointWithSupportPlane(rayLine);
        } catch (...) {
            return result; // La ligne est parallèle au plan
        }

        // Étape 3 : Calculer les coordonnées barycentriques
        float w0, w1, w2;
        try {
            computeBarycentricCoordinates(intersection, w0, w1, w2);
        } catch (...) {
            return result; // Triangle dégénéré
        }

        // Étape 4 : Vérifier si les coordonnées barycentriques sont valides
        if (w0 >= 0.0f && w1 >= 0.0f && w2 >= 0.0f) {
            result.intersectionExists = true;
            result.t = Vec3::dot(m_c[0] - p, m_normal) / denom;
            result.w0 = w0;
            result.w1 = w1;
            result.w2 = w2;
            result.intersection = intersection;
            result.normal = m_normal;
        }

        return result;
    }


};
#endif
