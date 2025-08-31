#ifndef KDTREE_H
#define KDTREE_H

#include <memory>
#include <algorithm>
#include <cfloat>

#include "Triangle.h" // Include the RayTriangleIntersection structure
#include "MeshTriangle.h"
#include "MeshVertex.h"
#include "Ray.h"


// Node of the KD-Tree
struct KDNode {
    std::unique_ptr<KDNode> left;   // Left child
    std::unique_ptr<KDNode> right;  // Right child
    std::vector<unsigned int> primitives; // Indices of the triangles in the mesh
    Vec3 minBound, maxBound;        // Bounding box

    KDNode() : left(nullptr), right(nullptr) {}
};


class KDTree {
public:
    std::unique_ptr<KDNode> root;   // Root of the KD-Tree
    unsigned int maxDepth;          // Maximum depth of the tree
    unsigned int maxPrimitives;     // Maximum number of primitives in a leaf

    KDTree(const std::vector<MeshVertex>& vertices, const std::vector<MeshTriangle>& triangles,
           unsigned int maxDepth = 10, unsigned int maxPrimitives = 4)
        : maxDepth(maxDepth), maxPrimitives(maxPrimitives) {
        std::vector<unsigned int> primitiveIndices(triangles.size());
        for (unsigned int i = 0; i < triangles.size(); ++i) {
            primitiveIndices[i] = i;
        }
        root = build(vertices, triangles, primitiveIndices, 0);
    }


    std::unique_ptr<KDNode> build(const std::vector<MeshVertex>& vertices,
                                  const std::vector<MeshTriangle>& triangles,
                                  const std::vector<unsigned int>& primitiveIndices,
                                  unsigned int depth) {
        std::unique_ptr<KDNode> node = std::make_unique<KDNode>();

        // Calculating the bounding box of the node
        calculateBoundingBox(vertices, triangles, primitiveIndices, node->minBound, node->maxBound);

        // Base case: if the maximum depth is reached or if the number of primitives is small
        if (depth >= maxDepth || primitiveIndices.size() <= maxPrimitives) {
            node->primitives = primitiveIndices; // Store the indices of the primitives
            return node;
        }

        // Choosing the axis to split
        int axis = depth % 3; // Cycle through the x, y, z axes
        float split = (node->minBound[axis] + node->maxBound[axis]) * 0.5f; // Cut the box in half

        // Separate the primitives into two groups
        std::vector<unsigned int> leftPrimitives, rightPrimitives;
        for (unsigned int index : primitiveIndices) {
            const MeshTriangle& triangle = triangles[index];
            float centroid = (vertices[triangle[0]].position[axis] +
                              vertices[triangle[1]].position[axis] +
                              vertices[triangle[2]].position[axis]) / 3.0f;
            if (centroid < split)
                leftPrimitives.push_back(index);
            else
                rightPrimitives.push_back(index);
        }

        if (leftPrimitives.empty() || rightPrimitives.empty()) {
            node->primitives = primitiveIndices;
            return node;
        }

        // Recursively build the left and right children
        node->left = build(vertices, triangles, leftPrimitives, depth + 1);
        node->right = build(vertices, triangles, rightPrimitives, depth + 1);

        return node;
    }

    void calculateBoundingBox(const std::vector<MeshVertex>& vertices,
                              const std::vector<MeshTriangle>& triangles,
                              const std::vector<unsigned int>& primitiveIndices,
                              Vec3& minBound, Vec3& maxBound) {
        minBound = Vec3(FLT_MAX, FLT_MAX, FLT_MAX);
        maxBound = Vec3(-FLT_MAX, -FLT_MAX, -FLT_MAX);

        for (unsigned int index : primitiveIndices) {
            const MeshTriangle& triangle = triangles[index];
            for (int i = 0; i < 3; ++i) {
                const Vec3& position = vertices[triangle[i]].position;
                for (int j = 0; j < 3; ++j) {
                    minBound[j] = std::min(minBound[j], position[j]);
                    maxBound[j] = std::max(maxBound[j], position[j]);
                }
            }
        }
    }

    RayTriangleIntersection intersect(const Ray& ray, const std::vector<MeshVertex>& vertices,
                                      const std::vector<MeshTriangle>& triangles) const {
        RayTriangleIntersection closestIntersection;
        closestIntersection.intersectionExists = false;
        closestIntersection.t = FLT_MAX;

        intersectNode(ray, vertices, triangles, root.get(), closestIntersection);

        return closestIntersection;
    }

private:

    void intersectNode(const Ray& ray, const std::vector<MeshVertex>& vertices,
                   const std::vector<MeshTriangle>& triangles, KDNode* node,
                   RayTriangleIntersection& closestIntersection) const {
        // Base case: if the ray does not intersect the bounding box of the node
        if (!intersectAABB(ray, node->minBound, node->maxBound))
            return;

        // Base case: if the node is a leaf
        if (!node->left && !node->right) {
            for (unsigned int index : node->primitives) {
                const MeshTriangle& triangle = triangles[index];
                Triangle tri(vertices[triangle[0]].position,
                             vertices[triangle[1]].position,
                             vertices[triangle[2]].position);
                RayTriangleIntersection intersection = tri.getIntersection(ray);
                if (intersection.intersectionExists && intersection.t < closestIntersection.t) {
                    closestIntersection = intersection;
                    closestIntersection.tIndex = index;
                }
            }
            return;
        }

        // Otherwise, recursively intersect the children
        if (node->left)
            intersectNode(ray, vertices, triangles, node->left.get(), closestIntersection);
        if (node->right)
            intersectNode(ray, vertices, triangles, node->right.get(), closestIntersection);
    }


    bool intersectAABB(const Ray& ray, const Vec3& minBound, const Vec3& maxBound) const {
        float tNear = -FLT_MAX, tFar = FLT_MAX;

        for (int i = 0; i < 3; ++i) {
            float invD = 1.0f / ray.direction()[i];
            float t1 = (minBound[i] - ray.origin()[i]) * invD;
            float t2 = (maxBound[i] - ray.origin()[i]) * invD;

            if (t1 > t2) std::swap(t1, t2);

            tNear = std::max(tNear, t1);
            tFar = std::min(tFar, t2);

            if (tNear > tFar) return false;
        }

        return true;
    }
};

#endif
