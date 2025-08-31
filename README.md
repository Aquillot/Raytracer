# Ray Tracing Project

## Description
This project implements a basic ray tracing engine in C++. It includes various geometric shapes such as spheres, squares and some more complex like meshes (loaded from .off files) and supports different materials like mirrors and glass. The project also includes lighting models and shadows. 
You can find more explanation and details thanks to both of my reports (available in French only):
- [PROJET_HAI719I_Hugo-Vaillant_Phase-1-2.pdf](./PROJET_HAI719I_Hugo-Vaillant_Phase-1-2.pdf)
- [PROJET_HAI719I_Hugo-Vaillant_Phase-3-4.pdf](./PROJET_HAI719I_Hugo-Vaillant_Phase-3-4.pdf)

## Features
- Ray tracing with support for spheres and squares.
- Different materials: diffuse, mirror, and glass.
- Lighting models with hard and soft shadows.
- Texture mapping for objects.

## How to Build
1. Ensure you have a C++ compiler installed.
2. Clone the repository.
3. Navigate to the project directory.
4. Run `make` to build the project.

## How to Run
1. After building, run the executable generated in the project directory.
2. The program will render the scene and output the result.

## Files Overview

### `src/Vec3.h`
Defines the `Vec3` class for 3D vector operations, including basic arithmetic, normalization, and cross/dot products.

### `src/Ray.h`
Defines the `Ray` class, representing a ray with an origin and direction.

### `src/Mesh.h`
Defines the `Mesh` class, which represents a 3D mesh composed of vertices and triangles. It includes methods for transforming the mesh and computing intersections with rays.

### `src/MeshTriangle.h`
Defines the `MeshTriangle` struct, representing a triangle in a mesh with vertex indices.

### `src/MeshVertex.h`
Defines the `MeshVertex` struct, representing a vertex in a mesh with position, normal, and UV coordinates.

### `src/Sphere.h`
Defines the `Sphere` class, representing a sphere with a center and radius. It includes methods for computing intersections with rays.

### `src/Square.h`
Defines the `Square` class, representing a square with a bottom-left corner, right vector, and up vector. It includes methods for setting up the square and computing intersections with rays.

### `src/Scene.h`
Defines the `Scene` class, which contains a collection of meshes, spheres, squares, and lights. It includes methods for setting up different scenes, computing ray intersections, and performing recursive ray tracing.

### `src/Light.h`
Defines the `Light` struct, representing a light source with position, radius, and material properties. It supports both spherical and quad lights.

### `src/Material.h`
Defines the `Material` struct, representing the material properties of objects, including diffuse, specular, and ambient components, as well as shininess and transparency.

### `src/Image.h`
Defines the `Image` class, which handles loading and manipulating image textures.

### `src/Line.h`
Defines the `Line` class, representing a line with an origin and direction. It includes methods for projecting a point onto the line and calculating the distance from a point to the line.

### `src/Triangle.h`
Defines the `Triangle` class, representing a triangle with three vertices. It includes methods for computing intersections with rays and calculating the area and normal of the triangle.

### `src/Plane.h`
Defines the `Plane` class, representing a plane with a normal and a point. It includes methods for computing intersections with rays and checking if a point lies on the plane.

### `src/ImageLoader.h`
Defines the `ImageLoader` class, which handles loading image files into memory. It supports various image formats and provides methods for accessing pixel data.

### `src/KdTree.h`
Defines the `KDTree` class, which is a spatial data structure used to organize points in a k-dimensional space. It includes methods for building the tree, calculating bounding boxes, and performing ray-triangle intersection tests.

### `src/MatrixUtilities.h`
Defines various utility functions for matrix operations, including matrix multiplication, inversion, and transformation.

### `src/Camera.h`
Defines the `Camera` class, representing a camera in the scene. It includes methods for setting the camera's position, orientation, and field of view, as well as generating rays for ray tracing.

## License
This project is licensed under the MIT License.

## Acknowledgements
This project was developed using C++ and various libraries for mathematical operations and image handling.