#pragma once

#ifndef GLDRAW_H
#define GLDRAW_H

#pragma comment(lib, "OpenGL32.lib")
#include <Windows.h>
#include <stdio.h>
#include <gl\GL.h>

#include "..\game\structures.h"
#include "..\game\offsets.h"
#include "..\math\math.hpp"



namespace rgb
{
	const GLubyte red[3] = { 255, 0 , 0 };
	const GLubyte green[3] = { 0, 255 , 0 };
	const GLubyte gray[3] = { 55, 55 , 55 };
	const GLubyte lightgray[3] = { 192, 192 , 192 };
	const GLubyte black[3] = { 0, 0 , 0 };
}

namespace GL
{
	void SetUpOrtho();
	void RestoreGL();

	void DrawFillRect(float x, float y, float width, float height, const GLubyte color[3]);
	void DrawBox(float x, float y, float width, float height, float lineWidth, const GLubyte color[3], bool outline);
	void DrawLine(float x1, float y1, float x2, float y2, float lineWidth, const GLubyte color[3]);

	class Font
	{
	public:
		bool bBuilt{ false };
		unsigned int base;
		HDC hdc = nullptr;
		HGLRC context = nullptr;	/* display lists belong to the context they were made in */
		int height;
		int width;


		bool Build(int height);
		bool NeedsBuild(HDC current_hdc) const;
		void Print(float x, float y, const unsigned char color[3], const char* format, ...);

		Vector3 centerText(float x, float y, float width, float height, float textWidth, float textHeight);
		float centerText(float x, float width, float textWidth);
	};
}

#endif 