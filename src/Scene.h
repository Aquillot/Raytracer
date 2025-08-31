#ifndef SCENE_H
#define SCENE_H

#include <vector>
#include <string>
#include "Mesh.h"
#include "Sphere.h"
#include "Square.h"

#include <iostream>
#include <fstream>
#include <stdexcept>

bool interceptAMaterialTextured = false;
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

        // Choose a random triangle in the quad mesh
        const MeshTriangle& triangle = quad.triangles[rand() % quad.triangles.size()];

        // Obtain the three vertices of the triangle
        const Vec3& a = quad.vertices[triangle[0]].position;
        const Vec3& b = quad.vertices[triangle[1]].position;
        const Vec3& c = quad.vertices[triangle[2]].position;

        // Generate two random numbers between 0 and 1
        float u = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
        float v = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);

        // Ensure that the sum of u and v is less than 1 to avoid going outside the triangle
        if (u + v > 1.0f) {
            u = 1.0f - u;
            v = 1.0f - v;
        }

        // Calculate the point on the triangle using the barycentric coordinates
        return a + u * (b - a) + v * (c - a);
    }

};

struct RaySceneIntersection{
    bool intersectionExists;
    unsigned int typeOfIntersectedObject;
    unsigned int objectIndex;
    float t;
    float u,v;
    int myTexture;
    RayTriangleIntersection rayMeshIntersection;
    RaySphereIntersection raySphereIntersection;
    RaySquareIntersection raySquareIntersection;
    RaySceneIntersection() : intersectionExists(false) , t(FLT_MAX) {}
};


int globalNBRayonReelementRefracte = 0;


class Scene {
    std::vector< Mesh > meshes;
    std::vector< Sphere > spheres;
    std::vector< Square > squares;
    std::vector< Light > lights;
    std::vector< Image > textures;

public:

    float z;

    Scene() {
    }

    void draw() {
        // Iterate over all the meshes and draw them on the screen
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
                result.u = test.u;
                result.v = test.v;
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
                result.u = test.u;
                result.v = test.v;
                result.myTexture = squares[i].material.myTexture;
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
                result.u = test.u;
                result.v = test.v;
                result.myTexture = squares[i].material.myTexture;
            }

        }

        return result;
    }




    Vec3 rayTraceRecursive(Ray ray, int NRemainingBounces, float zTemp) {
        RaySceneIntersection raySceneIntersection = computeIntersection(ray,zTemp);
        Vec3 color = Vec3(0.0, 0.0, 0.0);
        /*------------------------Phase 1 : To get only the colors */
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
            return Vec3(0.0, 0.0, 0.0); // Intersection with no object in the scene, return black color (background)
        }

        /* -----------------------------Phase 2 :---------------------------------------*/
        // Get the properties of the object's material
        Material material;
        material.shininess = 1; // Default value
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
        if (material.type == Material_Mirror){
            float cosI = -Vec3::dot( normal, ray.direction());
            Vec3 reflectDir = ray.direction() + 2 * cosI * normal;
            Ray reflectRay(intersectionPoint + normal * 0.001f, reflectDir);
            if (NRemainingBounces > 0) {
                color = rayTraceRecursive(reflectRay, NRemainingBounces - 1, 0);
            }
            else{
                color = Vec3(0.0, 0.0, 0.0); // No remaining bounces available
            }
            return color;
        }
        if (material.type == Material_Glass) {
            float n = 1.0f / material.index_medium;
            Vec3 viewDirNorm = ray.direction();
            viewDirNorm.normalize();

            float cosI = -Vec3::dot(normal, viewDirNorm);
            if (cosI < 0.0f) {
                cosI = -cosI;
                normal = -normal;
                n = material.index_medium;
            }

            float sin2T = n * n * (1.0f - cosI * cosI);

            if (sin2T > 1.0f) {
                return Vec3(0.0, 0.0, 0.0);
            }

            float cosT = sqrt(1.0f - sin2T);

            Vec3 refractDir = n * viewDirNorm + (n * cosI - cosT) * normal;
            Ray refractRay(intersectionPoint - normal * 0.001f, refractDir);

            if (NRemainingBounces > 0) {
                return rayTraceRecursive(refractRay, NRemainingBounces - 1, 0);
            } else {
                return Vec3(0.0, 0.0, 0.0); // No remaining bounces available
            }

        }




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
                // Create a shadow ray from the intersection point to the light source
                Ray shadowRay(intersectionPoint + normal * 0.001f, lightDir);
                RaySceneIntersection shadowIntersection = computeIntersection(shadowRay,0.0f);

                // If there is no object between the light and the intersection point
                if (!shadowIntersection.intersectionExists || shadowIntersection.t >= lightDistance) {
                    // Calculate the diffuse reflection
                    float NL = std::max(0.0f,Vec3::dot(normal, lightDir));// Seen in td
                    // If the material has a texture, use it
                    if(material.myTexture != -1){
                        Vec3 textureColor = material.getTextureColor(textures[material.myTexture],raySceneIntersection.u,raySceneIntersection.v);
                        diffuse += light.material * textureColor * NL;
                    }
                    else{
                        diffuse += light.material * material.diffuse_material * NL; // I_d = I_l * K_d *  N.L
                    }


                    // Calculated the specular reflection (Blinn-Phong)
                    Vec3 reflectDir = 2 * NL * normal - lightDir;
                    float RV = std::max(0.0f,Vec3::dot(reflectDir, viewDir));//Seen in td
                    specular += light.material * material.specular_material * pow(RV, material.shininess);// I_s = I_l * K_s * (R.V)^n
                }
            }
            /*-------------------PHASE 2 : EXERCICE 3 : Soft shadow -------------------*/
            else if(light.type == LightType_Quad)
            {
                float numSamples = 32; // Number of samples for soft shadow
                Vec3 sampleDiffuse(0.0, 0.0, 0.0), sampleSpecular(0.0, 0.0, 0.0);

                for (int i = 0; i < numSamples; i++) {
                    // Get a random point on the light source
                    Vec3 samplePos = light.getRandomPoint();


                    Vec3 lightDir = samplePos - intersectionPoint;
                    float lightDistance = lightDir.length();
                    lightDir.normalize();

                    // Create a shadow ray from the intersection to the light sample
                    Ray shadowRay = Ray(intersectionPoint + normal * 0.001f, lightDir); // Little offset to avoid self-intersection

                    // Calculate the intersection with the object in the scene
                    RaySceneIntersection shadowIntersection = computeIntersection(shadowRay,0.0f);

                    if (!shadowIntersection.intersectionExists || shadowIntersection.t >= lightDistance) {
                        // Le rayon n'est pas obstrué, ajouter à la visibilité
                        float NL = std::max(0.0f,Vec3::dot(normal, lightDir));
                        if(material.myTexture != -1){
                            //std::cout << "Texture alors que je suis le carré numéro : " << raySceneIntersection.objectIndex << std::endl;
                            Vec3 textureColor = material.getTextureColor(textures[material.myTexture],raySceneIntersection.u,1.0f-raySceneIntersection.v);
                            diffuse += (light.material * light.powerCorrection) * textureColor * NL;
                        }
                        else{
                            sampleDiffuse += light.material * material.diffuse_material * NL; // I_d = I_l * K_d *  N.L
                        }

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
        Vec3 color = rayTraceRecursive(ray,4,4.745f);
        return color;
    }

    void setup_sphere_infini() {
        meshes.clear();
        spheres.clear();
        squares.clear();
        lights.clear();
        textures.clear();

        {
            lights.resize( lights.size() + 1 );
            Light & light = lights[lights.size() - 1];
            light.pos = Vec3(0,7,0);
            light.radius = 2.5f;
            light.powerCorrection = 2.f;
            light.type = LightType_Spherical;
            light.material = Vec3(1,1,1);
            light.isInCamSpace = false;
        }
        {
            lights.resize( lights.size() + 1 );
            Light & light = lights[lights.size() - 1];
            light.pos = Vec3(0,-7,0);
            light.radius = 2.5f;
            light.powerCorrection = 2.f;
            light.type = LightType_Spherical;
            light.material = Vec3(1,1,1);
            light.isInCamSpace = false;
        }
        {
            lights.resize( lights.size() + 1 );
            Light & light = lights[lights.size() - 1];
            light.pos = Vec3(-7,0,0);
            light.radius = 2.5f;
            light.powerCorrection = 2.f;
            light.type = LightType_Spherical;
            light.material = Vec3(1,1,1);
            light.isInCamSpace = false;
        }
        {
            lights.resize( lights.size() + 1 );
            Light & light = lights[lights.size() - 1];
            light.pos = Vec3(7,0,0);
            light.radius = 2.5f;
            light.powerCorrection = 2.f;
            light.type = LightType_Spherical;
            light.material = Vec3(1,1,1);
            light.isInCamSpace = false;
        }

        { //Back Wall
            squares.resize( squares.size() + 1 );
            Square & s = squares[squares.size() - 1];
            s.setQuad(Vec3(-1., -1., 0.), Vec3(1., 0, 0.), Vec3(0., 1, 0.), 2., 2.);
            s.scale(Vec3(8., 8., 1.));
            s.rotate_y(180);
            s.translate(Vec3(0., 0., 2.));
            s.build_arrays();
            s.material.type = Material_Mirror;
            s.material.diffuse_material = Vec3( 0.,0.,1. );
            s.material.specular_material = Vec3( 1.,1.,1. );
            s.material.shininess = 16;
        }
        { //Front Wall
            squares.resize( squares.size() + 1 );
            Square & s = squares[squares.size() - 1];
            s.setQuad(Vec3(-1., -1., 0.), Vec3(1., 0, 0.), Vec3(0., 1, 0.), 2., 2.);
            s.scale(Vec3(8., 8., 1.));
            s.translate(Vec3(0., 0., -3.));
            s.build_arrays();
            s.material.type = Material_Mirror;
            s.material.diffuse_material = Vec3( 0.,0.,1. );
            s.material.specular_material = Vec3( 1.,1.,1. );
            s.material.shininess = 16;
        }

        {
            spheres.resize( spheres.size() + 1);
            Sphere & s = spheres[0];
            s.m_center = Vec3(1. , 0. , 0.);
            s.m_radius = 1.f;
            s.build_arrays();
            s.material.diffuse_material = Vec3( 1.,0.,0. );// Valeur modifié pour ressembler à l'exemple
            s.material.specular_material = Vec3( 0.2,0.2,0.2 );
            s.material.shininess = 20;
            textures.resize( textures.size() + 1);
            Image & texture = textures[textures.size() - 1];
            texture =  s.material.loadPPM("./img/sphereTextures/s7.ppm", textures.size() - 1);

            spheres.resize( spheres.size() + 1);
            Sphere & s2 = spheres[1];
            s2.m_center = Vec3(-1. , 0. , 0.);
            s2.m_radius = 1.f;
            s2.build_arrays();
            s2.material.diffuse_material = Vec3( 1.,0.,0. );// Valeur modifié pour ressembler à l'exemple
            s2.material.specular_material = Vec3( 0.2,0.2,0.2 );
            s2.material.shininess = 20;
            textures.resize( textures.size() + 1);
            Image & texture2 = textures[textures.size() - 1];
            texture2 =  s2.material.loadPPM("./img/sphereTextures/s2.ppm", textures.size() - 1);
        }
    }

    void setup_single_sphere() {
        meshes.clear();
        spheres.clear();
        squares.clear();
        lights.clear();
        textures.clear();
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
        textures.clear();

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
        textures.clear();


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
            light.pos = Vec3(0.0, 1, 0.0);
            light.radius = 2.5f;
            light.powerCorrection = .04f;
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
            s.material.diffuse_material = Vec3( 1.,1.,1. );
            s.material.specular_material = Vec3( 1.,1.,1. );
            s.material.shininess = 16;
            textures.resize( textures.size() + 1);
            Image & texture = textures[textures.size() - 1];
            texture =  s.material.loadPPM("./img/textureBox/brickWall.ppm", textures.size() - 1);
        }

        { //Left Wall

            squares.resize( squares.size() + 1 );
            Square & s = squares[squares.size() - 1];
            s.setQuad(Vec3(-1., -1., 0.), Vec3(1., 0, 0.), Vec3(0., 1, 0.), 2., 2.);
            s.scale(Vec3(2., 2., 1.));
            s.translate(Vec3(0., 0., -2.));
            s.rotate_y(90);
            s.build_arrays();
            s.material.diffuse_material = Vec3( 1.,1.,1. );
            s.material.specular_material = Vec3( 1.,1.,1. );
            s.material.shininess = 16;
            s.material.myTexture = 0;
        }

        { //Right Wall
            squares.resize( squares.size() + 1 );
            Square & s = squares[squares.size() - 1];
            s.setQuad(Vec3(-1., -1., 0.), Vec3(1., 0, 0.), Vec3(0., 1, 0.), 2., 2.);
            s.translate(Vec3(0., 0., -2.));
            s.scale(Vec3(2., 2., 1.));
            s.rotate_y(-90);
            s.build_arrays();
            s.material.diffuse_material = Vec3( 1.,1.,1. );
            s.material.specular_material = Vec3( 1.,1.,1. );
            s.material.shininess = 16;
            s.material.myTexture = 0;
        }

        { //Floor
            squares.resize( squares.size() + 1 );
            Square & s = squares[squares.size() - 1];
            s.setQuad(Vec3(-1., -1., 0.), Vec3(1., 0, 0.), Vec3(0., 1, 0.), 2., 2.);
            s.translate(Vec3(0., 0., -2.));
            s.scale(Vec3(2., 2., 1.));
            s.rotate_x(-90);
            s.build_arrays();
            s.material.diffuse_material = Vec3( 1.,1.,1. );
            s.material.specular_material = Vec3( 1.,1.,1. );
            s.material.shininess = 16;
            textures.resize( textures.size() + 1);
            Image & texture = textures[textures.size() - 1];
            texture =  s.material.loadPPM("./img/textureBox/floor.ppm", textures.size() - 1);
        }

        { //Ceiling
            squares.resize( squares.size() + 1 );
            Square & s = squares[squares.size() - 1];
            s.setQuad(Vec3(-1., -1., 0.), Vec3(1., 0, 0.), Vec3(0., 1, 0.), 2., 2.);
            s.translate(Vec3(0., 0., -2.));
            s.scale(Vec3(2., 2., 1.));
            s.rotate_x(90);
            s.build_arrays();
            s.material.diffuse_material = Vec3( 1.,1.,1. );
            s.material.specular_material = Vec3( 1.,1.,1. );
            s.material.shininess = 16;
            s.material.myTexture = 1;
        }

        { //Front Wall
            squares.resize( squares.size() + 1 );
            Square & s = squares[squares.size() - 1];
            s.setQuad(Vec3(-1., -1., 0.), Vec3(1., 0, 0.), Vec3(0., 1, 0.), 2., 2.);
            s.translate(Vec3(0., 0., -2.));
            s.scale(Vec3(2., 2., 1.));
            s.rotate_y(180);
            s.build_arrays();
            s.material.diffuse_material = Vec3( 1.,1.,1. );
            s.material.specular_material = Vec3( 1.,1.,1. );
            s.material.shininess = 16;
            s.material.myTexture = 0;
        }


        { //GLASS Sphere

            spheres.resize( spheres.size() + 1 );
            Sphere & s = spheres[spheres.size() - 1];
            s.m_center = Vec3(1.0, -1.25, 0.5);
            s.m_radius = 0.75f;
            s.build_arrays();
            s.material.type = Material_Glass;
            s.material.diffuse_material = Vec3( 0.,1.,0. );
            s.material.specular_material = Vec3( 1.,0.,0. );
            s.material.shininess = 16;
            s.material.transparency = 1.0;
            s.material.index_medium = 1.5;
        }


        { //MIRRORED Sphere
            spheres.resize( spheres.size() + 1 );
            Sphere & s = spheres[spheres.size() - 1];
            s.m_center = Vec3(-1.0, -1.25, -0.5);
            s.m_radius = 0.75f;
            s.build_arrays();
            s.material.type = Material_Mirror;
            s.material.diffuse_material = Vec3( 1.,0.,1. );
            s.material.specular_material = Vec3(  1.,1.,1. );
            s.material.shininess = 16;
            s.material.transparency = 0.;
            s.material.index_medium = 0.;
        }

    }

    void setup_cornell_box_version_mesh(){
        meshes.clear();
        spheres.clear();
        squares.clear();
        lights.clear();
        textures.clear();

        //Nouvelle lumière
        {
            lights.resize(lights.size() + 1);
            Light &light = lights[lights.size() - 1];
            light.pos = Vec3(0.0, 1.0, 0.0);
            light.radius = 2.5f;
            light.powerCorrection = .04f;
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
            s.material.diffuse_material = Vec3( 1.,1.,1. );
            s.material.specular_material = Vec3( 1.,1.,1. );
            s.material.shininess = 16;
            textures.resize( textures.size() + 1);
            Image & texture = textures[textures.size() - 1];
            texture =  s.material.loadPPM("./img/textureBox/brickWall.ppm", textures.size() - 1);
        }

        { //Left Wall

            squares.resize( squares.size() + 1 );
            Square & s = squares[squares.size() - 1];
            s.setQuad(Vec3(-1., -1., 0.), Vec3(1., 0, 0.), Vec3(0., 1, 0.), 2., 2.);
            s.scale(Vec3(2., 2., 1.));
            s.translate(Vec3(0., 0., -2.));
            s.rotate_y(90);
            s.build_arrays();
            s.material.diffuse_material = Vec3( 1.,1.,1. );
            s.material.specular_material = Vec3( 1.,1.,1. );
            s.material.shininess = 16;
            s.material.myTexture = 0;
        }

        { //Right Wall
            squares.resize( squares.size() + 1 );
            Square & s = squares[squares.size() - 1];
            s.setQuad(Vec3(-1., -1., 0.), Vec3(1., 0, 0.), Vec3(0., 1, 0.), 2., 2.);
            s.translate(Vec3(0., 0., -2.));
            s.scale(Vec3(2., 2., 1.));
            s.rotate_y(-90);
            s.build_arrays();
            s.material.diffuse_material = Vec3( 1.,1.,1. );
            s.material.specular_material = Vec3( 1.,1.,1. );
            s.material.shininess = 16;
            s.material.myTexture = 0;
        }

        { //Floor
            squares.resize( squares.size() + 1 );
            Square & s = squares[squares.size() - 1];
            s.setQuad(Vec3(-1., -1., 0.), Vec3(1., 0, 0.), Vec3(0., 1, 0.), 2., 2.);
            s.translate(Vec3(0., 0., -2.));
            s.scale(Vec3(2., 2., 1.));
            s.rotate_x(-90);
            s.build_arrays();
            s.material.diffuse_material = Vec3( 1.,1.,1. );
            s.material.specular_material = Vec3( 1.,1.,1. );
            s.material.shininess = 16;
            textures.resize( textures.size() + 1);
            Image & texture = textures[textures.size() - 1];
            texture =  s.material.loadPPM("./img/textureBox/floor.ppm", textures.size() - 1);
        }

        { //Ceiling
            squares.resize( squares.size() + 1 );
            Square & s = squares[squares.size() - 1];
            s.setQuad(Vec3(-1., -1., 0.), Vec3(1., 0, 0.), Vec3(0., 1, 0.), 2., 2.);
            s.translate(Vec3(0., 0., -2.));
            s.scale(Vec3(2., 2., 1.));
            s.rotate_x(90);
            s.build_arrays();
            s.material.diffuse_material = Vec3( 1.,1.,1. );
            s.material.specular_material = Vec3( 1.,1.,1. );
            s.material.shininess = 16;
            s.material.myTexture = 1;
        }

        { //Front Wall
            squares.resize( squares.size() + 1 );
            Square & s = squares[squares.size() - 1];
            s.setQuad(Vec3(-1., -1., 0.), Vec3(1., 0, 0.), Vec3(0., 1, 0.), 2., 2.);
            s.translate(Vec3(0., 0., -2.));
            s.scale(Vec3(2., 2., 1.));
            s.rotate_y(180);
            s.build_arrays();
            s.material.diffuse_material = Vec3( 1.,1.,1. );
            s.material.specular_material = Vec3( 1.,1.,1. );
            s.material.shininess = 16;
            s.material.myTexture = 0;
        }

        { //MIRRORED Sphere
            spheres.resize( spheres.size() + 1 );
            Sphere & s = spheres[spheres.size() - 1];
            s.m_center = Vec3(-1.0, 1.25, -1);
            s.m_radius = 0.75f;
            s.build_arrays();
            s.material.type = Material_Mirror;
            s.material.diffuse_material = Vec3( 1.,0.,1. );
            s.material.specular_material = Vec3(  1.,1.,1. );
            s.material.shininess = 16;
            s.material.transparency = 0.;
            s.material.index_medium = 0.;
        }


        {
            meshes.resize( meshes.size() + 1 );
            Mesh & m = meshes[meshes.size() - 1];
            m.loadOFF("data/denis.off");
            m.translate(Vec3(-1.0, -1.25, -0.5));
            m.build_arrays();
            m.material.diffuse_material = Vec3( 1.,0.,0. );
            m.material.specular_material = Vec3( 0.2,0.2,0.2 );
            m.material.shininess = 20;
            textures.resize( textures.size() + 1);
            Image & texture = textures[textures.size() - 1];
            texture =  m.material.loadPPM("./img/sphereTextures/s5.ppm", textures.size() - 1);
        }

        {
            meshes.resize( meshes.size() + 1 );
            Mesh & m = meshes[meshes.size() - 1];
            m.loadOFF("data/rhino.off");
            m.translate(Vec3(1.0, -1.25, 0.5));
            m.build_arrays();
            m.material.diffuse_material = Vec3( 1.,0.,0. );
            m.material.specular_material = Vec3( 0.2,0.2,0.2 );
            m.material.shininess = 20;
            textures.resize( textures.size() + 1);
            Image & texture = textures[textures.size() - 1];
            texture =  m.material.loadPPM("./img/sphereTextures/s4.ppm", textures.size() - 1);
        }
    }

    void setup_mesh_triangle() {
        meshes.clear();
        spheres.clear();
        squares.clear();
        lights.clear();
        textures.clear();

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
        textures.clear();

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
            textures.resize( textures.size() + 1);
            Image & texture = textures[textures.size() - 1];
            texture =  m.material.loadPPM("./img/sphereTextures/s5.ppm", textures.size() - 1);
        }

    }

};



#endif
