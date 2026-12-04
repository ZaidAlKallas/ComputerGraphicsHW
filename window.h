// ===================================================================
//  window.h : opens the window and sets up OpenGL.
//  You never need to change this file.
//  Include it in ONE .cpp file, then write your own DrawGLScene().
//  Version 3 (lecture 5): adds LoadTexture() for .bmp pictures.
// ===================================================================
#pragma once

#include <windows.h>
#include <gl/gl.h>
#include <gl/glu.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#pragma comment(lib, "opengl32.lib")   // link the OpenGL library
#pragma comment(lib, "glu32.lib")      // link the GLU library

HDC   hDC = NULL;
HGLRC hRC = NULL;
HWND  hWnd = NULL;

float angle = 0.0f;   // ready-made rotation angle, grows every frame

// ---------- keyboard and mouse, ready to use in DrawGLScene ----------
bool keys[256];                          // keys[VK_UP] is true while the up arrow is held down
int  mouseX = 0, mouseY = 0;             // mouse position in pixels, (0,0) is the top-left corner
bool isClicked = false;                  // true while the LEFT mouse button is held down
bool isRClicked = false;                 // true while the RIGHT mouse button is held down

void DrawGLScene();   // you write this one in your .cpp file

// ---------- textures (lecture 5) ----------
// int wood = LoadTexture("wood.bmp");   loads a .bmp picture and gives you its number.
// Write it ABOVE DrawGLScene (a global variable). Put the .bmp file next to sample.cpp.
#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F      // missing in the old gl.h of Windows
#endif

const int MAX_TEXTURES = 64;
char texFile[MAX_TEXTURES][260];     // the file name of every texture
int  texAlpha[MAX_TEXTURES];
int  texCount = 0;
bool glReady = false;                // true when the window and OpenGL exist

// reads a 24-bit or 32-bit .bmp file and gives it to OpenGL as texture number id
void UploadTexture(int id)
{
	const char* name = texFile[id - 1];
	FILE* f = NULL;
	fopen_s(&f, name, "rb");
	if (!f)
	{
		char msg[400];
		sprintf_s(msg, "Could not open the picture \"%s\".\nPut the .bmp file in the same folder as sample.cpp.", name);
		MessageBoxA(NULL, msg, "LoadTexture", MB_ICONWARNING);
		return;
	}
	BITMAPFILEHEADER fh;
	BITMAPINFOHEADER ih;
	fread(&fh, sizeof(fh), 1, f);
	fread(&ih, sizeof(ih), 1, f);
	if (fh.bfType != 0x4D42 || (ih.biBitCount != 24 && ih.biBitCount != 32) || ih.biCompression != BI_RGB)
	{
		char msg[400];
		sprintf_s(msg, "\"%s\" is not a 24-bit .bmp picture.\nOpen it in Paint and use Save as > 24-bit Bitmap.", name);
		MessageBoxA(NULL, msg, "LoadTexture", MB_ICONWARNING);
		fclose(f);
		return;
	}
	int w = ih.biWidth, h = ih.biHeight < 0 ? -ih.biHeight : ih.biHeight;
	int bytes = ih.biBitCount / 8, rowSize = (w * bytes + 3) / 4 * 4;
	unsigned char* row = (unsigned char*)malloc(rowSize);
	unsigned char* data = (unsigned char*)malloc(w * h * 4);
	fseek(f, fh.bfOffBits, SEEK_SET);
	for (int y = 0; y < h; y++)
	{
		fread(row, 1, rowSize, f);
		int dy = ih.biHeight < 0 ? h - 1 - y : y;        // OpenGL wants the bottom row first
		for (int x = 0; x < w; x++)
		{
			unsigned char* d = data + (dy * w + x) * 4;
			d[0] = row[x * bytes + 2];                   // the file stores blue, green, red
			d[1] = row[x * bytes + 1];
			d[2] = row[x * bytes + 0];
			d[3] = (unsigned char)texAlpha[id - 1];
		}
	}
	fclose(f);
	free(row);

	glBindTexture(GL_TEXTURE_2D, id);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);   // repeat when s or t is bigger than 1
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
	glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);     // texture color x glColor
	gluBuild2DMipmaps(GL_TEXTURE_2D, GL_RGBA, w, h, GL_RGBA, GL_UNSIGNED_BYTE, data);
	glBindTexture(GL_TEXTURE_2D, 0);
	free(data);
}

int LoadTexture(const char* filename, int alpha = 255)
{
	for (int i = 0; i < texCount; i++)                   // the same file twice: the same number
		if (_stricmp(texFile[i], filename) == 0) return i + 1;
	if (texCount == MAX_TEXTURES) return 0;
	strcpy_s(texFile[texCount], filename);
	texAlpha[texCount] = alpha;
	texCount++;
	if (glReady) UploadTexture(texCount);                // OpenGL is ready: load it now
	return texCount;                                     // otherwise main() loads it soon
}

// ---------- runs once at the start ----------
void InitGL()
{
	glClearColor(0.0f, 0.0f, 0.0f, 1.0f);   // background color: black
	glClearDepth(1.0f);
	glEnable(GL_DEPTH_TEST);
	glDepthFunc(GL_LEQUAL);
	glShadeModel(GL_SMOOTH);
}

// ---------- sets up the camera when the window size changes ----------
void ReSizeGLScene(int width, int height)
{
	if (height == 0) height = 1;
	glViewport(0, 0, width, height);
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	gluPerspective(45.0, (double)width / height, 0.1, 100.0);
	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
}

// ---------- every frame: clear, move the camera back, call your drawing ----------
void RenderFrame()
{
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glLoadIdentity();
	glTranslatef(0.0f, 0.0f, -5.0f);   // push the scene 5 units away so the camera can see it

	DrawGLScene();                     // <-- your code

	angle += 1.0f;
	SwapBuffers(hDC);
}

// ---------- window messages (keyboard, mouse, closing) ----------
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	switch (msg)
	{
	case WM_SIZE:
		ReSizeGLScene(LOWORD(lParam), HIWORD(lParam));
		return 0;
	case WM_KEYDOWN:
		if (wParam == VK_ESCAPE) PostQuitMessage(0);
		if (wParam < 256) keys[wParam] = true;
		return 0;
	case WM_KEYUP:
		if (wParam < 256) keys[wParam] = false;
		return 0;
	case WM_KILLFOCUS:                        // the window lost focus: release all keys
		for (int i = 0; i < 256; i++) keys[i] = false;
		return 0;
	case WM_MOUSEMOVE:
		mouseX = (short)LOWORD(lParam);
		mouseY = (short)HIWORD(lParam);
		return 0;
	case WM_LBUTTONDOWN: isClicked = true;   return 0;
	case WM_LBUTTONUP:   isClicked = false;  return 0;
	case WM_RBUTTONDOWN: isRClicked = true;  return 0;
	case WM_RBUTTONUP:   isRClicked = false; return 0;
	case WM_CLOSE:
		PostQuitMessage(0);
		return 0;
	}
	return DefWindowProcA(hwnd, msg, wParam, lParam);
}

// ---------- creates the window and OpenGL ----------
int main()
{
	HINSTANCE hInstance = GetModuleHandleA(NULL);

	WNDCLASSA wc = {};
	wc.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
	wc.lpfnWndProc = WndProc;
	wc.hInstance = hInstance;
	wc.hCursor = LoadCursor(NULL, IDC_ARROW);
	wc.lpszClassName = "OpenGLWindow";
	RegisterClassA(&wc);

	RECT wr = { 0, 0, 640, 480 };                    // drawing area: 640 x 480
	AdjustWindowRect(&wr, WS_OVERLAPPEDWINDOW, FALSE);
	hWnd = CreateWindowA("OpenGLWindow", "OpenGL", WS_OVERLAPPEDWINDOW | WS_VISIBLE,
		100, 100, wr.right - wr.left, wr.bottom - wr.top,
		NULL, NULL, hInstance, NULL);
	hDC = GetDC(hWnd);

	PIXELFORMATDESCRIPTOR pfd = {};
	pfd.nSize = sizeof(pfd);
	pfd.nVersion = 1;
	pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
	pfd.iPixelType = PFD_TYPE_RGBA;
	pfd.cColorBits = 32;
	pfd.cDepthBits = 24;
	SetPixelFormat(hDC, ChoosePixelFormat(hDC, &pfd), &pfd);

	hRC = wglCreateContext(hDC);
	wglMakeCurrent(hDC, hRC);

	InitGL();
	glReady = true;                                  // now load the pictures of LoadTexture
	for (int i = 1; i <= texCount; i++) UploadTexture(i);
	RECT r;
	GetClientRect(hWnd, &r);
	ReSizeGLScene(r.right, r.bottom);
	SetForegroundWindow(hWnd);                       // so the keyboard works right away

	MSG msg;
	bool running = true;
	while (running)
	{
		while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE))
		{
			if (msg.message == WM_QUIT) running = false;
			TranslateMessage(&msg);
			DispatchMessageA(&msg);
		}
		RenderFrame();
		Sleep(16);
	}

	wglMakeCurrent(NULL, NULL);
	wglDeleteContext(hRC);
	ReleaseDC(hWnd, hDC);
	DestroyWindow(hWnd);
	return 0;
}
