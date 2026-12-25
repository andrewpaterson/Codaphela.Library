#version 450
//A mesh's vertex, shaded as CRasteriser shades one: ambient, lights far away and point lights, each of red, green and blue
//added up and no more than one, with the colour of its triangle.  Matrices are row major with vectors on the left, which a
//mat4 read from them is the transpose of, so they multiply a column vector here.

#define MAX_DIRECTIONAL_LIGHTS	8
#define MAX_POINT_LIGHTS		64
#define DECAY_LINEAR			1
#define DECAY_SQUARE			2


//Set for the pipeline that draws a mesh's edges, as lines: their colour is the draw's own, whatever the lights and the vertices'
//colours, and they're nearer the eye than they are by sFrame.vLights.x, so that the faces they're the edges of don't hide them.
layout(constant_id = 0) const bool	EDGES = false;

layout(location = 0) in vec3	inPosition;
layout(location = 1) in vec3	inNormal;
layout(location = 2) in vec4	inColour;
layout(location = 3) in vec2	inUV;
layout(location = 4) in vec4	inTangent;

//mWorld places the mesh.  avNormal are the rows of what turns its normals (its inverse transpose).  vColour multiplies the
//vertex's colour: the submesh's for a mesh with no vertex colours, and white for one with.  A skinned mesh has a 1 in
//avNormal[0].w, and is put in the world by its palette, not mWorld.  An unlit one (particles) has a 1 in avNormal[1].w: its
//shade is the most, whatever the lights.  A bumped one has 1 or 2 in avNormal[2].w, negative if its bump is in tangent space:
//with 1 its vertices' shade is their point lights' only, not clamped, and the fragment shader adds the ambient light and the
//lights far away on its bump's normals; with 2 the fragment shader works out every light, and the vertices' shade is none.
//outTurn is what turns a bump's normal into the world at the vertex (its columns): the normal matrix, or a skinned vertex's
//bones blended; outWorld is where it is.  outNormal is the vertex's normal in the world, and outTangent its tangent (see
//CCookedMesh::masTangents), turned as the surface is, its w turned round if that mirrors it, so that down the bump's image is
//still w times the normal crossed with the tangent.
//A submesh drawn from the virtual texture has a 1 in mWorld[0].w (the world matrix's x.w, 0 in an affine matrix): it's put
//back to 0 here, and Mesh.frag reads it.  A two sided submesh has a 1 in mWorld[1].w, put back to 0 too: its vertices have
//outBackShade, what outShade is with the opposite normal, which Mesh.frag lights a triangle seen from behind with.
layout(push_constant) uniform SDraw
{
	mat4	mWorld;
	vec4	avNormal[3];
	vec4	vColour;
} sDraw;

//vTowards is towards a light far away, a unit.  A point light's vPosition has its brightest amount in w, and vValues are
//where it starts to fall off, how far it reaches and how it falls off.  vAmount is each one's amount of red, green and blue.
//Amounts are of RASTER_MAX_SHADE.  A spot light (vAxis.w 1) shines along vAxis: all of it where the cosine from its axis is
//at least vValues.w, none where it's at most vAmount.w, and in between as far as it is from one to the other.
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

//vAmbient is the ambient amount of red, green and blue, vLights' x what's added to an edge's clip z, and its y and z how many of
//each kind of light there are.
layout(set = 0, binding = 0) uniform SFrame
{
	mat4				mViewProjection;
	vec4				vAmbient;
	vec4				vLights;
	SDirectionalLight	asDirectional[MAX_DIRECTIONAL_LIGHTS];
	SPointLight			asPoint[MAX_POINT_LIGHTS];
} sFrame;

//A skinned mesh's vertex has uvFirstCount.y weights from uvFirstCount.x, each a matrix of the palette and how much of the vertex it
//moves.  The palette is its instance's: each matrix is where it puts the mesh from where it was bound.
struct SWeight
{
	uint	uiMatrix;
	float	fWeight;
};

layout(std430, set = 2, binding = 0) readonly buffer SSkinVertices
{
	uvec2	auvFirstCount[];
} sSkinVertices;

layout(std430, set = 2, binding = 1) readonly buffer SSkinWeights
{
	SWeight	asWeights[];
} sSkinWeights;

layout(std430, set = 2, binding = 2) readonly buffer SPalette
{
	mat4	amMatrices[];
} sPalette;

layout(location = 0) out vec4	outColour;
layout(location = 1) out vec3	outShade;
layout(location = 2) out vec2	outUV;
layout(location = 3) out vec3	outWorld;
layout(location = 4) out vec3	outTurn0;
layout(location = 5) out vec3	outTurn1;
layout(location = 6) out vec3	outTurn2;
layout(location = 7) out vec3	outNormal;
layout(location = 8) out vec4	outTangent;
layout(location = 9) out vec3	outBackShade;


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


//Where a skinned vertex is: where each of its matrices puts it, by its weight, and its normal turned by each, and what turns
//a normal (each matrix's rotation, by its weight).  One with no weights stays where the mesh was bound.
void Skin(out vec4 vWorld, out vec3 vNormal, out mat3 mTurn)
{
	uvec2	uvFirstCount;
	SWeight	sWeight;
	mat4	mMatrix;
	uint	i;

	uvFirstCount = sSkinVertices.auvFirstCount[gl_VertexIndex];
	if (uvFirstCount.y == 0)
	{
		vWorld = vec4(inPosition, 1.0);
		vNormal = inNormal;
		mTurn = mat3(1.0);
		return;
	}
	vWorld = vec4(0.0);
	vNormal = vec3(0.0);
	mTurn = mat3(0.0);
	for (i = 0; i < uvFirstCount.y; i++)
	{
		sWeight = sSkinWeights.asWeights[uvFirstCount.x + i];
		mMatrix = sPalette.amMatrices[sWeight.uiMatrix];
		vWorld += sWeight.fWeight * (mMatrix * vec4(inPosition, 1.0));
		vNormal += sWeight.fWeight * (mat3(mMatrix) * inNormal);
		mTurn += sWeight.fWeight * mat3(mMatrix);
	}
}


//What a vertex's lights shade it, from the vertices' part of a bumped one's to all of an unbumped one's.
vec3 VertexShade(vec3 vNormal, vec3 vWorld, float fBump)
{
	vec3	vShade;
	int		i;

	vShade = vec3(0.0);
	if (fBump > 1.5)
	{
		return vShade;
	}
	for (i = 0; i < int(sFrame.vLights.z); i++)
	{
		vShade += PointShade(sFrame.asPoint[i], vNormal, vWorld);
	}
	if (fBump > 0.5)
	{
		return vShade / 256.0;
	}

	vShade += sFrame.vAmbient.rgb;
	for (i = 0; i < int(sFrame.vLights.y); i++)
	{
		vShade += max(dot(vNormal, sFrame.asDirectional[i].vTowards.xyz), 0.0) * sFrame.asDirectional[i].vAmount.rgb;
	}
	return min(vShade, vec3(256.0)) / 256.0;
}


void main()
{
	vec4	vWorld;
	vec3	vNormal;
	mat3	mTurn;
	mat3	mAlong;
	mat4	mWorld;
	float	fBump;

	if (sDraw.avNormal[0].w > 0.5)
	{
		Skin(vWorld, vNormal, mTurn);
		mAlong = mTurn;
	}
	else
	{
		mWorld = sDraw.mWorld;
		mWorld[0].w = 0.0;
		mWorld[1].w = 0.0;
		vWorld = mWorld * vec4(inPosition, 1.0);
		mTurn = mat3(sDraw.avNormal[0].xyz, sDraw.avNormal[1].xyz, sDraw.avNormal[2].xyz);
		vNormal = mTurn * inNormal;
		mAlong = mat3(mWorld);
	}
	gl_Position = sFrame.mViewProjection * vWorld;
	outWorld = vWorld.xyz;
	outTurn0 = mTurn[0];
	outTurn1 = mTurn[1];
	outTurn2 = mTurn[2];

	if (dot(vNormal, vNormal) > 0.0)
	{
		vNormal = normalize(vNormal);
	}
	outNormal = vNormal;
	outTangent = vec4(mAlong * inTangent.xyz, (determinant(mAlong) < 0.0) ? -inTangent.w : inTangent.w);
	fBump = abs(sDraw.avNormal[2].w);

	outColour = inColour * sDraw.vColour;
	outUV = inUV;
	if (EDGES)
	{
		gl_Position.z += sFrame.vLights.x;
		outColour = sDraw.vColour;
		outShade = vec3(1.0);
		outBackShade = vec3(1.0);
		return;
	}
	if (sDraw.avNormal[1].w > 0.5)
	{
		outShade = vec3(1.0);
		outBackShade = vec3(1.0);
		return;
	}
	outShade = VertexShade(vNormal, vWorld.xyz, fBump);
	outBackShade = (sDraw.mWorld[1].w > 0.5) ? VertexShade(-vNormal, vWorld.xyz, fBump) : vec3(0.0);
}
