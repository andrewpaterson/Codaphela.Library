#version 450
#extension GL_GOOGLE_include_directive : require
#include "CanvasQuad.glsl"

layout(location = 0) out vec4 fOut;

void main()
{
	fOut = gsQuad.fColour;
}
