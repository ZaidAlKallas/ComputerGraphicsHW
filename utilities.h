#pragma once
#include "window.h"

enum Color
{
	RED, GREEN, BLUE, DARKBLUE, YELLOW, CYAN, MAGENTA, WHITE, BLACK, GRAY, ORANGE, PINK, BROWN, PURPLE, LIME, TEAL, NAVY, MAROON, OLIVE, SILVER, GOLD, HUMAN_SKIN
};

static void setColor(Color color)
{
	switch (color)
	{
	case RED:      glColor3f(1.0f, 0.0f, 0.0f);    break;
	case GREEN:    glColor3f(0.0f, 1.0f, 0.0f);    break;
	case BLUE:     glColor3f(0.0f, 0.0f, 1.0f);    break;
	case DARKBLUE: glColor3f(0.0f, 0.0f, 0.3f);    break;
	case YELLOW:   glColor3f(1.0f, 1.0f, 0.0f);    break;
	case CYAN:     glColor3f(0.0f, 1.0f, 1.0f);    break;
	case MAGENTA:  glColor3f(1.0f, 0.0f, 1.0f);    break;
	case WHITE:    glColor3f(1.0f, 1.0f, 1.0f);    break;
	case BLACK:    glColor3f(0.0f, 0.0f, 0.0f);    break;
	case GRAY:     glColor3f(0.5f, 0.5f, 0.5f);    break;
	case ORANGE:   glColor3f(1.0f, 0.5f, 0.0f);    break;
	case PINK:     glColor3f(1.0f, 0.5f, 0.9f);    break;
	case BROWN:    glColor3f(0.6f, 0.3f, 0.0f);    break;
	case PURPLE:   glColor3f(0.5f, 0.0f, 0.5f);    break;
	case LIME:     glColor3f(0.0f, 1.0f, 0.0f);    break;
	case TEAL:     glColor3f(0.0f, 0.5f, 0.5f);    break;
	case NAVY:     glColor3f(0.0f, 0.0f, 0.5f);    break;
	case MAROON:   glColor3f(0.5f, 0.0f, 0.0f);    break;
	case OLIVE:    glColor3f(0.5f, 0.5f, 0.0f);    break;
	case SILVER:   glColor3f(0.75f, 0.75f, 0.75f); break;
	case GOLD:     glColor3f(1.0f, 0.84f, 0.0f);   break;
	case HUMAN_SKIN: glColor3f(1.0f, 0.8f, 0.6f);  break;
	default:       glColor3f(1.0f, 1.0f, 1.0f);    break; // Default to white if color is not recognized
	}
}

enum Texture
{
	BRICK, CRATE, TILE
};

static void bindTexture(Texture texture)
{
	glEnable(GL_TEXTURE_2D);
	switch (texture)
	{
	case BRICK: glBindTexture(GL_TEXTURE_2D, LoadTexture("brick.bmp")); break;
	case CRATE: glBindTexture(GL_TEXTURE_2D, LoadTexture("crate.bmp")); break;
	case TILE:  glBindTexture(GL_TEXTURE_2D, LoadTexture("tiles.bmp"));  break;
	}
}

static void DrawSquare()
{
	glBegin(GL_QUADS);
	glVertex3f(-0.5f, -0.5f, 0.0f);
	glVertex3f(0.5f, -0.5f, 0.0f);
	glVertex3f(0.5f, 0.5f, 0.0f);
	glVertex3f(-0.5f, 0.5f, 0.0f);
	glEnd();
}

static void Draw_Cubic(float w, float h, float d)
{
	float x = w / 2, y = h / 2, z = d / 2;
	glBegin(GL_QUADS);
	glNormal3f(0, 0, 1);  glVertex3f(-x, -y, z); glVertex3f(x, -y, z); glVertex3f(x, y, z); glVertex3f(-x, y, z);
	glNormal3f(0, 0, -1); glVertex3f(-x, -y, -z); glVertex3f(-x, y, -z); glVertex3f(x, y, -z); glVertex3f(x, -y, -z);
	glNormal3f(1, 0, 0);  glVertex3f(x, -y, -z); glVertex3f(x, y, -z); glVertex3f(x, y, z); glVertex3f(x, -y, z);
	glNormal3f(-1, 0, 0); glVertex3f(-x, -y, -z); glVertex3f(-x, -y, z); glVertex3f(-x, y, z); glVertex3f(-x, y, -z);
	glNormal3f(0, 1, 0);  glVertex3f(-x, y, -z); glVertex3f(-x, y, z); glVertex3f(x, y, z); glVertex3f(x, y, -z);
	glNormal3f(0, -1, 0); glVertex3f(-x, -y, -z); glVertex3f(x, -y, -z); glVertex3f(x, -y, z); glVertex3f(-x, -y, z);
	glEnd();
}

void DrawSphere(float radius)
{
	GLUquadric* q = gluNewQuadric();
	gluSphere(q, radius, 32, 32);
	gluDeleteQuadric(q);
}

GLuint fontBase = 0; // Stores our OpenGL font display lists

// 1. Builds the Windows font (runs automatically the first time you draw text)
void InitFont(int size = 24, const char* fontName = "Arial")
{
	fontBase = glGenLists(96); // Create storage for 96 ASCII characters
	HFONT font = CreateFontA(
		-size, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
		ANSI_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
		ANTIALIASED_QUALITY, FF_DONTCARE | DEFAULT_PITCH, fontName
	);
	HFONT oldFont = (HFONT)SelectObject(hDC, font);
	wglUseFontBitmapsA(hDC, 32, 96, fontBase); // Convert characters 32..127 to OpenGL lists
	SelectObject(hDC, oldFont);
	DeleteObject(font);
}

// 2. Draws 2D text at screen pixel coordinates (x, y)
//    (0, 0) is the bottom-left corner of the 640x480 window
void DrawText2D(float x, float y, const char* text, float r = 1.0f, float g = 1.0f, float b = 1.0f)
{
	if (fontBase == 0) InitFont(); // Auto-initialize on first call

	// Save current matrices & attributes
	glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
	glDisable(GL_TEXTURE_2D); // Prevent active textures from tinting the text
	glDisable(GL_DEPTH_TEST); // Keep text on top of 3D objects

	// Switch to 2D pixel coordinates (matches your 640x480 window)
	glMatrixMode(GL_PROJECTION);
	glPushMatrix();
	glLoadIdentity();
	gluOrtho2D(0, 640, 0, 480);

	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();
	glLoadIdentity();

	// Set color BEFORE glRasterPos2f
	glColor3f(r, g, b);
	glRasterPos2f(x, y);

	// Draw the string
	glPushAttrib(GL_LIST_BIT);
	glListBase(fontBase - 32);
	glCallLists((GLsizei)strlen(text), GL_UNSIGNED_BYTE, text);
	glPopAttrib();

	// Restore 3D projection & state
	glPopMatrix();
	glMatrixMode(GL_PROJECTION);
	glPopMatrix();
	glMatrixMode(GL_MODELVIEW);
	glPopAttrib();
}