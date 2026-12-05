#pragma once
#include <cmath>

typedef float M3DVector2f[2];
typedef float M3DVector3f[3];
typedef float M3DVector4f[4];
typedef float M3DMatrix33f[9];
typedef float M3DMatrix44f[16];

// Computes the plane equation (A, B, C, D) from 3 points on the plane
void m3dGetPlaneEquation(M3DVector4f vPlaneEq, const M3DVector3f p1, const M3DVector3f p2, const M3DVector3f p3);

// Builds a 4x4 planar shadow projection matrix for the given plane and light position
void m3dMakePlanarShadowMatrix(M3DMatrix44f proj, const M3DVector4f planeEq, const float* vLightPos);
