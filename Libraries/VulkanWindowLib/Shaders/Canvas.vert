#version 450
#extension GL_GOOGLE_include_directive : require
#include "CanvasQuad.glsl"

//A solid quad's colour, for CanvasSolid.frag.  It's passed on from here because llvmpipe (Mesa's software Vulkan, as in
//WSL) read it as zero from the push constants in the fragment shader, though the rest of the block read right there.
layout(location = 0) flat out vec4 fColour;

//Two triangles covering the quad's pixels, made from the vertex index: no vertex buffers.
void main()
{
	bool	bRight;
	bool	bBottom;
	vec2	fCorner;

	bRight = (gl_VertexIndex == 1) || (gl_VertexIndex == 3) || (gl_VertexIndex == 4);
	bBottom = (gl_VertexIndex == 2) || (gl_VertexIndex == 4) || (gl_VertexIndex == 5);
	fCorner = vec2(bRight ? gsQuad.iRect.z : gsQuad.iRect.x, bBottom ? gsQuad.iRect.w : gsQuad.iRect.y);
	gl_Position = vec4(fCorner / vec2(gsQuad.iTarget) * 2.0 - 1.0, 0.0, 1.0);
	fColour = gsQuad.fColour;
}
