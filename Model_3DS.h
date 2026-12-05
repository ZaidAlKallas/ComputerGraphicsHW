#pragma once

#include <windows.h>
#include <gl/gl.h>
#include <gl/glu.h>
#include <cstdio>
#include "GLTexture.h"

class Model_3DS
{
public:
    struct Vector
    {
        float x;
        float y;
        float z;
    };

    struct Color
    {
        unsigned char r;
        unsigned char g;
        unsigned char b;
        unsigned char a;
    };

    struct Material
    {
        char name[80];
        GLTexture tex;
        bool textured;
        Color color;
    };

    struct MaterialFaces
    {
        unsigned short* subFaces;
        int numSubFaces;
        int MatIndex;
    };

    struct Object
    {
        char name[80];
        float* Vertexes;
        float* Normals;
        float* TexCoords;
        unsigned short* Faces;
        int numFaces;
        int numMatFaces;
        int numVerts;
        int numTexCoords;
        bool textured;
        MaterialFaces* MatFaces;
        Vector pos;
        Vector rot;
    };

    char modelname[260];
    int numObjects;
    int numMaterials;
    int totalVerts;
    int totalFaces;
    bool shownormals;
    Material* Materials;
    Object* Objects;
    Vector pos;
    Vector rot;
    float scale;
    bool lit;
    bool visible;

    Model_3DS();
    ~Model_3DS();

    void Load(const char* name);
    void Draw();

private:
    struct ChunkHeader
    {
        unsigned short id;
        unsigned int len;
    };

    FILE* bin3ds;

    void ReadChunk(ChunkHeader* h);
    void MainChunkProcessor(long length, long findex);
    void EditChunkProcessor(long length, long findex);
    void MaterialChunkProcessor(long length, long findex, int matindex);
    void MaterialNameProcessor(long length, long findex, int matindex);
    void DiffuseColorChunkProcessor(long length, long findex, int matindex);
    void FloatColorChunkProcessor(long length, long findex, int matindex);
    void IntColorChunkProcessor(long length, long findex, int matindex);
    void ObjectChunkProcessor(long length, long findex, int objindex);
    void TriangularMeshChunkProcessor(long length, long findex, int objindex);
    void VertexListChunkProcessor(long length, long findex, int objindex);
    void FacesDescriptionChunkProcessor(long length, long findex, int objindex);
    void FacesMaterialsListChunkProcessor(long length, long findex, int objindex, int subfacesindex);
    void MappingCoordinatesListChunkProcessor(long length, long findex, int objindex);
    void CalculateNormals();
};
