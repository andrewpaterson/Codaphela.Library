/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela RasterLib

Codaphela RasterLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela RasterLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela RasterLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __RASTERISER_H__
#define __RASTERISER_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/ArrayTemplatePrimitive.h"
#include "BaseLib/ArrayUint32.h"
#include "BaseLib/Jobs.h"
#include "RasterCamera.h"
#include "RasterLights.h"
#include "RasterMesh.h"
#include "RasterPosed.h"
#include "RasterVirtual.h"
#include "RasterTarget.h"


typedef CArrayTemplate<SRasterScreenVertex>	CArrayRasterScreenVertex;


//A mesh somewhere: its positions turned by asAxes, then moved by sOffset.  Any number can share one mesh, which is only held
//once.  asAxes are what a position is dotted with for the new x, y and z, with RASTER_AXIS_BITS.  They may scale and mirror.
//asLightAxes are their rotation alone, a mirror included, which the light is turned into the mesh by, as turning the light by
//axes that scale would shade it brighter or darker.  bMirrored is whether asAxes mirror, and its triangles are then wound the
//other way, so that they still face the way they did.  OnlyTurns says asAxes only turn: they're the light axes too.
//
//A skinned mesh's instance has its own vertices, pcPosed, which are drawn in place of the mesh's, its triangles being the
//mesh's.  They're already where they go, so its axes are none, and its bounds are its own.  Init puts a mesh where it is.
//
//With bEdges its mesh's edges (CRasterMesh::mauiEdges) are drawn a pixel wide in uiEdgeColour, whatever the lights, and without
//bFaces its triangles aren't.
struct SRasterInstance
{
	CRasterMesh*	pcMesh;
	CRasterPosed*	pcPosed;  //NULL for a rigid mesh.
	SInt32Vec3		asAxes[3];
	SInt32Vec3		asLightAxes[3];
	SInt32Vec3		sOffset;
	bool			bMirrored;
	bool			bUnlit;  //Shaded the most, whatever the lights: its colour is its own (particles).
	bool			bFaces;
	bool			bEdges;
	uint32			uiEdgeColour;  //0xAARRGGBB, solid whatever its alpha.

	void			Init(CRasterMesh* pcRasterMesh);
	void			OnlyTurns(void);
	SRasterVertex*	GetVertices(void) const;
	SInt32Vec3*		GetMin(void) const;
	SInt32Vec3*		GetMax(void) const;
};


class CRasteriser;
struct SRasterInstanceLight;


//A triangle that may draw, and the rows of the target it may draw on.
struct SRasterDrawable
{
	SRasterTriangle*	psTriangle;
	int32				iTop;
	int32				iBottom;
};


//Some of an instance's vertices to project.
struct SRasterProjectJob
{
	CRasteriser*			pcRasteriser;
	SRasterInstance*		psInstance;
	CRasterCamera*			pcCamera;
	uint64					uiPointLights;  //Those that may reach the instance, a bit each.
	SRasterScreenVertex*	psScreen;  //The instance's first vertex.
	size					uiFirst;
	size					uiNumVertices;
	SRasterInstanceLight*	psLight;  //NULL unless its mesh has bumps.
};


//A triangle cut by the near plane: the corners in front of it, and where its edges cross it, each on the screen and as
//weights of the triangle's three corners (RASTER_CLIP_ONE in all), in the triangle's order.  Three or four.
#define RASTER_CLIP_ONE		(1 << 16)

struct SRasterClipVertex
{
	SRasterScreenVertex	sScreen;
	int32				aiWeight[3];
};


struct SRasterClipped
{
	SRasterClipVertex	asVertices[4];
	int32				iNumVertices;
};


//How a bump image (normals in the mesh's space) lights its triangles (CRasteriser::SetBumps): not at all, by the lights far
//away at each pixel (point lights at its vertices), or by every light at each pixel.
enum ERasterBumps
{
	RBU_None,
	RBU_FarLights,
	RBU_AllLights,
};


//What lights an instance's bumped triangles per pixel (CRasterMesh::HasBumps): the lights far away turned into its mesh's space,
//as ProjectInstance turns them, and where in the rasteriser's arrays (parallel to the screen) its first vertex's point shade
//(the point lights' part of its shade, which is all a bumped vertex keeps) and position in the space the instances are put
//in are.  asLightAxes are the instance's; a posed instance's vertices each have their bones' blended rotation too
//(psRotations, CRasterPosed), and its bumps are turned by both.  With RBU_AllLights the point lights that may reach it
//(uiPointLights) are worked out at each pixel, from its position.
struct SRasterInstanceLight
{
	SInt64Vec3			asTowards[RASTER_MAX_DIRECTIONAL_LIGHTS];
	SInt64Vec3			asLightAxes[3];
	SRasterShade*		psPointShades;
	SRasterShade*		psBackPointShades;  //The same for the backs of a two sided mesh's, NULL for another's.
	SInt32Vec3*			psMoved;
	SRasterRotation*	psRotations;
	uint64				uiPointLights;
	SRasterUnitVec3*	psFrameTowards;  //The rasteriser's lights far away, turned by a posed triangle's rotation.
	bool				bAllLights;
};


//A run of triangles lit per pixel by pcBump's normals: its instance's light, and its first vertex on the screen, which the
//point shades are parallel to.  Normals in tangent space (RASTER_BUMP_TANGENT) have its mesh's vertices and their tangent
//spaces, parallel to the screen too, that turn them into the mesh's space; those in the mesh's have NULL.
//
//A two sided run's backs have their own (bBack), whose first vertex on the screen is the first back's.  Their light is on
//the opposite of the bump's normals.
struct SRasterBump
{
	CRasterTexture*			pcBump;
	SRasterInstanceLight*	psLight;
	SRasterScreenVertex*	psScreen;
	SRasterVertex*			psVertices;
	SRasterTangent*			psTangents;
	bool					bBack;

	void	Init(CRasterTexture* pcTheBump, SRasterInstanceLight* psTheLight, SRasterScreenVertex* psTheScreen);
};


//Some of an instance's triangles that are drawn alike: all with one texture, or by the virtual one, or with none.
struct SRasterDrawRun
{
	SRasterTriangle*		psTriangles;
	size					uiNumTriangles;
	SRasterScreenVertex*	psScreen;  //The instance's first vertex.
	size					uiBacks;  //How far after a vertex its back is, for two sided triangles, and 0 for others.
	CRasterTexture*			pcTexture;  //What all its triangles are textured by, NULL for none.
	SInt32Vec2*				psUVs;  //The mesh's first vertex's.
	int32					iSecond;  //Which of a triangle's corners is drawn second, and which third: swapped if it's mirrored.
	int32					iThird;
	ERasterBlend			eBlend;
	bool					bVirtual;
	bool					bBump;
	SRasterBump				sBump;
	SRasterBump				sBackBump;  //As sBump for their backs, if they're two sided.

	SRasterBump*			Bump(bool bBack);
	bool					IsTextured(void) const;
	void					Corners(SRasterTriangle* psTriangle, int32* aiIndex) const;
	SRasterScreenVertex*	Face(SRasterTriangle* psTriangle, int32* aiIndex) const;
};


//Some of an instance's triangles to find the drawables in.  They are the order a band draws in.
struct SRasterListJob
{
	CRasteriser*		pcRasteriser;
	CRasterTarget*		pcTarget;
	SRasterDrawRun		sRun;
	SRasterDrawable*	psDrawables;  //Room for all its triangles.
	size				uiNumDrawables;
	int32				iTop;  //Of all its drawables.
	int32				iBottom;
};


//An edge that may draw, the first of its two vertices in its job's puiEdges, and the rows of the target it's drawn on.
struct SRasterEdgeDrawable
{
	uint32	uiEdge;
	int32	iTop;
	int32	iBottom;
};


//Some of an instance's edges, to find the drawables in and then to draw.
struct SRasterEdgeJob
{
	CRasteriser*			pcRasteriser;
	CRasterTarget*			pcTarget;
	uint32*					puiEdges;
	size					uiNumEdges;
	SRasterScreenVertex*	psScreen;  //The instance's first vertex, on the screen
	SRasterViewVertex*		psView;  //and in the eye's space, for an edge that crosses the near plane.
	uint32					uiColour;
	SRasterEdgeDrawable*	psDrawables;  //Room for all its edges.
	size					uiNumDrawables;
	int32					iTop;  //Of all its drawables.
	int32					iBottom;
};


//Some rows of the target to draw.
struct SRasterBandJob
{
	CRasteriser*	pcRasteriser;
	CRasterTarget*	pcTarget;
	int32			iTop;
	int32			iBottom;
	uint32*			puiWanted;  //Its own bitmap of the virtual texture's pages it wanted.
};


typedef CArrayTemplate<SRasterProjectJob>	CArrayRasterProjectJob;
typedef CArrayTemplate<SRasterListJob>		CArrayRasterListJob;
typedef CArrayTemplate<SRasterBandJob>		CArrayRasterBandJob;
typedef CArrayTemplate<SRasterDrawable>		CArrayRasterDrawable;
typedef CArrayTemplate<SRasterEdgeJob>		CArrayRasterEdgeJob;
typedef CArrayTemplate<SRasterEdgeDrawable>	CArrayRasterEdgeDrawable;
typedef CArrayTemplatePrimitive<uint64>		CArrayRasterLightMask;


//Draws a CRasterMesh with integer arithmetic only, so that every build draws the same pixels (given the same camera axes).
//Triangles are filled by half-space edge functions with the top-left rule so that triangles sharing an edge never leave
//a gap or draw a pixel twice.  A textured triangle's texel is the one its pixel's UV is in, the UV divided by depth across the
//screen with a perspective camera so that a texture doesn't bend, and straight across with an orthographic one.  Opaque triangles write depth.  Transparent ones are drawn after them, unsorted, testing
//depth without writing it.  With instances that goes for all of them: every opaque triangle is drawn before any
//transparent one.
//
//A two sided mesh's (CRasterMesh::IsTwoSided) vertices are on the screen twice: as they are, and after them all again, each in
//the same place and lit by the opposite of its normal.  A two sided triangle seen from behind is drawn with those, the other way
//round, as if it were another triangle's front.
//
//GetLights is what it shades with, which starts as the light it has always had (see CRasterLights).  A vertex's shade is
//worked out when it's projected.  A point light is only worked out for an instance it may reach, by its mesh's bounds
//turned and moved, so msMin and msMax must be up to date, and then only for a vertex within its reach.
//
//Instances' edges (SRasterInstance's bEdges) are drawn after every opaque triangle and before any transparent one, testing and
//writing depth.  One is a pixel in each column it crosses, or in each row if it's steeper, with no end drawn twice where two meet.
//It's drawn as if it were nearer by as far as SetEdgePixels' pixels are wide there, and while any instance's are drawn every triangle
//as if it were farther by as much as its depth changes across a pixel, so that the faces it's the edge of don't hide it however steep
//they're seen: neither moves anything a pixel or more on the screen.
//
//Given jobs that can run at the same time (SetJobs), instances are drawn by them: vertices are projected, then the triangles
//that may draw are found, then the target is drawn a band of rows at a time.  A band draws its triangles in the order they'd
//be drawn in without jobs, and no two bands touch the same pixel or depth, so every byte drawn is the same however many
//threads there are and whichever order the jobs run in.
//
//Draw grows its arrays before it draws anything, and is false, leaving the target as it was, if there isn't the memory.
class CRasteriser
{
protected:
	CArrayRasterScreenVertex	masScreen;  //Only ever grows, as a frame's vertices are about the same as the last's.
	CRasterLights				mcLights;
	SRasterUnitVec3				masTowards[RASTER_MAX_DIRECTIONAL_LIGHTS];  //This frame's, in the space the instances are put in.
	size						muiNumTowards;
	CArrayRasterLightMask		mauiPointLights;  //The point lights that may reach each instance this frame.
	CArrayInt					maiFarFirst;  //This frame's instances, the farthest first: the order transparent ones are drawn in.
	CArrayInt					maiScreenStart;  //Where each instance's vertices start in masScreen.
	CArrayTemplate<SRasterShade>			masPointShades;  //Parallel to masScreen: a bumped vertex's point lights' shade.
	CArrayTemplate<SRasterInstanceLight>	masInstanceLights;  //Each instance's, this frame.
	bool						mbCullBackFaces;
	bool						mbPerspective;  //This frame's camera's, which says how a texture is drawn across a triangle.
	bool						mbGreyLights;  //This frame's lights are all grey, so each vertex keeps one shade, aiShade[0], which is all the fillers read.
	ERasterFilter				meFilter;  //How texels make a pixel's colour: RF_Nearest unless SetFilter says.
	ERasterBumps				meBumps;  //How bump images light: RBU_FarLights unless SetBumps says.
	CArrayTemplate<SInt32Vec3>	masMoved;  //Parallel to masScreen: a bumped vertex's position, with RBU_AllLights.
	CRasterVirtual*				mpcVirtual;  //What meshes with mbVirtual are textured by (SetVirtual), NULL for none.
	CArrayTemplate<SRasterViewVertex>	masView;  //Parallel to masScreen: an instance's vertices in the eye's space, if one is behind the near plane.
	CRasterCamera*				mpcCamera;  //This frame's.
	CArrayUint32				mauiWanted;  //Bitmaps of the virtual texture's pages wanted: the caller's thread's first, then each band job's.
	size						muiWantedLanes;
	CJobs*						mpcJobs;  //What draws instances (SetJobs), NULL to draw them on the caller's thread.
	CArrayRasterProjectJob		masProjectJobs;
	CArrayRasterListJob			masListJobs;
	CArrayRasterBandJob			masBandJobs;
	CArrayRasterDrawable		masDrawables;
	size						muiOpaqueLists;  //How many of masListJobs are opaque: edges are drawn after them.
	CArrayRasterEdgeJob			masEdgeJobs;
	CArrayRasterEdgeDrawable	masEdgeDrawables;
	int32						miEdgePixels;
	bool						mbPushFaces;  //Edges are being drawn: triangles are pushed back (FacePush).

public:
	void	Init(void);
	void	Kill(void);

	void			SetCullBackFaces(bool bCullBackFaces);
	void			SetFilter(ERasterFilter eFilter);
	void			SetBumps(ERasterBumps eBumps);
	void			SetEdgePixels(int32 iPixels);
	void			SetVirtual(CRasterVirtual* pcVirtual);
	CRasterVirtual*	GetVirtual(void);
	void			WantedPages(CArrayInt* paiDest);
	ERasterBumps	GetBumps(void) const;
	void			SetJobs(CJobs* pcJobs);
	CRasterLights*	GetLights(void);

	bool	Draw(CRasterMesh* pcMesh, CRasterCamera* pcCamera, CRasterTarget* pcTarget);
	bool	Draw(SRasterInstance* asInstances, size uiNumInstances, CRasterCamera* pcCamera, CRasterTarget* pcTarget);
	void	DrawTriangle(CRasterTarget* pcTarget, SRasterScreenVertex* psA, SRasterScreenVertex* psB, SRasterScreenVertex* psC, uint32 uiColour, bool bTransparent);

protected:
	bool	GrowScreen(size uiNumVertices);
	bool	GrowWanted(int32 iHeight);
	bool	GrowInstances(SRasterInstance* asInstances, size uiNumInstances, int32 iHeight, bool bJobs);
	uint32*	WantedLane(size uiLane);
	void	PrepareLights(CRasterCamera* pcCamera);
	void	SortFarFirst(SRasterInstance* asInstances, size uiNumInstances, CRasterCamera* pcCamera);
	uint64	FindPointLights(SRasterInstance* psInstance);
	void	ShadePointLights(uint64 uiPointLights, SInt64Vec3* psNormal, SInt32Vec3* psPosition, SRasterShade* psShade);
	void	PrepareInstanceLight(SRasterInstance* psInstance, size uiInstance, size uiScreenStart);
	SRasterInstanceLight*	InstanceLight(size uiInstance);
	void	DrawWithJobs(SRasterInstance* asInstances, size uiNumInstances, CRasterCamera* pcCamera, CRasterTarget* pcTarget);
	size	NumDrawRuns(CRasterMesh* pcMesh, ERasterBlend eBlend);
	void	InitDrawRun(SRasterDrawRun* psDest, CRasterMesh* pcMesh, size uiRun, SRasterScreenVertex* psScreen, ERasterBlend eBlend, bool bMirrored, SRasterInstanceLight* psLight);
	void	DrawMesh(CRasterMesh* pcMesh, SRasterScreenVertex* psScreen, CRasterTarget* pcTarget, ERasterBlend eBlend, bool bMirrored, SRasterInstanceLight* psLight, SRasterDrawable** ppsDrawables);
	void	AddListJobs(SRasterDrawRun* psRun, CRasterTarget* pcTarget, SRasterDrawable** ppsDrawables);
	void	DrawInstance(SRasterInstance* psInstance, size uiInstance, SRasterScreenVertex* psScreen, CRasterTarget* pcTarget, ERasterBlend eBlend, SRasterDrawable** ppsDrawables);
	void	BandTriangles(SRasterBandJob* psJob, size uiFirstList, size uiEndList);
	bool	InitEdgeJob(SRasterEdgeJob* psJob, SRasterInstance* psInstance, SRasterScreenVertex* psScreen, CRasterTarget* pcTarget);
	void	AddEdgeJobs(SRasterInstance* asInstances, size uiNumInstances, CRasterTarget* pcTarget);
	bool	EdgeEnds(SRasterEdgeJob* psJob, uint32 uiEdge, SRasterScreenVertex* asEnds);
	void	DrawEdge(SRasterEdgeJob* psJob, uint32 uiEdge, int32 iTop, int32 iBottom);
	void	BandEdges(SRasterBandJob* psJob);
	int32	FacePush(SRasterScreenVertex* psA, SRasterScreenVertex* psB, SRasterScreenVertex* psC);
	void	DrawTriangleRows(CRasterTarget* pcTarget, SRasterScreenVertex* psA, SRasterScreenVertex* psB, SRasterScreenVertex* psC, uint32 uiColour, ERasterBlend eBlend, int32 iTop, int32 iBottom);
	template<int CHANNELS>
	void	FillTriangleRows(CRasterTarget* pcTarget, SRasterScreenVertex* psA, SRasterScreenVertex* psB, SRasterScreenVertex* psC, uint32 uiColour, ERasterBlend eBlend, int32 iTop, int32 iBottom);
	void	DrawTexturedTriangleRows(CRasterTarget* pcTarget, SRasterScreenVertex* psA, SRasterScreenVertex* psB, SRasterScreenVertex* psC, SInt32Vec2* psUVA, SInt32Vec2* psUVB, SInt32Vec2* psUVC, uint32 uiColour, CRasterTexture* pcTexture, ERasterBlend eBlend, SRasterBump* psBump, uint32* puiWanted, int32 iTop, int32 iBottom);
	void	ProjectInstance(SRasterInstance* psInstance, CRasterCamera* pcCamera, uint64 uiPointLights, SRasterScreenVertex* psScreen, size uiFirst, size uiNumVertices, SRasterInstanceLight* psLight);
	bool	ReachesNear(SRasterInstance* psInstance, SInt32Vec3* psMin, SInt32Vec3* psMax, CRasterCamera* pcCamera);
	void	ViewInstance(SRasterInstance* psInstance, CRasterCamera* pcCamera, SRasterViewVertex* psView);
	bool	ClipNear(SRasterClipped* psDest, SRasterScreenVertex* psScreen, SRasterViewVertex* psView, int32* aiIndex);
	bool	ClipFace(SRasterClipped* psDest, SRasterDrawRun* psRun, SRasterTriangle* psTriangle, int32* aiIndex, bool* pbBack);
	bool	ClippedRows(CRasterTarget* pcTarget, SRasterDrawRun* psRun, SRasterTriangle* psTriangle, int32* piTop, int32* piBottom);
	void	DrawClipped(CRasterTarget* pcTarget, SRasterDrawRun* psRun, SRasterTriangle* psTriangle, uint32* puiWanted, int32 iTop, int32 iBottom);
	void	DrawTriangles(SRasterDrawRun* psRun, CRasterTarget* pcTarget);

	static void	ProjectJob(void* pvJob);
	static void	ListJob(void* pvJob);
	static void	EdgeJob(void* pvJob);
	static void	BandJob(void* pvJob);
};


#endif // __RASTERISER_H__

