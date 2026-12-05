#include "GLTexture.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>

GLTexture::GLTexture()
{
    texturename[0] = '\0';
    texture[0] = 0;
    width = 0;
    height = 0;
}

GLTexture::~GLTexture()
{
}

void GLTexture::Use()
{
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, texture[0]);
}

void GLTexture::LoadBMP(const char* name)
{
    if (!name || name[0] == '\0') return;
    strcpy_s(texturename, name);

    FILE* f = NULL;
    fopen_s(&f, name, "rb");
    if (!f)
    {
        char msg[400];
        sprintf_s(msg, "Could not open the picture \"%s\".\nPut the .bmp file in the same folder as sample.cpp.", name);
        MessageBoxA(NULL, msg, "GLTexture::LoadBMP", MB_ICONWARNING);
        return;
    }

    BITMAPFILEHEADER fh;
    BITMAPINFOHEADER ih;
    if (fread(&fh, sizeof(fh), 1, f) != 1 || fread(&ih, sizeof(ih), 1, f) != 1)
    {
        fclose(f);
        return;
    }

    if (fh.bfType != 0x4D42 || (ih.biBitCount != 24 && ih.biBitCount != 32) || ih.biCompression != BI_RGB)
    {
        char msg[400];
        sprintf_s(msg, "\"%s\" is not a 24-bit .bmp picture.\nOpen it in Paint and use Save as > 24-bit Bitmap.", name);
        MessageBoxA(NULL, msg, "GLTexture::LoadBMP", MB_ICONWARNING);
        fclose(f);
        return;
    }

    width = ih.biWidth;
    height = ih.biHeight < 0 ? -ih.biHeight : ih.biHeight;
    int bytes = ih.biBitCount / 8;
    int rowSize = (width * bytes + 3) / 4 * 4;

    unsigned char* row = (unsigned char*)malloc(rowSize);
    unsigned char* data = (unsigned char*)malloc(width * height * 3);
    if (!row || !data)
    {
        free(row);
        free(data);
        fclose(f);
        return;
    }

    fseek(f, fh.bfOffBits, SEEK_SET);
    for (int y = 0; y < height; y++)
    {
        fread(row, 1, rowSize, f);
        int dy = ih.biHeight < 0 ? height - 1 - y : y;
        for (int x = 0; x < width; x++)
        {
            unsigned char* d = data + (dy * width + x) * 3;
            d[0] = row[x * bytes + 2]; // R
            d[1] = row[x * bytes + 1]; // G
            d[2] = row[x * bytes + 0]; // B
        }
    }

    fclose(f);
    free(row);

    glGenTextures(1, &texture[0]);
    glBindTexture(GL_TEXTURE_2D, texture[0]);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    gluBuild2DMipmaps(GL_TEXTURE_2D, GL_RGB, width, height, GL_RGB, GL_UNSIGNED_BYTE, data);
    glBindTexture(GL_TEXTURE_2D, 0);

    free(data);
}
