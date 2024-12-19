#include "Mesh.h"
#include <iostream>
#include <fstream>

void Mesh::loadOFF (const std::string & filename) {
    std::ifstream in(filename.c_str());
    if (!in) {
        std::cerr << "Erreur : Impossible d'ouvrir le fichier " << filename << std::endl;
        exit(EXIT_FAILURE);
    }

    std::string offString;
    unsigned int sizeV, sizeT, tmp;

    // Lire l'en-tête et les tailles
    in >> offString;
    if (offString != "OFF") {
        std::cerr << "Erreur : Le fichier " << filename << " n'est pas au format OFF." << std::endl;
        exit(EXIT_FAILURE);
    }

    in >> sizeV >> sizeT >> tmp;
    std::cout << "Chargement OFF : " << sizeV << " sommets, " << sizeT << " triangles." << std::endl;

    // Allouer la mémoire
    vertices.resize(sizeV);
    triangles.resize(sizeT);

    // Lire les positions des sommets
    for (unsigned int i = 0; i < sizeV; i++) {
        in >> vertices[i].position[0] >> vertices[i].position[1] >> vertices[i].position[2];
        std::cout << "Sommet " << i << " : (" << vertices[i].position[0] << ", " << vertices[i].position[1] << ", " << vertices[i].position[2] << ")" << std::endl;
    }

    // Lire les indices des triangles
    int s;
    for (unsigned int i = 0; i < sizeT; i++) {
        in >> s; // Nombre de sommets pour cette face (doit être 3 pour un triangle)
        if (s != 3) {
            std::cerr << "Erreur : Face non triangulaire détectée !" << std::endl;
            exit(EXIT_FAILURE);
        }
        in >> triangles[i].v[0] >> triangles[i].v[1] >> triangles[i].v[2];
        std::cout << "Triangle " << i << " : " << triangles[i].v[0] << ", " << triangles[i].v[1] << ", " << triangles[i].v[2] << std::endl;
    }

    in.close();
    std::cout << "Fichier OFF chargé avec succès !" << std::endl;
}


void Mesh::recomputeNormals () {
    for (unsigned int i = 0; i < vertices.size (); i++)
        vertices[i].normal = Vec3 (0.0, 0.0, 0.0);
    for (unsigned int i = 0; i < triangles.size (); i++) {
        Vec3 e01 = vertices[triangles[i].v[1]].position -  vertices[triangles[i].v[0]].position;
        Vec3 e02 = vertices[triangles[i].v[2]].position -  vertices[triangles[i].v[0]].position;
        Vec3 n = Vec3::cross (e01, e02);
        n.normalize ();
        for (unsigned int j = 0; j < 3; j++)
            vertices[triangles[i].v[j]].normal += n;
    }
    for (unsigned int i = 0; i < vertices.size (); i++)
        vertices[i].normal.normalize ();
}

void Mesh::centerAndScaleToUnit () {
    Vec3 c(0,0,0);
    for  (unsigned int i = 0; i < vertices.size (); i++)
        c += vertices[i].position;
    c /= vertices.size ();
    float maxD = (vertices[0].position - c).length();
    for (unsigned int i = 0; i < vertices.size (); i++){
        float m = (vertices[i].position - c).length();
        if (m > maxD)
            maxD = m;
    }
    for  (unsigned int i = 0; i < vertices.size (); i++)
        vertices[i].position = (vertices[i].position - c) / maxD;
}
