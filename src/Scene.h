#ifndef SCENE_H
#define SCENE_H

#include <vector>
#include <string>
#include "Mesh.h"
#include "Sphere.h"
#include "Square.h"


#include <GL/glut.h>

enum LightType {
    LightType_Spherical,
    LightType_Quad
};


struct Light {
    Vec3 material;
    bool isInCamSpace;
    LightType type;

    Vec3 pos;
    float radius;

    Mesh quad;

    float powerCorrection;

    Light() : powerCorrection(1.0) {}


    Vec3 getRandomPoint() const {

        // Choisir un triangle aléatoire dans le maillage du quad
        const MeshTriangle& triangle = quad.triangles[rand() % quad.triangles.size()];

        // Obtenir les sommets du triangle
        const Vec3& a = quad.vertices[triangle[0]].position;
        const Vec3& b = quad.vertices[triangle[1]].position;
        const Vec3& c = quad.vertices[triangle[2]].position;

        // Générer deux nombres aléatoires entre 0 et 1
        float u = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
        float v = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);

        // Assurer que u + v <= 1 pour rester dans les bornes du triangle
        if (u + v > 1.0f) {
            u = 1.0f - u;
            v = 1.0f - v;
        }

        // Calculer le point aléatoire en coordonnées barycentriques
        return a + u * (b - a) + v * (c - a);
    }

};

struct RaySceneIntersection{
    bool intersectionExists;
    unsigned int typeOfIntersectedObject;
    unsigned int objectIndex;
    float t;
    RayTriangleIntersection rayMeshIntersection;
    RaySphereIntersection raySphereIntersection;
    RaySquareIntersection raySquareIntersection;
    RaySceneIntersection() : intersectionExists(false) , t(FLT_MAX) {}
};




class Scene {
    std::vector< Mesh > meshes;
    std::vector< Sphere > spheres;
    std::vector< Square > squares;
    std::vector< Light > lights;

public:

    float z;

    Scene() {
    }

    void draw() {
        // iterer sur l'ensemble des objets, et faire leur rendu :
        for( unsigned int It = 0 ; It < meshes.size() ; ++It ) {
            Mesh const & mesh = meshes[It];
            mesh.draw();
        }
        for( unsigned int It = 0 ; It < spheres.size() ; ++It ) {
            Sphere const & sphere = spheres[It];
            sphere.draw();
        }
        for( unsigned int It = 0 ; It < squares.size() ; ++It ) {
            Square const & square = squares[It];
            square.draw();
        }
    }

    RaySceneIntersection computeIntersection(Ray const & ray, float zTemp) {
        RaySceneIntersection result;
        result.typeOfIntersectedObject = -1;
        result.t = FLT_MAX;

        for(size_t i=0; i<meshes.size(); i++) {
            RayTriangleIntersection test = meshes[i].intersect(ray);
            if(test.intersectionExists &&test.t<=result.t &&  test.t>zTemp) {
                result.t = test.t;
                result.intersectionExists = test.intersectionExists;
                result.typeOfIntersectedObject = 0;//constante qui vaut 0
                result.objectIndex = i;
                result.rayMeshIntersection = test;
            }
        }

        for(size_t i=0; i<spheres.size(); i++) {
            RaySphereIntersection test = spheres[i].intersect(ray);
            if(test.intersectionExists &&  test.t>zTemp && test.t<=result.t) {
                result.t = test.t;
                result.intersectionExists = test.intersectionExists;
                result.typeOfIntersectedObject = 1; // constante qui vaut 1
                result.objectIndex = i;
                result.raySphereIntersection = test;
            }

        }
        for(size_t i=0; i<squares.size(); i++) {
            RaySquareIntersection test = squares[i].intersect(ray);
            if(test.intersectionExists && test.t>zTemp && test.t<=result.t) {
                result.t = test.t;
                result.intersectionExists = test.intersectionExists;
                result.typeOfIntersectedObject = 2; // constante qui vaut 2
                result.objectIndex = i;
                result.raySquareIntersection = test;
            }

        }

        return result;
    }





    Vec3 rayTraceRecursive(Ray ray, int NRemainingBounces, float zTemp) {
        RaySceneIntersection raySceneIntersection = computeIntersection(ray,zTemp);
        Vec3 color = Vec3(0.0, 0.0, 0.0);
        /*------------------------Phase 1 : Pour récupérer uniquement les couleurs  */
        /*
        if(raySceneIntersection.typeOfIntersectedObject == 0){
            color = meshes[raySceneIntersection.objectIndex].material.diffuse_material;
        }
        else if(raySceneIntersection.typeOfIntersectedObject == 1)
        {
            color = spheres[raySceneIntersection.objectIndex].material.diffuse_material;
        }
        else if(raySceneIntersection.typeOfIntersectedObject == 2)
        {
            color = squares[raySceneIntersection.objectIndex].material.diffuse_material;
        }
        return color;
        */
        if (!raySceneIntersection.intersectionExists) {
            return Vec3(0.0, 0.0, 0.0); // Pas d'intersection -> couleur de fond
        }

        /* -----------------------------Phase 2 :---------------------------------------*/
        // Récupérer les propriétés du matériau de l'objet
        Material material;
        material.shininess = 1;//valeur par défaut
        Vec3 normal;
        Vec3 intersectionPoint;

        if (raySceneIntersection.typeOfIntersectedObject == 0) { // Mesh
            material = meshes[raySceneIntersection.objectIndex].material;
            intersectionPoint = raySceneIntersection.rayMeshIntersection.intersection;
            normal = raySceneIntersection.rayMeshIntersection.normal;
        } else if (raySceneIntersection.typeOfIntersectedObject == 1) { // Sphere
            material = spheres[raySceneIntersection.objectIndex].material;
            intersectionPoint = raySceneIntersection.raySphereIntersection.intersection;
            normal = raySceneIntersection.raySphereIntersection.normal;
        } else if (raySceneIntersection.typeOfIntersectedObject == 2) { // Square
            material = squares[raySceneIntersection.objectIndex].material;
            intersectionPoint = raySceneIntersection.raySquareIntersection.intersection;
            normal = raySceneIntersection.raySquareIntersection.normal;
        }

        // Lumière ambiante = 0 (pour l'instant)
        Vec3 ambientLight = Vec3(0.1, 0.1, 0.1);
        Vec3 ambient = ambientLight * material.ambient_material; // I_a = I_sa * K_a


        Vec3 diffuse(0.0, 0.0, 0.0), specular(0.0, 0.0, 0.0);
        Vec3 viewDir = (ray.origin() - intersectionPoint);
        viewDir.normalize();

        for (const Light& light : lights) {

            /*-------------------PHASE 2 : EXERCICE 2 : OMBRE DURE -------------------*/
            if(light.type == LightType_Spherical ){
                Vec3 lightDir = (light.pos - intersectionPoint);
                float lightDistance = lightDir.length();
                lightDir.normalize();
                // Création d'un rayon pour tester l'ombre
                Ray shadowRay(intersectionPoint + normal * 0.001f, lightDir);
                RaySceneIntersection shadowIntersection = computeIntersection(shadowRay,0.0f);

                // Si on a pas d'objet entre la lumière et le point d'intersection
                if (!shadowIntersection.intersectionExists || shadowIntersection.t >= lightDistance) {
                    // Calcul de la réflexion diffuse
                    float NL = std::max(0.0f,Vec3::dot(normal, lightDir));// Vu en td
                    diffuse += light.material * material.diffuse_material * NL; // I_d = I_l * K_d *  N.L

                    // Calcul de la réflexion spéculaire (Blinn-Phong)
                    Vec3 reflectDir = 2 * NL * normal - lightDir;
                    float RV = std::max(0.0f,Vec3::dot(reflectDir, viewDir));//Vu en td
                    specular += light.material * material.specular_material * pow(RV, material.shininess);// I_s = I_l * K_s * (R.V)^n
                }
            }
            /*-------------------PHASE 2 : EXERCICE 3 : OMBRE DOUCE -------------------*/
            else if(light.type == LightType_Quad)
            {
                float numSamples = 32; // Nombre d'échantillons pour la lumière étendue
                Vec3 sampleDiffuse(0.0, 0.0, 0.0), sampleSpecular(0.0, 0.0, 0.0);

                for (int i = 0; i < numSamples; i++) {
                    // Obtenir un point aléatoire sur le carré lumineux
                    Vec3 samplePos = light.getRandomPoint();


                    Vec3 lightDir = samplePos - intersectionPoint;
                    float lightDistance = lightDir.length();
                    lightDir.normalize();

                    // Créer un rayon d'ombre partant de l'intersection vers l'échantillon de la lumière
                    Ray shadowRay = Ray(intersectionPoint + normal * 0.001f, lightDir); // Leger décalage

                    // Calculer l'intersection avec les objets de la scène
                    RaySceneIntersection shadowIntersection = computeIntersection(shadowRay,0.0f);

                    if (!shadowIntersection.intersectionExists || shadowIntersection.t >= lightDistance) {
                        // Le rayon n'est pas obstrué, ajouter à la visibilité
                        float NL = std::max(0.0f,Vec3::dot(normal, lightDir));
                        sampleDiffuse += light.material * material.diffuse_material * NL; // I_d = I_l * K_d *  N.L

                        Vec3 reflectDir = 2 * Vec3::dot(normal, lightDir) * normal - lightDir;
                        float RV = std::max(0.0f,Vec3::dot(reflectDir, viewDir));
                        sampleSpecular += light.material * material.specular_material  * pow(RV, material.shininess);// I_s = I_l * K_s * (R.V)^n
                    }
                }
                sampleDiffuse = sampleDiffuse / numSamples;
                sampleSpecular = sampleSpecular / numSamples;

                diffuse += sampleDiffuse;
                specular += sampleSpecular;
            }

        }

        color = ambient + diffuse + specular;
        return color;
    }



    Vec3 rayTrace( Ray const & rayStart) {
        Ray ray = Ray(rayStart.origin(),rayStart.direction());
        Vec3 color = rayTraceRecursive(ray,1,4.745f);
        return color;
    }

    void setup_mult_sphere() {
        meshes.clear();
        spheres.clear();
        squares.clear();
        lights.clear();

        {
            lights.resize( lights.size() + 1 );
            Light & light = lights[lights.size() - 1];
            light.pos = Vec3(-5,5,5);
            light.radius = 2.5f;
            light.powerCorrection = 2.f;
            light.type = LightType_Spherical;
            light.material = Vec3(1,1,1);
            light.isInCamSpace = false;
        }
        {
            spheres.resize( spheres.size() + 2);
            Sphere & s = spheres[0];
            s.m_center = Vec3(1.0 , 0. , 0.);
            s.m_radius = 1.f;
            s.build_arrays();
            s.material.type = Material_Mirror;
            s.material.diffuse_material = Vec3( 1.,0.,0. );// Valeur modifié pour ressembler à l'exemple
            s.material.specular_material = Vec3( 0.2,0.2,0.2 );
            s.material.shininess = 20;

            Sphere & s1 = spheres[1];
            s1.m_center = Vec3(-1.0 , 0. , 0.);
            s1.m_radius = 1.f;
            s1.build_arrays();
            s1.material.type = Material_Mirror;
            s1.material.diffuse_material = Vec3( 0.,1.,0. );// Valeur modifié pour ressembler à l'exemple
            s1.material.specular_material = Vec3( 0.2,0.2,0.2 );
            s1.material.shininess = 20;
        }
    }

    void setup_single_sphere() {
        meshes.clear();
        spheres.clear();
        squares.clear();
        lights.clear();

        {
            lights.resize( lights.size() + 1 );
            Light & light = lights[lights.size() - 1];
            light.pos = Vec3(-5,5,5);
            light.radius = 2.5f;
            light.powerCorrection = 2.f;
            light.type = LightType_Spherical;
            light.material = Vec3(1,1,1);
            light.isInCamSpace = false;
        }
        {
            spheres.resize( spheres.size() + 1 );
            Sphere & s = spheres[spheres.size() - 1];
            s.m_center = Vec3(1.0 , 0. , 0.);
            s.m_radius = 0.5f;
            s.build_arrays();
            s.material.type = Material_Mirror;
            s.material.diffuse_material = Vec3( 1.,0.,0. );// Valeur modifié pour ressembler à l'exemple
            s.material.specular_material = Vec3( 0.2,0.2,0.2 );
            s.material.shininess = 20;
        }
    }

    void setup_single_square() {
        meshes.clear();
        spheres.clear();
        squares.clear();
        lights.clear();

        {
            lights.resize( lights.size() + 1 );
            Light & light = lights[lights.size() - 1];
            light.pos = Vec3(-5,5,5);
            light.radius = 2.5f;
            light.powerCorrection = 2.f;
            light.type = LightType_Spherical;
            light.material = Vec3(1,1,1);
            light.isInCamSpace = false;
        }

        {
            squares.resize( squares.size() + 1 );
            Square & s = squares[squares.size() - 1];
            s.setQuad(Vec3(-1., -1., 0.), Vec3(1., 0, 0.), Vec3(0., 1, 0.), 2., 2.);
            s.build_arrays();
            s.material.diffuse_material = Vec3( 0.8,0.8,0.8 );
            s.material.specular_material = Vec3( 0.8,0.8,0.8 );
            s.material.shininess = 20;
        }
    }

    void setup_cornell_box(){
        meshes.clear();
        spheres.clear();
        squares.clear();
        lights.clear();


        /*{
            lights.resize( lights.size() + 1 );
            Light & light = lights[lights.size() - 1];
            light.pos = Vec3( 0.0, 1.5, 0.0 );
            light.radius = 2.5f;
            light.powerCorrection = 2.f;
            light.type = LightType_Spherical;
            light.material = Vec3(1,1,1);
            light.isInCamSpace = false;
        }*/

        //Nouvelle lumière
        {
            lights.resize(lights.size() + 1);
            Light &light = lights[lights.size() - 1];
            light.pos = Vec3(0.0, 1.5, 0.0);
            light.radius = 2.5f;
            light.powerCorrection = 2.0f;
            light.type = LightType_Quad;
            light.material = Vec3(1, 1, 1);
            light.isInCamSpace = false;

            float quadSize = 2.5f; // Taille du côté du carré lumineux

            // définir les sommets du carré lumineux
            Vec3 halfWidth = Vec3(quadSize / 2.0f, 0.0, 0.0);  // Moitié de la largeur
            Vec3 halfHeight = Vec3(0.0, 0.0, quadSize / 2.0f);  // Moitié de la hauteur
            light.quad.vertices = {
                MeshVertex(light.pos - halfWidth - halfHeight, Vec3(0, -1, 0)), // Bas-gauche
                MeshVertex(light.pos + halfWidth - halfHeight, Vec3(0, -1, 0)), // Bas-droit
                MeshVertex(light.pos + halfWidth + halfHeight, Vec3(0, -1, 0)), // Haut-droit
                MeshVertex(light.pos - halfWidth + halfHeight, Vec3(0, -1, 0))  // Haut-gauche
            };

            // Définir deux triangles pour former le carré lumineux
            light.quad.triangles = {
                MeshTriangle(0, 1, 2),
                MeshTriangle(0, 2, 3)
            };

            light.quad.build_arrays();
        }

        { //Back Wall
            squares.resize( squares.size() + 1 );
            Square & s = squares[squares.size() - 1];
            s.setQuad(Vec3(-1., -1., 0.), Vec3(1., 0, 0.), Vec3(0., 1, 0.), 2., 2.);
            s.scale(Vec3(2., 2., 1.));
            s.translate(Vec3(0., 0., -2.));
            s.build_arrays();
            s.material.diffuse_material = Vec3( 1.,0.,0. );
            s.material.specular_material = Vec3( 1.,1.,1. );
            s.material.shininess = 16;
        }

        { //Left Wall

            squares.resize( squares.size() + 1 );
            Square & s = squares[squares.size() - 1];
            s.setQuad(Vec3(-1., -1., 0.), Vec3(1., 0, 0.), Vec3(0., 1, 0.), 2., 2.);
            s.scale(Vec3(2., 2., 1.));
            s.translate(Vec3(0., 0., -2.));
            s.rotate_y(90);
            s.build_arrays();
            s.material.diffuse_material = Vec3( 0.,1.,0. );
            s.material.specular_material = Vec3( 1.,0.,0. );
            s.material.shininess = 16;
        }

        { //Right Wall
            squares.resize( squares.size() + 1 );
            Square & s = squares[squares.size() - 1];
            s.setQuad(Vec3(-1., -1., 0.), Vec3(1., 0, 0.), Vec3(0., 1, 0.), 2., 2.);
            s.translate(Vec3(0., 0., -2.));
            s.scale(Vec3(2., 2., 1.));
            s.rotate_y(-90);
            s.build_arrays();
            s.material.diffuse_material = Vec3( 0.0,0.0,1.0 );
            s.material.specular_material = Vec3( 0.0,1.0,0.0 );
            s.material.shininess = 16;
        }

        { //Floor
            squares.resize( squares.size() + 1 );
            Square & s = squares[squares.size() - 1];
            s.setQuad(Vec3(-1., -1., 0.), Vec3(1., 0, 0.), Vec3(0., 1, 0.), 2., 2.);
            s.translate(Vec3(0., 0., -2.));
            s.scale(Vec3(2., 2., 1.));
            s.rotate_x(-90);
            s.build_arrays();
            s.material.diffuse_material = Vec3( 1.0,1.0,0.0 );
            s.material.specular_material = Vec3( 1.0,1.0,1.0 );
            s.material.shininess = 16;
        }

        { //Ceiling
            squares.resize( squares.size() + 1 );
            Square & s = squares[squares.size() - 1];
            s.setQuad(Vec3(-1., -1., 0.), Vec3(1., 0, 0.), Vec3(0., 1, 0.), 2., 2.);
            s.translate(Vec3(0., 0., -2.));
            s.scale(Vec3(2., 2., 1.));
            s.rotate_x(90);
            s.build_arrays();
            s.material.diffuse_material = Vec3( 1.0,0.0,1.0 );
            s.material.specular_material = Vec3( 1.0,1.0,1.0 );
            s.material.shininess = 16;
        }

        { //Front Wall
            squares.resize( squares.size() + 1 );
            Square & s = squares[squares.size() - 1];
            s.setQuad(Vec3(-1., -1., 0.), Vec3(1., 0, 0.), Vec3(0., 1, 0.), 2., 2.);
            s.translate(Vec3(0., 0., -2.));
            s.scale(Vec3(2., 2., 1.));
            s.rotate_y(180);
            s.build_arrays();
            s.material.diffuse_material = Vec3( 0.0,1.0,1.0 );
            s.material.specular_material = Vec3( 1.0,1.0,1.0 );
            s.material.shininess = 16;
        }


        { //GLASS Sphere

            spheres.resize( spheres.size() + 1 );
            Sphere & s = spheres[spheres.size() - 1];
            s.m_center = Vec3(1.0, -1.25, 0.5);
            s.m_radius = 0.75f;
            s.build_arrays();
            s.material.type = Material_Mirror;
            s.material.diffuse_material = Vec3( 0.,1.,0. );
            s.material.specular_material = Vec3( 1.,0.,0. );
            s.material.shininess = 16;
            s.material.transparency = 1.0;
            s.material.index_medium = 1.4;
        }


        { //MIRRORED Sphere
            spheres.resize( spheres.size() + 1 );
            Sphere & s = spheres[spheres.size() - 1];
            s.m_center = Vec3(-1.0, -1.25, -0.5);
            s.m_radius = 0.75f;
            s.build_arrays();
            s.material.type = Material_Glass;
            s.material.diffuse_material = Vec3( 1.,0.,1. );
            s.material.specular_material = Vec3(  1.,1.,1. );
            s.material.shininess = 16;
            s.material.transparency = 0.;
            s.material.index_medium = 0.;
        }

    }

    void setup_mesh_triangle() {
        meshes.clear();
        spheres.clear();
        squares.clear();
        lights.clear();

        {
            lights.resize( lights.size() + 1 );
            Light & light = lights[lights.size() - 1];
            light.pos = Vec3(-5,5,5);
            light.radius = 2.5f;
            light.powerCorrection = 2.f;
            light.type = LightType_Spherical;
            light.material = Vec3(1,1,1);
            light.isInCamSpace = false;
        }

        {
            meshes.resize( meshes.size() + 1 );
            Mesh & m = meshes[meshes.size() - 1];
            m.vertices = {
                MeshVertex(Vec3(0.0, 0.0, 0.0), Vec3(0.0, 0.0, 1.0)),
                MeshVertex(Vec3(1.0, 0.0, 0.0), Vec3(0.0, 0.0, 1.0)),
                MeshVertex(Vec3(0.0, 1.0, 0.0), Vec3(0.0, 0.0, 1.0))
            };
            m.triangles = {
                MeshTriangle(0, 1, 2)
            };
            m.build_arrays();
            m.material.diffuse_material = Vec3( 1.,0.,0. );
            m.material.specular_material = Vec3( 0.2,0.2,0.2 );
            m.material.shininess = 20;
        }
    }

    void loadOff() {
        meshes.clear();
        spheres.clear();
        squares.clear();
        lights.clear();

        {
            lights.resize( lights.size() + 1 );
            Light & light = lights[lights.size() - 1];
            light.pos = Vec3(-5,5,5);
            light.radius = 2.5f;
            light.powerCorrection = 2.f;
            light.type = LightType_Spherical;
            light.material = Vec3(1,1,1);
            light.isInCamSpace = false;
        }

        {
            meshes.resize( meshes.size() + 1 );
            Mesh & m = meshes[meshes.size() - 1];
            m.loadOFF("data/suzanne.off");
            m.build_arrays();
            m.material.diffuse_material = Vec3( 1.,0.,0. );
            m.material.specular_material = Vec3( 0.2,0.2,0.2 );
            m.material.shininess = 20;
        }

    }

};



#endif
