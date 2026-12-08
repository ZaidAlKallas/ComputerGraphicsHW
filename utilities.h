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