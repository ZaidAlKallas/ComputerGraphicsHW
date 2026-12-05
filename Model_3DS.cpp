#include "Model_3DS.h"
#include <cmath>
#include <cstdlib>
#include <cstring>

// 3DS Chunk IDs
#define MAIN3DS       0x4D4D
#define EDIT3DS       0x3D3D
#define EDIT_MATERIAL 0xAFFF
#define MAT_NAME      0xA000
#define MAT_DIFFUSE   0xA020
#define COLOR_F       0x0010
#define COLOR_24      0x0011
#define LIN_COLOR_24  0x0012
#define LIN_COLOR_F   0x0013
#define EDIT_OBJECT   0x4000
#define OBJ_TRIMESH   0x4100
#define TRI_VERTEX    0x4110
#define TRI_FACE      0x4120
#define TRI_MATERIAL  0x4130
#define TRI_TEXCOORD  0x4140

Model_3DS::Model_3DS()
{
    modelname[0] = '\0';
    numObjects = 0;
    numMaterials = 0;
    totalVerts = 0;
    totalFaces = 0;
    shownormals = false;
    Materials = NULL;
    Objects = NULL;
    pos.x = pos.y = pos.z = 0.0f;
    rot.x = rot.y = rot.z = 0.0f;
    scale = 1.0f;
    lit = true;
    visible = true;
    bin3ds = NULL;
}

Model_3DS::~Model_3DS()
{
    if (Objects)
    {
        for (int i = 0; i < numObjects; i++)
        {
            delete[] Objects[i].Vertexes;
            delete[] Objects[i].Normals;
            delete[] Objects[i].TexCoords;
            delete[] Objects[i].Faces;
            if (Objects[i].MatFaces)
            {
                for (int j = 0; j < Objects[i].numMatFaces; j++)
                    delete[] Objects[i].MatFaces[j].subFaces;
                delete[] Objects[i].MatFaces;
            }
        }
        delete[] Objects;
    }
    delete[] Materials;
}

void Model_3DS::ReadChunk(ChunkHeader* h)
{
    h->id = 0;
    h->len = 0;
    fread(&h->id, sizeof(unsigned short), 1, bin3ds);
    fread(&h->len, sizeof(unsigned int), 1, bin3ds);
}

void Model_3DS::Load(const char* name)
{
    if (!name || name[0] == '\0') return;
    strcpy_s(modelname, name);

    bin3ds = NULL;
    fopen_s(&bin3ds, name, "rb");
    if (!bin3ds)
    {
        char msg[400];
        sprintf_s(msg, "Could not open the model \"%s\".\nPut the .3DS file in the same folder as sample.cpp.", name);
        MessageBoxA(NULL, msg, "Model_3DS::Load", MB_ICONWARNING);
        return;
    }

    ChunkHeader main;
    ReadChunk(&main);
    if (main.id == MAIN3DS)
    {
        MainChunkProcessor((long)main.len, ftell(bin3ds));
    }

    fclose(bin3ds);
    bin3ds = NULL;

    CalculateNormals();
}

void Model_3DS::MainChunkProcessor(long length, long findex)
{
    ChunkHeader h;
    long end = findex + length - 6;

    // First pass: count objects and materials
    fseek(bin3ds, findex, SEEK_SET);
    while (ftell(bin3ds) < end)
    {
        ReadChunk(&h);
        if (h.len < 6) break;
        if (h.id == EDIT3DS)
        {
            long editEnd = ftell(bin3ds) + (long)h.len - 6;
            ChunkHeader eh;
            while (ftell(bin3ds) < editEnd)
            {
                ReadChunk(&eh);
                if (eh.len < 6) break;
                if (eh.id == EDIT_MATERIAL) numMaterials++;
                else if (eh.id == EDIT_OBJECT) numObjects++;
                fseek(bin3ds, (long)eh.len - 6, SEEK_CUR);
            }
        }
        else
        {
            fseek(bin3ds, (long)h.len - 6, SEEK_CUR);
        }
    }

    if (numMaterials > 0)
    {
        Materials = new Material[numMaterials];
        for (int i = 0; i < numMaterials; i++)
        {
            Materials[i].name[0] = '\0';
            Materials[i].textured = false;
            Materials[i].color = { 200, 200, 200, 255 };
        }
    }

    if (numObjects > 0)
    {
        Objects = new Object[numObjects];
        for (int i = 0; i < numObjects; i++)
        {
            Objects[i].name[0] = '\0';
            Objects[i].Vertexes = NULL;
            Objects[i].Normals = NULL;
            Objects[i].TexCoords = NULL;
            Objects[i].Faces = NULL;
            Objects[i].numFaces = 0;
            Objects[i].numMatFaces = 0;
            Objects[i].numVerts = 0;
            Objects[i].numTexCoords = 0;
            Objects[i].textured = false;
            Objects[i].MatFaces = NULL;
            Objects[i].pos = { 0.0f, 0.0f, 0.0f };
            Objects[i].rot = { 0.0f, 0.0f, 0.0f };
        }
    }

    // Second pass: read data
    fseek(bin3ds, findex, SEEK_SET);
    while (ftell(bin3ds) < end)
    {
        ReadChunk(&h);
        if (h.len < 6) break;
        long nextPos = ftell(bin3ds) + (long)h.len - 6;
        if (h.id == EDIT3DS)
        {
            EditChunkProcessor((long)h.len, ftell(bin3ds));
        }
        fseek(bin3ds, nextPos, SEEK_SET);
    }
}

void Model_3DS::EditChunkProcessor(long length, long findex)
{
    ChunkHeader h;
    long end = findex + length - 6;
    int matIdx = 0;
    int objIdx = 0;

    fseek(bin3ds, findex, SEEK_SET);
    while (ftell(bin3ds) < end)
    {
        ReadChunk(&h);
        if (h.len < 6) break;
        long nextPos = ftell(bin3ds) + (long)h.len - 6;

        if (h.id == EDIT_MATERIAL && matIdx < numMaterials)
        {
            MaterialChunkProcessor((long)h.len, ftell(bin3ds), matIdx++);
        }
        else if (h.id == EDIT_OBJECT && objIdx < numObjects)
        {
            ObjectChunkProcessor((long)h.len, ftell(bin3ds), objIdx++);
        }

        fseek(bin3ds, nextPos, SEEK_SET);
    }
}

void Model_3DS::MaterialChunkProcessor(long length, long findex, int matindex)
{
    ChunkHeader h;
    long end = findex + length - 6;

    fseek(bin3ds, findex, SEEK_SET);
    while (ftell(bin3ds) < end)
    {
        ReadChunk(&h);
        if (h.len < 6) break;
        long nextPos = ftell(bin3ds) + (long)h.len - 6;

        if (h.id == MAT_NAME)
        {
            MaterialNameProcessor((long)h.len, ftell(bin3ds), matindex);
        }
        else if (h.id == MAT_DIFFUSE)
        {
            DiffuseColorChunkProcessor((long)h.len, ftell(bin3ds), matindex);
        }

        fseek(bin3ds, nextPos, SEEK_SET);
    }
}

void Model_3DS::MaterialNameProcessor(long length, long findex, int matindex)
{
    fseek(bin3ds, findex, SEEK_SET);
    int i = 0;
    char c = 0;
    while (i < 79 && fread(&c, 1, 1, bin3ds) == 1)
    {
        Materials[matindex].name[i++] = c;
        if (c == '\0') break;
    }
    Materials[matindex].name[79] = '\0';
}

void Model_3DS::DiffuseColorChunkProcessor(long length, long findex, int matindex)
{
    ChunkHeader h;
    long end = findex + length - 6;

    fseek(bin3ds, findex, SEEK_SET);
    while (ftell(bin3ds) < end)
    {
        ReadChunk(&h);
        if (h.len < 6) break;
        long nextPos = ftell(bin3ds) + (long)h.len - 6;

        if (h.id == COLOR_F || h.id == LIN_COLOR_F)
            FloatColorChunkProcessor((long)h.len, ftell(bin3ds), matindex);
        else if (h.id == COLOR_24 || h.id == LIN_COLOR_24)
            IntColorChunkProcessor((long)h.len, ftell(bin3ds), matindex);

        fseek(bin3ds, nextPos, SEEK_SET);
    }
}

void Model_3DS::FloatColorChunkProcessor(long length, long findex, int matindex)
{
    float r = 1.0f, g = 1.0f, b = 1.0f;
    fseek(bin3ds, findex, SEEK_SET);
    fread(&r, sizeof(float), 1, bin3ds);
    fread(&g, sizeof(float), 1, bin3ds);
    fread(&b, sizeof(float), 1, bin3ds);
    Materials[matindex].color.r = (unsigned char)(r * 255.0f);
    Materials[matindex].color.g = (unsigned char)(g * 255.0f);
    Materials[matindex].color.b = (unsigned char)(b * 255.0f);
    Materials[matindex].color.a = 255;
}

void Model_3DS::IntColorChunkProcessor(long length, long findex, int matindex)
{
    unsigned char r = 255, g = 255, b = 255;
    fseek(bin3ds, findex, SEEK_SET);
    fread(&r, 1, 1, bin3ds);
    fread(&g, 1, 1, bin3ds);
    fread(&b, 1, 1, bin3ds);
    Materials[matindex].color.r = r;
    Materials[matindex].color.g = g;
    Materials[matindex].color.b = b;
    Materials[matindex].color.a = 255;
}

void Model_3DS::ObjectChunkProcessor(long length, long findex, int objindex)
{
    ChunkHeader h;
    long end = findex + length - 6;

    fseek(bin3ds, findex, SEEK_SET);
    // Read null-terminated object name
    int i = 0;
    char c = 0;
    while (ftell(bin3ds) < end && fread(&c, 1, 1, bin3ds) == 1)
    {
        if (i < 79) Objects[objindex].name[i++] = c;
        if (c == '\0') break;
    }
    Objects[objindex].name[79] = '\0';

    while (ftell(bin3ds) < end)
    {
        ReadChunk(&h);
        if (h.len < 6) break;
        long nextPos = ftell(bin3ds) + (long)h.len - 6;

        if (h.id == OBJ_TRIMESH)
        {
            TriangularMeshChunkProcessor((long)h.len, ftell(bin3ds), objindex);
        }

        fseek(bin3ds, nextPos, SEEK_SET);
    }
}

void Model_3DS::TriangularMeshChunkProcessor(long length, long findex, int objindex)
{
    ChunkHeader h;
    long end = findex + length - 6;

    fseek(bin3ds, findex, SEEK_SET);
    while (ftell(bin3ds) < end)
    {
        ReadChunk(&h);
        if (h.len < 6) break;
        long nextPos = ftell(bin3ds) + (long)h.len - 6;

        if (h.id == TRI_VERTEX)
        {
            VertexListChunkProcessor((long)h.len, ftell(bin3ds), objindex);
        }
        else if (h.id == TRI_FACE)
        {
            FacesDescriptionChunkProcessor((long)h.len, ftell(bin3ds), objindex);
        }
        else if (h.id == TRI_TEXCOORD)
        {
            MappingCoordinatesListChunkProcessor((long)h.len, ftell(bin3ds), objindex);
        }

        fseek(bin3ds, nextPos, SEEK_SET);
    }
}

void Model_3DS::VertexListChunkProcessor(long length, long findex, int objindex)
{
    unsigned short numVerts = 0;
    fseek(bin3ds, findex, SEEK_SET);
    fread(&numVerts, sizeof(unsigned short), 1, bin3ds);

    Objects[objindex].numVerts = numVerts;
    totalVerts += numVerts;
    Objects[objindex].Vertexes = new float[numVerts * 3];

    for (int i = 0; i < numVerts; i++)
    {
        float x = 0.0f, y = 0.0f, z = 0.0f;
        fread(&x, sizeof(float), 1, bin3ds);
        fread(&y, sizeof(float), 1, bin3ds);
        fread(&z, sizeof(float), 1, bin3ds);

        // Convert 3DS (Z-up) to OpenGL (Y-up)
        Objects[objindex].Vertexes[i * 3 + 0] = x;
        Objects[objindex].Vertexes[i * 3 + 1] = z;
        Objects[objindex].Vertexes[i * 3 + 2] = -y;
    }
}

void Model_3DS::FacesDescriptionChunkProcessor(long length, long findex, int objindex)
{
    unsigned short numFaces = 0;
    long end = findex + length - 6;

    fseek(bin3ds, findex, SEEK_SET);
    fread(&numFaces, sizeof(unsigned short), 1, bin3ds);

    Objects[objindex].numFaces = numFaces * 3;
    totalFaces += numFaces;
    Objects[objindex].Faces = new unsigned short[numFaces * 3];

    for (int i = 0; i < numFaces; i++)
    {
        unsigned short a = 0, b = 0, c = 0, flags = 0;
        fread(&a, sizeof(unsigned short), 1, bin3ds);
        fread(&b, sizeof(unsigned short), 1, bin3ds);
        fread(&c, sizeof(unsigned short), 1, bin3ds);
        fread(&flags, sizeof(unsigned short), 1, bin3ds);

        Objects[objindex].Faces[i * 3 + 0] = a;
        Objects[objindex].Faces[i * 3 + 1] = b;
        Objects[objindex].Faces[i * 3 + 2] = c;
    }

    long subStart = ftell(bin3ds);
    ChunkHeader h;

    // Count material face groups
    int matGroupCount = 0;
    while (ftell(bin3ds) < end)
    {
        ReadChunk(&h);
        if (h.len < 6) break;
        if (h.id == TRI_MATERIAL) matGroupCount++;
        fseek(bin3ds, (long)h.len - 6, SEEK_CUR);
    }

    Objects[objindex].numMatFaces = matGroupCount;
    if (matGroupCount > 0)
    {
        Objects[objindex].MatFaces = new MaterialFaces[matGroupCount];
        for (int i = 0; i < matGroupCount; i++)
        {
            Objects[objindex].MatFaces[i].subFaces = NULL;
            Objects[objindex].MatFaces[i].numSubFaces = 0;
            Objects[objindex].MatFaces[i].MatIndex = 0;
        }

        fseek(bin3ds, subStart, SEEK_SET);
        int idx = 0;
        while (ftell(bin3ds) < end)
        {
            ReadChunk(&h);
            if (h.len < 6) break;
            long nextPos = ftell(bin3ds) + (long)h.len - 6;
            if (h.id == TRI_MATERIAL && idx < matGroupCount)
            {
                FacesMaterialsListChunkProcessor((long)h.len, ftell(bin3ds), objindex, idx++);
            }
            fseek(bin3ds, nextPos, SEEK_SET);
        }
    }
}

void Model_3DS::FacesMaterialsListChunkProcessor(long length, long findex, int objindex, int subfacesindex)
{
    char matName[80] = { 0 };
    fseek(bin3ds, findex, SEEK_SET);
    int i = 0;
    char c = 0;
    while (i < 79 && fread(&c, 1, 1, bin3ds) == 1)
    {
        matName[i++] = c;
        if (c == '\0') break;
    }
    matName[79] = '\0';

    int matIndex = 0;
    for (int m = 0; m < numMaterials; m++)
    {
        if (strcmp(matName, Materials[m].name) == 0)
        {
            matIndex = m;
            break;
        }
    }

    unsigned short numEntries = 0;
    fread(&numEntries, sizeof(unsigned short), 1, bin3ds);

    Objects[objindex].MatFaces[subfacesindex].MatIndex = matIndex;
    Objects[objindex].MatFaces[subfacesindex].numSubFaces = numEntries * 3;
    Objects[objindex].MatFaces[subfacesindex].subFaces = new unsigned short[numEntries * 3];

    for (int j = 0; j < numEntries; j++)
    {
        unsigned short faceIdx = 0;
        fread(&faceIdx, sizeof(unsigned short), 1, bin3ds);
        if (faceIdx * 3 + 2 < Objects[objindex].numFaces)
        {
            Objects[objindex].MatFaces[subfacesindex].subFaces[j * 3 + 0] = Objects[objindex].Faces[faceIdx * 3 + 0];
            Objects[objindex].MatFaces[subfacesindex].subFaces[j * 3 + 1] = Objects[objindex].Faces[faceIdx * 3 + 1];
            Objects[objindex].MatFaces[subfacesindex].subFaces[j * 3 + 2] = Objects[objindex].Faces[faceIdx * 3 + 2];
        }
    }
}

void Model_3DS::MappingCoordinatesListChunkProcessor(long length, long findex, int objindex)
{
    unsigned short numCoords = 0;
    fseek(bin3ds, findex, SEEK_SET);
    fread(&numCoords, sizeof(unsigned short), 1, bin3ds);

    Objects[objindex].numTexCoords = numCoords;
    Objects[objindex].TexCoords = new float[numCoords * 2];
    Objects[objindex].textured = true;

    for (int i = 0; i < numCoords; i++)
    {
        float u = 0.0f, v = 0.0f;
        fread(&u, sizeof(float), 1, bin3ds);
        fread(&v, sizeof(float), 1, bin3ds);
        Objects[objindex].TexCoords[i * 2 + 0] = u;
        Objects[objindex].TexCoords[i * 2 + 1] = v;
    }
}

void Model_3DS::CalculateNormals()
{
    for (int i = 0; i < numObjects; i++)
    {
        Object& obj = Objects[i];
        if (obj.numVerts <= 0 || obj.numFaces <= 0) continue;

        obj.Normals = new float[obj.numVerts * 3];
        for (int v = 0; v < obj.numVerts * 3; v++) obj.Normals[v] = 0.0f;

        for (int f = 0; f < obj.numFaces; f += 3)
        {
            unsigned short i0 = obj.Faces[f + 0];
            unsigned short i1 = obj.Faces[f + 1];
            unsigned short i2 = obj.Faces[f + 2];
            if (i0 >= obj.numVerts || i1 >= obj.numVerts || i2 >= obj.numVerts) continue;

            float x0 = obj.Vertexes[i0 * 3 + 0], y0 = obj.Vertexes[i0 * 3 + 1], z0 = obj.Vertexes[i0 * 3 + 2];
            float x1 = obj.Vertexes[i1 * 3 + 0], y1 = obj.Vertexes[i1 * 3 + 1], z1 = obj.Vertexes[i1 * 3 + 2];
            float x2 = obj.Vertexes[i2 * 3 + 0], y2 = obj.Vertexes[i2 * 3 + 1], z2 = obj.Vertexes[i2 * 3 + 2];

            float ux = x1 - x0, uy = y1 - y0, uz = z1 - z0;
            float vx = x2 - x0, vy = y2 - y0, vz = z2 - z0;

            float nx = uy * vz - uz * vy;
            float ny = uz * vx - ux * vz;
            float nz = ux * vy - uy * vx;

            obj.Normals[i0 * 3 + 0] += nx; obj.Normals[i0 * 3 + 1] += ny; obj.Normals[i0 * 3 + 2] += nz;
            obj.Normals[i1 * 3 + 0] += nx; obj.Normals[i1 * 3 + 1] += ny; obj.Normals[i1 * 3 + 2] += nz;
            obj.Normals[i2 * 3 + 0] += nx; obj.Normals[i2 * 3 + 1] += ny; obj.Normals[i2 * 3 + 2] += nz;
        }

        for (int v = 0; v < obj.numVerts; v++)
        {
            float nx = obj.Normals[v * 3 + 0];
            float ny = obj.Normals[v * 3 + 1];
            float nz = obj.Normals[v * 3 + 2];
            float len = std::sqrt(nx * nx + ny * ny + nz * nz);
            if (len > 0.00001f)
            {
                obj.Normals[v * 3 + 0] = nx / len;
                obj.Normals[v * 3 + 1] = ny / len;
                obj.Normals[v * 3 + 2] = nz / len;
            }
            else
            {
                obj.Normals[v * 3 + 1] = 1.0f;
            }
        }
    }
}

void Model_3DS::Draw()
{
    if (!visible || !Objects) return;

    glPushMatrix();
    glTranslatef(pos.x, pos.y, pos.z);
    glRotatef(rot.x, 1.0f, 0.0f, 0.0f);
    glRotatef(rot.y, 0.0f, 1.0f, 0.0f);
    glRotatef(rot.z, 0.0f, 0.0f, 1.0f);
    glScalef(scale, scale, scale);

    for (int i = 0; i < numObjects; i++)
    {
        Object& obj = Objects[i];
        if (!obj.Vertexes) continue;

        if (obj.numMatFaces > 0 && obj.MatFaces)
        {
            for (int m = 0; m < obj.numMatFaces; m++)
            {
                int matIdx = obj.MatFaces[m].MatIndex;
                bool hasTex = (Materials && matIdx >= 0 && matIdx < numMaterials && Materials[matIdx].tex.texture[0] != 0);

                if (hasTex)
                {
                    glEnable(GL_TEXTURE_2D);
                    Materials[matIdx].tex.Use();
                }
                else
                {
                    glDisable(GL_TEXTURE_2D);
                }

                glBegin(GL_TRIANGLES);
                for (int f = 0; f < obj.MatFaces[m].numSubFaces; f++)
                {
                    unsigned short vIdx = obj.MatFaces[m].subFaces[f];
                    if (vIdx >= obj.numVerts) continue;

                    if (obj.Normals)
                        glNormal3f(obj.Normals[vIdx * 3 + 0], obj.Normals[vIdx * 3 + 1], obj.Normals[vIdx * 3 + 2]);
                    if (hasTex && obj.TexCoords && vIdx < obj.numTexCoords)
                        glTexCoord2f(obj.TexCoords[vIdx * 2 + 0], obj.TexCoords[vIdx * 2 + 1]);
                    glVertex3f(obj.Vertexes[vIdx * 3 + 0], obj.Vertexes[vIdx * 3 + 1], obj.Vertexes[vIdx * 3 + 2]);
                }
                glEnd();
            }
        }
        else if (obj.Faces && obj.numFaces > 0)
        {
            glDisable(GL_TEXTURE_2D);
            glBegin(GL_TRIANGLES);
            for (int f = 0; f < obj.numFaces; f++)
            {
                unsigned short vIdx = obj.Faces[f];
                if (vIdx >= obj.numVerts) continue;

                if (obj.Normals)
                    glNormal3f(obj.Normals[vIdx * 3 + 0], obj.Normals[vIdx * 3 + 1], obj.Normals[vIdx * 3 + 2]);
                glVertex3f(obj.Vertexes[vIdx * 3 + 0], obj.Vertexes[vIdx * 3 + 1], obj.Vertexes[vIdx * 3 + 2]);
            }
            glEnd();
        }
    }

    glPopMatrix();
}
