#version 450
//A pixel of its triangle's colour and its texture's times its shade, each channel its own, as CRasteriser draws one.  A transparent
//triangle's alpha, times its texture's, blends it.  An untextured triangle's texture is white.
//
//A bumped triangle (a 1 in avNormal[2].w, see Mesh.vert) is lit at each pixel by its bump's normal: x, y and z in the mesh's
//space in red, green and blue, each from -1 at 0 to 1 at 1, turned into the world as the vertex shader turns normals.  Its
//shade from the vertex shader is its point lights' only.

#define MAX_DIRECTIONAL_LIGHTS	8
#define MAX_POINT_LIGHTS		64


layout(location = 0) in vec4	inColour;
layout(location = 1) in vec3	inShade;
layout(location = 2) in vec2	inUV;

layout(push_constant) uniform SDraw
{
	mat4	mWorld;
	vec4	avNormal[3];
	vec4	vColour;
} sDraw;

struct SDirectionalLight
{
	vec4	vTowards;
	vec4	vAmount;
};

struct SPointLight
{
	vec4	vPosition;
	vec4	vValues;
	vec4	vAmount;
	vec4	vAxis;
};

layout(set = 0, binding = 0) uniform SFrame
{
	mat4				mViewProjection;
	vec4				vAmbient;
	vec4				vLights;
	SDirectionalLight	asDirectional[MAX_DIRECTIONAL_LIGHTS];
	SPointLight			asPoint[MAX_POINT_LIGHTS];
} sFrame;

layout(set = 1, binding = 0) uniform sampler2D	sTexture;
layout(set = 3, binding = 0) uniform sampler2D	sBump;

layout(location = 0) out vec4	outColour;


void main()
{
	vec4	vTexel;
	vec3	vShade;
	vec3	vNormal;
	int		i;

	vTexel = texture(sTexture, inUV);
	vShade = inShade;
	if (sDraw.avNormal[2].w > 0.5)
	{
		vNormal = texture(sBump, inUV).rgb * 2.0 - 1.0;
		vNormal = mat3(sDraw.avNormal[0].xyz, sDraw.avNormal[1].xyz, sDraw.avNormal[2].xyz) * vNormal;
		if (dot(vNormal, vNormal) > 0.0)
		{
			vNormal = normalize(vNormal);
		}
		vShade = inShade * 256.0 + sFrame.vAmbient.rgb;
		for (i = 0; i < int(sFrame.vLights.y); i++)
		{
			vShade += max(dot(vNormal, sFrame.asDirectional[i].vTowards.xyz), 0.0) * sFrame.asDirectional[i].vAmount.rgb;
		}
		vShade = min(vShade, vec3(256.0)) / 256.0;
	}
	outColour = vec4(inColour.rgb * vTexel.rgb * vShade, inColour.a * vTexel.a);
}
