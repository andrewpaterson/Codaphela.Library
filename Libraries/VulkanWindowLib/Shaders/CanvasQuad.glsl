//A canvas quad's push constants, as SVulkanCanvasQuad (VulkanCanvasPainter.h) lays them out.
layout(push_constant) uniform SQuad
{
	ivec4	iRect;		//The canvas pixels drawn: left, top, right and bottom, right and bottom exclusive.
	ivec2	iTarget;	//The canvas's width and height.
	ivec2	iOrigin;
	ivec2	iFull;
	ivec2	iSized;
	ivec2	iSource;
	ivec2	iPad;
	ivec4	iValid;		//The texels that may be drawn: left, top, right and bottom, right and bottom exclusive.
	vec4	fColour;	//A solid quad's red, green, blue and opacity.
} gsQuad;
