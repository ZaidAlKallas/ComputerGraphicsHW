#pragma once

#include <windows.h>
#include <gl/gl.h>
#include <gl/glu.h>

class GLTexture
{
public:
    char texturename[260];
    GLuint texture[1];
    int width;
    int height;

    GLTexture();
    ~GLTexture();

    void Use();
    void LoadBMP(const char* name);
};
