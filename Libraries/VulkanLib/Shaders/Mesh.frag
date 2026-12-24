#version 450
//A pixel of its triangle's colour and its texture's times its shade, each channel its own, as CRasteriser draws one.  A transparent
//triangle's alpha, times its texture's, blends it.  An untextured triangle's texture is white.
//
//A bumped triangle (1 or 2 in avNormal[2].w, see Mesh.vert) is lit at each pixel by its bump's normal: x, y and z in red,
//green and blue, each from -1 at 0 to 1 at 1.  They're in the mesh's space, turned into the world by inTurn (its vertices'
//turns across it), or, with -1 or -2, in tangent space: along the tangent (inTangent, made at right angles to the normal),
//down the image (inTangent.w times the normal crossed with the tangent) and along the normal (inNormal), as other programs
//make normal maps, green down the image as 3ds Max and DirectX have it.  With 1 its shade from the vertex shader is its point
//lights' and this adds the ambient light and the lights far away; with 2 this works out every light, point and spot lights
//from inWorld as Mesh.vert does at a vertex.
//
//A submesh drawn from the scene's virtual texture (1 in mWorld[0].w, see Mesh.vert) has UVs over the whole of it, and is
//textured, and bumped, by its page cache (CVulkanVirtual) instead of sTexture and sBump, as CRasterVirtual::Sample does: its
//level of detail is from how many of the texture's texels (its pages times VIRTUAL_PAGE_USED a side, at level 0) a pixel
//covers, from the UVs' derivatives; the page there is looked up in the page table, and if the cache hasn't it the nearest
//coarser level's that it has is used, so nothing is missing, only blurred.  The texel is the cache's, smooth between texels
//within the page (its border holds those past its edge).  The page wanted, at the level asked for, is marked in the wanted
//bitmap, which is read after the frame.

#define MAX_DIRECTIONAL_LIGHTS	8
#define MAX_POINT_LIGHTS		64
#define DECAY_LINEAR			1
#define DECAY_SQUARE			2
#define VIRTUAL_PAGE_TEXELS		128
#define VIRTUAL_PAGE_BORDER		4
#define VIRTUAL_PAGE_USED		120
#define VIRTUAL_MAX_LEVELS		32


layout(location = 0) in vec4	inColour;
layout(location = 1) in vec3	inShade;
layout(location = 2) in vec2	inUV;
layout(location = 3) in vec3	inWorld;
layout(location = 4) in vec3	inTurn0;
layout(location = 5) in vec3	inTurn1;
layout(location = 6) in vec3	inTurn2;
layout(location = 7) in vec3	inNormal;
layout(location = 8) in vec4	inTangent;
layout(location = 9) in vec3	inBackShade;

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

//The virtual texture's page cache, colours and normals, each viSizes.z pages a side.  The page table has viSizes.x pages a
//side at level 0 and viSizes.y levels, each level's pages from aiLevelStarts, a row at a time, each its slot or -1.  The
//wanted bitmap has a bit for each page of the page table.
layout(set = 0, binding = 1) uniform sampler2D	sVirtualColours;
layout(set = 0, binding = 2) uniform sampler2D	sVirtualNormals;

layout(std430, set = 0, binding = 3) readonly buffer SVirtualTable
{
	ivec4	viSizes;
	int		aiLevelStarts[VIRTUAL_MAX_LEVELS];
	int		aiSlots[];
} sVirtualTable;

layout(std430, set = 0, binding = 4) buffer SVirtualWanted
{
	uint	auiBits[];
} sVirtualWanted;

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


//Where a page of a level is in the page table and the wanted bitmap, and the page that vUV is in there.
int VirtualEntry(vec2 vUV, int iLevel, out ivec2 viPage, out int iPages)
{
	iPages = max(sVirtualTable.viSizes.x >> iLevel, 1);
	viPage = min(ivec2(vUV * float(iPages)), ivec2(iPages - 1));
	return sVirtualTable.aiLevelStarts[iLevel] + viPage.y * iPages + viPage.x;
}


//Where vUV's texel is in the cache images, at the level of detail asked for or the nearest coarser level the cache has.
//False if it has none.  The page asked for is marked wanted.
bool VirtualFind(vec2 vUV, out vec2 vCache)
{
	vec2	vDx;
	vec2	vDy;
	vec2	vInPage;
	ivec2	viPage;
	float	fSize;
	float	fLod;
	int		iLevels;
	int		iLevel;
	int		iPages;
	int		iEntry;
	int		iSlot;
	int		iSlots;
	uint	uiMask;

	fSize = float(sVirtualTable.viSizes.x * VIRTUAL_PAGE_USED);
	vDx = dFdx(vUV) * fSize;
	vDy = dFdy(vUV) * fSize;
	fLod = 0.5 * log2(max(abs(vDx.x * vDy.y - vDx.y * vDy.x), 1.0e-20));
	iLevels = sVirtualTable.viSizes.y;
	iLevel = clamp(int(floor(fLod + 0.5)), 0, iLevels - 1);
	vUV = clamp(vUV, vec2(0.0), vec2(1.0));

	iEntry = VirtualEntry(vUV, iLevel, viPage, iPages);
	uiMask = 1u << uint(iEntry & 31);
	if ((sVirtualWanted.auiBits[iEntry >> 5] & uiMask) == 0u)
	{
		atomicOr(sVirtualWanted.auiBits[iEntry >> 5], uiMask);
	}

	vCache = vec2(0.0);
	for (; iLevel < iLevels; iLevel++)
	{
		iEntry = VirtualEntry(vUV, iLevel, viPage, iPages);
		iSlot = sVirtualTable.aiSlots[iEntry];
		if (iSlot >= 0)
		{
			iSlots = sVirtualTable.viSizes.z;
			vInPage = vUV * float(iPages * VIRTUAL_PAGE_USED) - vec2(viPage * VIRTUAL_PAGE_USED) + float(VIRTUAL_PAGE_BORDER);
			vCache = (vec2(iSlot % iSlots, iSlot / iSlots) * float(VIRTUAL_PAGE_TEXELS) + vInPage) / float(iSlots * VIRTUAL_PAGE_TEXELS);
			return true;
		}
	}
	return false;
}


void main()
{
	vec4	vTexel;
	vec3	vShade;
	vec3	vNormal;
	vec3	vBump;
	vec3	vSurface;
	vec3	vAlong;
	vec3	vDown;
	vec2	vCache;
	float	fBump;
	bool	bVirtual;
	bool	bBack;
	int		i;

	bVirtual = sDraw.mWorld[0].w > 0.5;
	vBump = vec3(1.0);
	if (bVirtual)
	{
		vTexel = vec4(1.0);
		if (VirtualFind(inUV, vCache))
		{
			vTexel = textureLod(sVirtualColours, vCache, 0.0);
			vBump = textureLod(sVirtualNormals, vCache, 0.0).rgb;
		}
	}
	else
	{
		vTexel = texture(sTexture, inUV);
	}
	bBack = (sDraw.mWorld[1].w > 0.5) && !gl_FrontFacing;
	vShade = bBack ? inBackShade : inShade;
	fBump = abs(sDraw.avNormal[2].w);
	if (fBump > 0.5)
	{
		if (!bVirtual)
		{
			vBump = texture(sBump, inUV).rgb;
		}
		vNormal = vBump * 2.0 - 1.0;
		if (sDraw.avNormal[2].w < 0.0)
		{
			vSurface = inNormal;
			if (dot(vSurface, vSurface) > 0.0)
			{
				vSurface = normalize(vSurface);
			}
			vAlong = inTangent.xyz - vSurface * dot(vSurface, inTangent.xyz);
			if (dot(vAlong, vAlong) > 0.0)
			{
				vAlong = normalize(vAlong);
			}
			vDown = inTangent.w * cross(vSurface, vAlong);
			vNormal = vAlong * vNormal.x + vDown * vNormal.y + vSurface * vNormal.z;
		}
		else
		{
			vNormal = mat3(inTurn0, inTurn1, inTurn2) * vNormal;
		}
		if (dot(vNormal, vNormal) > 0.0)
		{
			vNormal = normalize(vNormal);
		}
		if (bBack)
		{
			vNormal = -vNormal;
		}
		vShade = vShade * 256.0 + sFrame.vAmbient.rgb;
		for (i = 0; i < int(sFrame.vLights.y); i++)
		{
			vShade += max(dot(vNormal, sFrame.asDirectional[i].vTowards.xyz), 0.0) * sFrame.asDirectional[i].vAmount.rgb;
		}
		if (fBump > 1.5)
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
