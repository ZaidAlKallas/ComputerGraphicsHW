#include "math3d.h"

void m3dGetPlaneEquation(M3DVector4f vPlaneEq, const M3DVector3f p1, const M3DVector3f p2, const M3DVector3f p3)
{
    float v1x = p3[0] - p1[0];
    float v1y = p3[1] - p1[1];
    float v1z = p3[2] - p1[2];

    float v2x = p2[0] - p1[0];
    float v2y = p2[1] - p1[1];
    float v2z = p2[2] - p1[2];

    // Cross product v1 x v2
    float nx = v1y * v2z - v1z * v2y;
    float ny = v1z * v2x - v1x * v2z;
    float nz = v1x * v2y - v1y * v2x;

    float len = std::sqrt(nx * nx + ny * ny + nz * nz);
    if (len == 0.0f) len = 1.0f;

    vPlaneEq[0] = nx / len;
    vPlaneEq[1] = ny / len;
    vPlaneEq[2] = nz / len;
    vPlaneEq[3] = -(vPlaneEq[0] * p3[0] + vPlaneEq[1] * p3[1] + vPlaneEq[2] * p3[2]);
}

void m3dMakePlanarShadowMatrix(M3DMatrix44f proj, const M3DVector4f planeEq, const float* vLightPos)
{
    float a = planeEq[0];
    float b = planeEq[1];
    float c = planeEq[2];
    float d = planeEq[3];

    float dx = -vLightPos[0];
    float dy = -vLightPos[1];
    float dz = -vLightPos[2];

    proj[0]  = b * dy + c * dz;
    proj[1]  = -a * dy;
    proj[2]  = -a * dz;
    proj[3]  = 0.0f;

    proj[4]  = -b * dx;
    proj[5]  = a * dx + c * dz;
    proj[6]  = -b * dz;
    proj[7]  = 0.0f;

    proj[8]  = -c * dx;
    proj[9]  = -c * dy;
    proj[10] = a * dx + b * dy;
    proj[11] = 0.0f;

    proj[12] = -d * dx;
    proj[13] = -d * dy;
    proj[14] = -d * dz;
    proj[15] = a * dx + b * dy + c * dz;
}
