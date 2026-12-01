#version 450
//A pixel of its triangle's colour and its texture's times its shade, each channel its own, as CRasteriser draws one.  A transparent
//triangle's alpha, times its texture's, blends it.  An untextured triangle's texture is white.
//
//A bumped triangle (1 or 2 in avNormal[2].w, see Mesh.vert) is lit at each pixel by its bump's normal: x, y and z in the
//mesh's space in red, green and blue, each from -1 at 0 to 1 at 1, turned into the world by inTurn (its vertices' turns
//across it).  With 1 its shade from the vertex shader is its point lights' and this adds the ambient light and the lights
//far away; with 2 this works out every light, point and spot lights from inWorld as Mesh.vert does at a vertex.

#define MAX_DIRECTIONAL_LIGHTS	8
#define MAX_POINT_LIGHTS		64
#define DECAY_LINEAR			1
#define DECAY_SQUARE			2


layout(location = 0) in vec4	inColour;
layout(location = 1) in vec3	inShade;
layout(location = 2) in vec2	inUV;
layout(location = 3) in vec3	inWorld;
layout(location = 4) in vec3	inTurn0;
layout(location = 5) in vec3	inTurn1;
layout(location = 6) in vec3	inTurn2;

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


//As Mesh.vert's.
vec3 PointShade(SPointLight sLight, vec3 vNormal, vec3 vWorld)
{
	vec3	vTowards;
	float	fDistance;
	float	fStart;
	float	fShade;
	float	fCos;

	vTowards = sLight.vPosition.xyz - vWorld;
	fDistance = length(vTowards);
	if ((fDistance <= 0.0) || (fDistance >= sLight.vValues.y))
	{
		return vec3(0.0);
	}
	fShade = max(dot(vNormal, vTowards) / fDistance, 0.0);
	if (sLight.vAxis.w > 0.5)
	{
		fCos = -dot(sLight.vAxis.xyz, vTowards) / fDistance;
		fShade *= clamp((fCos - sLight.vAmount.w) / max(sLight.vValues.w - sLight.vAmount.w, 1.0e-6), 0.0, 1.0);
	}
	fStart = sLight.vValues.x;
	if (fDistance > fStart)
	{
		if (int(sLight.vValues.z) == DECAY_LINEAR)
		{
			fShade *= fStart / fDistance;
		}
		else if (int(sLight.vValues.z) == DECAY_SQUARE)
		{
			fShade *= (fStart / fDistance) * (fStart / fDistance);
		}
	}
	return fShade * sLight.vAmount.rgb;
}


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
		vNormal = mat3(inTurn0, inTurn1, inTurn2) * vNormal;
		if (dot(vNormal, vNormal) > 0.0)
		{
			vNormal = normalize(vNormal);
		}
		vShade = inShade * 256.0 + sFrame.vAmbient.rgb;
		for (i = 0; i < int(sFrame.vLights.y); i++)
		{
			vShade += max(dot(vNormal, sFrame.asDirectional[i].vTowards.xyz), 0.0) * sFrame.asDirectional[i].vAmount.rgb;
		}
		if (sDraw.avNormal[2].w > 1.5)
		{
			for (i = 0; i < int(sFrame.vLights.z); i++)
			{
				vShade += PointShade(sFrame.asPoint[i], vNormal, inWorld);
			}
		}
		vShade = min(vShade, vec3(256.0)) / 256.0;
	}
	outColour = vec4(inColour.rgb * vTexel.rgb * vShade, inColour.a * vTexel.a);
}
