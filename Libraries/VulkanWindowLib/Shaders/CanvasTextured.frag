#version 450
#extension GL_GOOGLE_include_directive : require
#include "CanvasQuad.glsl"

layout(set = 0, binding = 0) uniform sampler2D tTexels;
layout(location = 0) out vec4 fOut;

//The texel under the pixel, chosen in whole numbers as CSizingImageBlitterSize chooses a sized cel's: the one under the
//pixel's centre.  A quad that isn't sized has iFull and iSized 1, 1, so pixel x is texel x - iOrigin + iSource.
void main()
{
	ivec2	iPixel;
	ivec2	iTexel;

	iPixel = ivec2(gl_FragCoord.xy) - gsQuad.iOrigin;
	iTexel = ((2 * iPixel + 1) * gsQuad.iFull) / (2 * gsQuad.iSized) + gsQuad.iSource;
	if (any(lessThan(iTexel, gsQuad.iValid.xy)) || any(greaterThanEqual(iTexel, gsQuad.iValid.zw)))
	{
		discard;
	}
	fOut = texelFetch(tTexels, iTexel, 0);
}
