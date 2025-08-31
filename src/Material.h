#ifndef MATERIAL_H
#define MATERIAL_H

#include "imageLoader.h"
#include "Vec3.h"
#include <cmath>
#include <filesystem>
#include <GL/glut.h>

enum MaterialType {
    Material_Diffuse_Blinn_Phong ,
    Material_Glass,
    Material_Mirror
};

struct Image {
    int width;
    int height;
    std::vector<unsigned char> data; // Store the image data in a vector
};


struct Material {
    Vec3 ambient_material;
    Vec3 diffuse_material;
    Vec3 specular_material;
    int myTexture = -1;
    double shininess;

    float index_medium;
    float transparency;

    MaterialType type;

    Material() {
        type = Material_Diffuse_Blinn_Phong;
        transparency = 0.0;
        index_medium = 1.0;
        ambient_material = Vec3(0., 0., 0.);
    }


    Image loadPPM(const std::string& filename, int newIndex = -1) {

        std::ifstream file(filename, std::ios::binary);
        if (!file) {
            throw std::runtime_error("Could not open the PPM file");
        }

        std::string header;
        file >> header;

        if (header != "P6") {
            throw std::runtime_error("PPM file is not in P6 format");
        }

        int width, height, maxColorValue;
        file.ignore(256, '\n'); // Ignore the rest of the header line
        while (file.peek() == '#') { // Ignore comments
            file.ignore(256, '\n');
        }
        file >> width >> height >> maxColorValue;
        file.ignore(256, '\n'); // Ignore the rest of the header line

        if (maxColorValue != 255) {
            throw std::runtime_error("The PPM file must have 8-bit color");
        }

        std::vector<unsigned char> data(width * height * 3);
        file.read(reinterpret_cast<char*>(data.data()), data.size());

        if (!file) {
            throw std::runtime_error("Error reading the image data");
        }

        myTexture = newIndex;
        return {width, height, std::move(data)};
    }


    Vec3 getTextureColor(Image& texture, float u, float v) {
        u = std::fmod(std::fmod(u, 1.0f) + 1.0f, 1.0f);
        v = std::fmod(std::fmod(v, 1.0f) + 1.0f, 1.0f);

        int x = static_cast<int>(u * texture.width) % texture.width;
        int y = static_cast<int>(v * texture.height) % texture.height;

        int index = (y * texture.width + x) * 3; // 3 canaux (R, G, B)
        return Vec3(
            texture.data[index] / 255.0,
            texture.data[index + 1] / 255.0,
            texture.data[index + 2] / 255.0
        );
    }

};



#endif // MATERIAL_H
