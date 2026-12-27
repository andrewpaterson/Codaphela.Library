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
#ifdef __AVX2__
#include <immintrin.h>
#endif
#include "BaseLib/FixedPoint.h"
#include "BaseLib/Int64Vec3.h"
#include "Rasteriser.h"
#include "RasterArray.h"
#include "RasterDivide.h"


//Twice a triangle's area in subpixels squared, 16 pixels.  Below it each covered pixel is worked out exactly, and there
//is little to do because most triangles here cover a few pixels at most.  From it, gradients step across the triangle.
#define RASTER_SMALL_AREA		16

//From this many pixels across, it's worth working out where each row's covered pixels are rather than looking for them.
//A long thin triangle at an angle, as a board's outline makes, covers next to nothing of a very big box.  4 was the
//fastest when measured on a board: at 2 the working out costs more than it saves.
#define RASTER_WIDE_PIXELS		4

//How many pixels of a row a small triangle's box can have for AVX2 to test them at once: two vectors of eight.
#define RASTER_LANES			16

//How much work is one job when drawing with jobs.  Enough jobs for threads to share out what's slow to do, not so many that
//starting them costs anything.
#define RASTER_JOB_VERTICES		32768
#define RASTER_JOB_TRIANGLES	32768
#define RASTER_JOB_ROWS			16

//Twice a triangle's area, or how far a pixel is inside one of its edges: subpixel times subpixel.
typedef SFixed<int64, int64, 8>		SRasterEdge;

//A depth or shade.
typedef SFixed<int64, int64, 0>		SRasterWideWhole;

//How much a depth or shade changes across a pixel.
typedef SFixed<int64, int64, 8>		SRasterGradient;

//A depth or shade part of the way across a triangle: a gradient times a distance in subpixels.
typedef SFixed<int64, int64, 12>	SRasterInterpolated;

//A distance across a triangle.
typedef SFixed<int64, int64, 4>		SRasterWideSubpixel;


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SRasterInstance::Init(CRasterMesh* pcRasterMesh)
{
	int32	iOne;

	iOne = 1 << RASTER_AXIS_BITS;
	pcMesh = pcRasterMesh;
	pcPosed = NULL;
	asAxes[0].Init(iOne, 0, 0);
	asAxes[1].Init(0, iOne, 0);
	asAxes[2].Init(0, 0, iOne);
	sOffset.Init(0, 0, 0);
	bUnlit = false;
	bFaces = true;
	bEdges = false;
	uiEdgeColour = 0xFFFFFFFF;
	OnlyTurns();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SRasterInstance::OnlyTurns(void)
{
	asLightAxes[0] = asAxes[0];
	asLightAxes[1] = asAxes[1];
	asLightAxes[2] = asAxes[2];
	bMirrored = false;
}


//////////////////////////////////////////////////////////////////////////
//
// The vertices drawn, and their bounds before they're turned and moved.
//
//////////////////////////////////////////////////////////////////////////
SRasterVertex* SRasterInstance::GetVertices(void) const { return pcPosed ? pcPosed->masVertices.GetData() : pcMesh->masVertices.GetData(); }
SInt32Vec3* SRasterInstance::GetMin(void) const { return pcPosed ? &pcPosed->msMin : &pcMesh->msMin; }
SInt32Vec3* SRasterInstance::GetMax(void) const { return pcPosed ? &pcPosed->msMax : &pcMesh->msMax; }


//////////////////////////////////////////////////////////////////////////
//
// A shade, no brighter than the most.
//
//////////////////////////////////////////////////////////////////////////
static FORCE_INLINE int32 RasterClampShade(int32 iShade)
{
	return (iShade > RASTER_MAX_SHADE) ? RASTER_MAX_SHADE : iShade;
}


//////////////////////////////////////////////////////////////////////////
//
// A vertex's shade, each channel no brighter than the most.
//
//////////////////////////////////////////////////////////////////////////
static FORCE_INLINE void RasterSetShade(SRasterScreenVertex* psScreen, SRasterShade* psShade)
{
	psScreen->aiShade[0] = RasterClampShade(psShade->r);
	psScreen->aiShade[1] = RasterClampShade(psShade->g);
	psScreen->aiShade[2] = RasterClampShade(psShade->b);
}


//////////////////////////////////////////////////////////////////////////
//
// A mesh's triangles, and their texture runs, drawn with a blend.
//
//////////////////////////////////////////////////////////////////////////
static CArrayRasterTriangle* RasterBlendTriangles(CRasterMesh* pcMesh, ERasterBlend eBlend)
{
	return (eBlend == RB_Opaque) ? &pcMesh->masOpaque : ((eBlend == RB_Alpha) ? &pcMesh->masTransparent : &pcMesh->masAdditive);
}


static CArrayRasterTextureRun* RasterBlendRuns(CRasterMesh* pcMesh, ERasterBlend eBlend)
{
	return (eBlend == RB_Opaque) ? &pcMesh->masOpaqueRuns : ((eBlend == RB_Alpha) ? &pcMesh->masTransparentRuns : &pcMesh->masAdditiveRuns);
}


//////////////////////////////////////////////////////////////////////////
//
// Adds iFacing (a light's dot with a normal, iBits of fraction) of each of
// psAmount's channels to psShade.
//
//////////////////////////////////////////////////////////////////////////
static FORCE_INLINE void RasterAddFacing(SRasterShade* psShade, int64 iFacing, SRasterShade* psAmount, int32 iBits, bool bGrey)
{
	int32	iAdd;

	if (bGrey)
	{
		iAdd = (int32)((iFacing * psAmount->r) >> iBits);
		psShade->r += iAdd;
		psShade->g += iAdd;
		psShade->b += iAdd;
	}
	else
	{
		psShade->r += (int32)((iFacing * psAmount->r) >> iBits);
		psShade->g += (int32)((iFacing * psAmount->g) >> iBits);
		psShade->b += (int32)((iFacing * psAmount->b) >> iBits);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRasteriser::Init(void)
{
	masScreen.Init();
	mbCullBackFaces = true;
	mbGreyLights = false;
	mbPerspective = true;
	meFilter = RF_Nearest;
	meBumps = RBU_FarLights;
	masMoved.Init();
	mpcVirtual = NULL;
	masView.Init();
	mpcCamera = NULL;
	mauiWanted.Init();
	muiWantedLanes = 0;
	mpcJobs = NULL;
	masProjectJobs.Init();
	masListJobs.Init();
	masBandJobs.Init();
	masDrawables.Init();
	muiOpaqueLists = 0;
	masEdgeJobs.Init();
	masEdgeDrawables.Init();
	miEdgePixels = 0;
	mbPushFaces = false;
	mcLights.Init();
	muiNumTowards = 0;
	mauiPointLights.Init();
	maiFarFirst.Init();
	maiScreenStart.Init();
	masPointShades.Init();
	masInstanceLights.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRasteriser::Kill(void)
{
	mauiWanted.Kill();
	masView.Kill();
	masInstanceLights.Kill();
	masPointShades.Kill();
	masMoved.Kill();
	maiScreenStart.Kill();
	maiFarFirst.Kill();
	mauiPointLights.Kill();
	mcLights.Kill();
	masEdgeDrawables.Kill();
	masEdgeJobs.Kill();
	masDrawables.Kill();
	masBandJobs.Kill();
	masListJobs.Kill();
	masProjectJobs.Kill();
	masScreen.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRasteriser::SetCullBackFaces(bool bCullBackFaces)
{
	mbCullBackFaces = bCullBackFaces;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRasteriser::SetFilter(ERasterFilter eFilter)
{
	meFilter = eFilter;
}


//////////////////////////////////////////////////////////////////////////
//
// How bump images light: RBU_None draws a bumped mesh as if it had no bump
// images, the fastest; RBU_FarLights lights each pixel by its bump with
// the lights far away, and its point lights at its vertices; RBU_AllLights
// works out the point lights at each pixel too.
//
//////////////////////////////////////////////////////////////////////////
void CRasteriser::SetBumps(ERasterBumps eBumps)
{
	meBumps = eBumps;
}


ERasterBumps CRasteriser::GetBumps(void) const
{
	return meBumps;
}


void CRasteriser::SetEdgePixels(int32 iPixels) { miEdgePixels = iPixels; }


//////////////////////////////////////////////////////////////////////////
//
// What meshes with mbVirtual are textured by, NULL for none.  Its pages
// wanted are noted from here on, until WantedPages.
//
//////////////////////////////////////////////////////////////////////////
void CRasteriser::SetVirtual(CRasterVirtual* pcVirtual)
{
	mpcVirtual = pcVirtual;
	mauiWanted.ReInit();
	muiWantedLanes = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CRasterVirtual* CRasteriser::GetVirtual(void)
{
	return mpcVirtual;
}


//////////////////////////////////////////////////////////////////////////
//
// A bitmap for each band a target iHeight rows high may have, and one for
// the caller's thread, each kept from frame to frame until WantedPages.
// False, leaving them as they were, if there isn't the memory.
//
//////////////////////////////////////////////////////////////////////////
bool CRasteriser::GrowWanted(int32 iHeight)
{
	size	uiLanes;
	size	uiWords;
	size	uiOld;

	if (mpcVirtual == NULL)
	{
		return true;
	}
	uiLanes = 1 + (size)((iHeight + RASTER_JOB_ROWS - 1) / RASTER_JOB_ROWS);
	if (uiLanes <= muiWantedLanes)
	{
		return true;
	}
	uiWords = mpcVirtual->NumWantedWords();
	uiOld = mauiWanted.NumElements();
	if (!RasterResize(&mauiWanted, (uint64)uiLanes * (uint64)uiWords))
	{
		return false;
	}
	memset(mauiWanted.GetData() + uiOld, 0, ((uiLanes * uiWords) - uiOld) * sizeof(uint32));
	muiWantedLanes = uiLanes;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32* CRasteriser::WantedLane(size uiLane)
{
	return mauiWanted.GetData() + (uiLane * mpcVirtual->NumWantedWords());
}


//////////////////////////////////////////////////////////////////////////
//
// The virtual texture's pages wanted since the last call and not in its
// cache, three ints each (level, x, y), the coarsest first; those in it
// are marked used (CRasterVirtual::WantedPages).
//
//////////////////////////////////////////////////////////////////////////
void CRasteriser::WantedPages(CArrayInt* paiDest)
{
	CArrayTemplate<uint32*>	apuiLanes;
	size					i;

	if ((mpcVirtual == NULL) || (muiWantedLanes == 0))
	{
		return;
	}
	apuiLanes.Init();
	for (i = 0; i < muiWantedLanes; i++)
	{
		*apuiLanes.Add() = WantedLane(i);
	}
	mpcVirtual->WantedPages(paiDest, apuiLanes.GetData(), muiWantedLanes);
	apuiLanes.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRasteriser::SetJobs(CJobs* pcJobs)
{
	mpcJobs = pcJobs;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CRasterLights* CRasteriser::GetLights(void)
{
	return &mcLights;
}


//////////////////////////////////////////////////////////////////////////
//
// Each light far away towards it in the space the instances are put in, for
// this frame.
//
//////////////////////////////////////////////////////////////////////////
void CRasteriser::PrepareLights(CRasterCamera* pcCamera)
{
	SRasterDirectionalLight*	psLight;
	size						i;

	mbGreyLights = mcLights.IsGrey();
	muiNumTowards = mcLights.masDirectional.NumElements();
	for (i = 0; i < muiNumTowards; i++)
	{
		psLight = mcLights.masDirectional.Get(i);
		if (psLight->bOnScreen)
		{
			pcCamera->ViewToMesh(&masTowards[i], &psLight->sTowards);
		}
		else
		{
			masTowards[i] = psLight->sTowards;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The point lights that may reach an instance: those whose reach gets to the
// box its mesh's bounds are in once turned and moved.
//
//////////////////////////////////////////////////////////////////////////
uint64 CRasteriser::FindPointLights(SRasterInstance* psInstance)
{
	SRasterPointLight*	psLight;
	SInt64Vec3			sCorner;
	SInt64Vec3			sMin;
	SInt64Vec3			sMax;
	int64				aiMoved[3];
	int64				aiClosest[3];
	int64				aiLight[3];
	uint64				uiPointLights;
	uint64				uiSquared;
	SInt32Vec3*			psMeshMin;
	SInt32Vec3*			psMeshMax;
	size				uiNumLights;
	size				i;
	int					iCorner;
	int					iAxis;

	uiNumLights = mcLights.masPoint.NumElements();
	if (uiNumLights == 0)
	{
		return 0;
	}

	psMeshMin = psInstance->GetMin();
	psMeshMax = psInstance->GetMax();
	sMin.Init(0x7FFFFFFFFFFFFFFFLL, 0x7FFFFFFFFFFFFFFFLL, 0x7FFFFFFFFFFFFFFFLL);
	sMax.Init(-0x7FFFFFFFFFFFFFFFLL, -0x7FFFFFFFFFFFFFFFLL, -0x7FFFFFFFFFFFFFFFLL);
	for (iCorner = 0; iCorner < 8; iCorner++)
	{
		sCorner.Init((iCorner & 1) ? psMeshMax->x : psMeshMin->x, (iCorner & 2) ? psMeshMax->y : psMeshMin->y, (iCorner & 4) ? psMeshMax->z : psMeshMin->z);
		for (iAxis = 0; iAxis < 3; iAxis++)
		{
			aiMoved[iAxis] = ((sCorner.x * psInstance->asAxes[iAxis].x + sCorner.y * psInstance->asAxes[iAxis].y + sCorner.z * psInstance->asAxes[iAxis].z) >> RASTER_AXIS_BITS) + (&psInstance->sOffset.x)[iAxis];
		}
		sMin.Init((aiMoved[0] < sMin.x) ? aiMoved[0] : sMin.x, (aiMoved[1] < sMin.y) ? aiMoved[1] : sMin.y, (aiMoved[2] < sMin.z) ? aiMoved[2] : sMin.z);
		sMax.Init((aiMoved[0] > sMax.x) ? aiMoved[0] : sMax.x, (aiMoved[1] > sMax.y) ? aiMoved[1] : sMax.y, (aiMoved[2] > sMax.z) ? aiMoved[2] : sMax.z);
	}

	uiPointLights = 0;
	for (i = 0; i < uiNumLights; i++)
	{
		psLight = mcLights.masPoint.Get(i);
		aiLight[0] = psLight->sPosition.x;
		aiLight[1] = psLight->sPosition.y;
		aiLight[2] = psLight->sPosition.z;
		uiSquared = 0;
		for (iAxis = 0; iAxis < 3; iAxis++)
		{
			aiClosest[iAxis] = aiLight[iAxis];
			if (aiClosest[iAxis] < (&sMin.x)[iAxis])
			{
				aiClosest[iAxis] = (&sMin.x)[iAxis];
			}
			else if (aiClosest[iAxis] > (&sMax.x)[iAxis])
			{
				aiClosest[iAxis] = (&sMax.x)[iAxis];
			}
			aiClosest[iAxis] -= aiLight[iAxis];
			if ((aiClosest[iAxis] >= psLight->iReach) || (aiClosest[iAxis] <= -psLight->iReach))
			{
				uiSquared = psLight->uiReachSquared;
				break;
			}
			uiSquared += (uint64)(aiClosest[iAxis] * aiClosest[iAxis]);
		}
		if (uiSquared < psLight->uiReachSquared)
		{
			uiPointLights |= (uint64)1 << i;
		}
	}
	return uiPointLights;
}


//////////////////////////////////////////////////////////////////////////
//
// What the point lights in uiPointLights add at a vertex.  psNormal is its
// normal in the space the instances are put in, as psPosition is.
//
//////////////////////////////////////////////////////////////////////////
void CRasteriser::ShadePointLights(uint64 uiPointLights, SInt64Vec3* psNormal, SInt32Vec3* psPosition, SRasterShade* psShade)
{
	size	i;

	for (i = 0; uiPointLights != 0; i++, uiPointLights >>= 1)
	{
		if (uiPointLights & 1)
		{
			RasterPointShade(mcLights.masPoint.Get(i), psNormal, psPosition, psShade);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// False, drawing nothing, if there isn't the memory.
//
//////////////////////////////////////////////////////////////////////////
bool CRasteriser::Draw(CRasterMesh* pcMesh, CRasterCamera* pcCamera, CRasterTarget* pcTarget)
{
	size						i;
	size						j;
	size						uiNumVertices;
	SRasterVertex*				psVertex;
	SRasterScreenVertex*		psScreen;
	SFixed<int32, int32, 28>	sDot;
	SInt64Vec3					sNormal;
	uint64						uiPointLights;
	SRasterShade				sShade;
	SRasterShade				sPoint;
	SRasterInstanceLight*		psLight;
	SRasterInstance				sInstance;
	int32						iShade;
	bool						bBumps;

	if (pcMesh->IsTwoSided())
	{
		sInstance.Init(pcMesh);
		return Draw(&sInstance, 1, pcCamera, pcTarget);
	}

	uiNumVertices = pcMesh->masVertices.NumElements();
	bBumps = (meBumps != RBU_None) && pcMesh->HasBumps();
	if (!GrowWanted(pcTarget->miHeight) || !GrowScreen(uiNumVertices) || (bBumps && !RasterResize(&masInstanceLights, 1)))
	{
		return false;
	}

	pcCamera->Prepare(pcTarget->miWidth, pcTarget->miHeight);
	PrepareLights(pcCamera);
	mpcCamera = pcCamera;
	mbPerspective = pcCamera->GetProjection() == RP_Perspective;
	//All the point lights, as the mesh is where it is.
	uiPointLights = (mcLights.masPoint.NumElements() == 0) ? 0 : ((((uint64)1 << (mcLights.masPoint.NumElements() - 1)) << 1) - 1);

	//The mesh is in the space the lights are, so its bumps are lit by them as they are.
	psLight = NULL;
	if (bBumps)
	{
		psLight = masInstanceLights.Get(0);
		for (j = 0; j < muiNumTowards; j++)
		{
			psLight->asTowards[j].Init(masTowards[j].x.miRaw, masTowards[j].y.miRaw, masTowards[j].z.miRaw);
		}
		psLight->asLightAxes[0].Init(1 << RASTER_AXIS_BITS, 0, 0);
		psLight->asLightAxes[1].Init(0, 1 << RASTER_AXIS_BITS, 0);
		psLight->asLightAxes[2].Init(0, 0, 1 << RASTER_AXIS_BITS);
		psLight->psPointShades = masPointShades.GetData();
		psLight->psBackPointShades = NULL;
		psLight->psRotations = NULL;
		psLight->psFrameTowards = masTowards;
		psLight->bAllLights = meBumps == RBU_AllLights;
		psLight->psMoved = NULL;
		psLight->uiPointLights = uiPointLights;
		if (psLight->bAllLights)
		{
			psLight->psMoved = masMoved.GetData();
			for (i = 0; i < uiNumVertices; i++)
			{
				psLight->psMoved[i] = pcMesh->masVertices.Get(i)->sPosition;
			}
		}
	}

	psVertex = pcMesh->masVertices.GetData();
	psScreen = masScreen.GetData();

	for (i = 0; i < uiNumVertices; i++)
	{
		pcCamera->Project(&psScreen[i], &psVertex[i].sPosition);

		//Grey lights: one shade a vertex, which is all the fillers read when the lights are grey (aiShade[0]).
		if (mbGreyLights)
		{
			iShade = mcLights.msAmbient.r;
			for (j = 0; j < muiNumTowards; j++)
			{
				sDot = psVertex[i].sNormal.x * masTowards[j].x + psVertex[i].sNormal.y * masTowards[j].y + psVertex[i].sNormal.z * masTowards[j].z;
				if (sDot.miRaw > 0)
				{
					iShade += (int32)(((int64)sDot.miRaw * mcLights.masDirectional.Get(j)->sAmount.r) >> 28);
				}
			}
			if ((uiPointLights != 0) || psLight)
			{
				sPoint.Init(0);
				if (uiPointLights != 0)
				{
					sNormal.Init(psVertex[i].sNormal.x.miRaw, psVertex[i].sNormal.y.miRaw, psVertex[i].sNormal.z.miRaw);
					ShadePointLights(uiPointLights, &sNormal, &psVertex[i].sPosition, &sPoint);
				}
				iShade += sPoint.r;
				if (psLight)
				{
					psLight->psPointShades[i] = sPoint;
				}
			}
			psScreen[i].aiShade[0] = RasterClampShade(iShade);
			continue;
		}

		sShade = mcLights.msAmbient;
		for (j = 0; j < muiNumTowards; j++)
		{
			sDot = psVertex[i].sNormal.x * masTowards[j].x + psVertex[i].sNormal.y * masTowards[j].y + psVertex[i].sNormal.z * masTowards[j].z;
			if (sDot.miRaw < 0)
			{
				sDot.miRaw = 0;
			}
			RasterAddFacing(&sShade, sDot.miRaw, &mcLights.masDirectional.Get(j)->sAmount, 28, false);
		}
		sPoint.Init(0);
		if (uiPointLights != 0)
		{
			sNormal.Init(psVertex[i].sNormal.x.miRaw, psVertex[i].sNormal.y.miRaw, psVertex[i].sNormal.z.miRaw);
			ShadePointLights(uiPointLights, &sNormal, &psVertex[i].sPosition, &sPoint);
		}
		sShade.r += sPoint.r;
		sShade.g += sPoint.g;
		sShade.b += sPoint.b;
		RasterSetShade(&psScreen[i], &sShade);
		if (psLight)
		{
			psLight->psPointShades[i] = sPoint;
		}
	}

	//Bounds reaching nearer the eye than the near plane: every vertex in the eye's space, to cut the triangles that cross it with.
	if (ReachesNear(NULL, &pcMesh->msMin, &pcMesh->msMax, pcCamera))
	{
		for (i = 0; i < uiNumVertices; i++)
		{
			pcCamera->ToView(masView.Get(i), &psVertex[i].sPosition);
		}
	}

	DrawMesh(pcMesh, psScreen, pcTarget, RB_Opaque, false, psLight, NULL);
	DrawMesh(pcMesh, psScreen, pcTarget, RB_Alpha, false, psLight, NULL);
	DrawMesh(pcMesh, psScreen, pcTarget, RB_Additive, false, psLight, NULL);
	mbGreyLights = false;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Every array instances are drawn with, with room for them, before anything
// is drawn: false, leaving the target as it was, if there isn't the memory.
//
//////////////////////////////////////////////////////////////////////////
bool CRasteriser::GrowInstances(SRasterInstance* asInstances, size uiNumInstances, int32 iHeight, bool bJobs)
{
	size	uiNumVertices;
	size	uiNumTriangles;
	size	uiNumEdges;
	size	i;

	uiNumVertices = 0;
	uiNumTriangles = 0;
	uiNumEdges = 0;
	for (i = 0; i < uiNumInstances; i++)
	{
		uiNumVertices += asInstances[i].pcMesh->NumScreenVertices();
		uiNumTriangles += asInstances[i].bFaces ? asInstances[i].pcMesh->NumTriangles() : 0;
		uiNumEdges += asInstances[i].bEdges ? asInstances[i].pcMesh->NumEdges() : 0;
	}
	if (!GrowWanted(iHeight) || !GrowScreen(uiNumVertices) || !RasterResize(&mauiPointLights, uiNumInstances) || !RasterResize(&masInstanceLights, uiNumInstances))
	{
		return false;
	}
	if (bJobs && (masDrawables.NumElements() < uiNumTriangles) && !RasterResize(&masDrawables, uiNumTriangles))
	{
		return false;
	}
	return !bJobs || (masEdgeDrawables.NumElements() >= uiNumEdges) || RasterResize(&masEdgeDrawables, uiNumEdges);
}


//////////////////////////////////////////////////////////////////////////
//
// The screen holds every instance's vertices, one after another, so that the
// transparent triangles drawn after all the opaque ones use them as they are.
// False, drawing nothing, if there isn't the memory.
//
//////////////////////////////////////////////////////////////////////////
bool CRasteriser::Draw(SRasterInstance* asInstances, size uiNumInstances, CRasterCamera* pcCamera, CRasterTarget* pcTarget)
{
	SRasterScreenVertex*	psScreen;
	SRasterEdgeJob			sEdges;
	size					uiNumVertices;
	size					i;
	size					j;
	int						iInstance;
	bool					bJobs;

	bJobs = (mpcJobs != NULL) && (mpcJobs->NumThreads() > 1);
	if (!GrowInstances(asInstances, uiNumInstances, pcTarget->miHeight, bJobs))
	{
		return false;
	}

	pcCamera->Prepare(pcTarget->miWidth, pcTarget->miHeight);
	PrepareLights(pcCamera);
	mpcCamera = pcCamera;
	mbPerspective = pcCamera->GetProjection() == RP_Perspective;

	mbPushFaces = false;
	for (i = 0; i < uiNumInstances; i++)
	{
		mbPushFaces = mbPushFaces || asInstances[i].bEdges;
		mauiPointLights.SetValue(i, FindPointLights(&asInstances[i]));
	}

	uiNumVertices = 0;
	for (i = 0; i < uiNumInstances; i++)
	{
		PrepareInstanceLight(&asInstances[i], i, uiNumVertices);
		uiNumVertices += asInstances[i].pcMesh->NumScreenVertices();
	}

	if (bJobs)
	{
		DrawWithJobs(asInstances, uiNumInstances, pcCamera, pcTarget);
		mbGreyLights = false;
		mbPushFaces = false;
		return true;
	}

	psScreen = masScreen.GetData();
	for (i = 0; i < uiNumInstances; i++)
	{
		ProjectInstance(&asInstances[i], pcCamera, mauiPointLights.GetValue(i), psScreen, 0, asInstances[i].pcMesh->masVertices.NumElements(), InstanceLight(i));
		if (ReachesNear(&asInstances[i], asInstances[i].GetMin(), asInstances[i].GetMax(), pcCamera))
		{
			ViewInstance(&asInstances[i], pcCamera, masView.GetData() + (psScreen - masScreen.GetData()));
		}
		DrawInstance(&asInstances[i], i, psScreen, pcTarget, RB_Opaque, NULL);
		psScreen += asInstances[i].pcMesh->NumScreenVertices();
	}
	psScreen = masScreen.GetData();
	for (i = 0; i < uiNumInstances; i++)
	{
		if (InitEdgeJob(&sEdges, &asInstances[i], psScreen, pcTarget))
		{
			for (j = 0; j < sEdges.uiNumEdges; j++)
			{
				DrawEdge(&sEdges, (uint32)j, 0, pcTarget->miHeight - 1);
			}
		}
		psScreen += asInstances[i].pcMesh->NumScreenVertices();
	}

	//Transparent instances the farthest first, so each is blended over what's behind it; additive ones in any order.
	SortFarFirst(asInstances, uiNumInstances, pcCamera);
	for (i = 0; i < uiNumInstances; i++)
	{
		iInstance = maiFarFirst.GetValue(i);
		DrawInstance(&asInstances[iInstance], iInstance, &masScreen.GetData()[maiScreenStart.GetValue(iInstance)], pcTarget, RB_Alpha, NULL);
	}
	psScreen = masScreen.GetData();
	for (i = 0; i < uiNumInstances; i++)
	{
		DrawInstance(&asInstances[i], i, psScreen, pcTarget, RB_Additive, NULL);
		psScreen += asInstances[i].pcMesh->NumScreenVertices();
	}
	mbGreyLights = false;
	mbPushFaces = false;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The instances' order farthest first, by how deep the middle of each's
// bounds is from the eye, and where each one's vertices start on the
// screen.
//
//////////////////////////////////////////////////////////////////////////
void CRasteriser::SortFarFirst(SRasterInstance* asInstances, size uiNumInstances, CRasterCamera* pcCamera)
{
	CArrayInt				aiDepth;
	SRasterScreenVertex		sScreen;
	SInt64Vec3				sMiddle;
	SInt64Vec3				asAxes[3];
	SInt32Vec3				sMoved;
	SInt32Vec3*				psMin;
	SInt32Vec3*				psMax;
	size					i;
	size					j;
	int32					iStart;
	int						iDepth;
	int						k;

	maiFarFirst.ReInit();
	maiScreenStart.ReInit();
	aiDepth.Init();
	iStart = 0;
	for (i = 0; i < uiNumInstances; i++)
	{
		maiScreenStart.Add(iStart);
		iStart += (int32)asInstances[i].pcMesh->NumScreenVertices();

		psMin = asInstances[i].GetMin();
		psMax = asInstances[i].GetMax();
		sMiddle.Init(((int64)psMin->x + psMax->x) / 2, ((int64)psMin->y + psMax->y) / 2, ((int64)psMin->z + psMax->z) / 2);
		for (k = 0; k < 3; k++)
		{
			asAxes[k].Init(asInstances[i].asAxes[k].x, asInstances[i].asAxes[k].y, asInstances[i].asAxes[k].z);
		}
		sMoved.Init((int32)(Int64Vec3Dot(&sMiddle, &asAxes[0]) >> RASTER_AXIS_BITS) + asInstances[i].sOffset.x,
					(int32)(Int64Vec3Dot(&sMiddle, &asAxes[1]) >> RASTER_AXIS_BITS) + asInstances[i].sOffset.y,
					(int32)(Int64Vec3Dot(&sMiddle, &asAxes[2]) >> RASTER_AXIS_BITS) + asInstances[i].sOffset.z);
		pcCamera->Project(&sScreen, &sMoved);

		//A larger depth is nearer; inserted after every one as far or farther, so equal depths keep their order.
		iDepth = sScreen.iDepth;
		for (j = 0; j < aiDepth.NumElements(); j++)
		{
			if (aiDepth.GetValue(j) > iDepth)
			{
				break;
			}
		}
		aiDepth.InsertAt(iDepth, j);
		maiFarFirst.InsertAt((int)i, j);
	}
	aiDepth.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A mesh's UVs, or NULL if it hasn't one for each vertex.
//
//////////////////////////////////////////////////////////////////////////
static SInt32Vec2* RasterMeshUVs(CRasterMesh* pcMesh)
{
	if (pcMesh->masUVs.NumElements() != pcMesh->masVertices.NumElements())
	{
		return NULL;
	}
	return pcMesh->masUVs.GetData();
}


//////////////////////////////////////////////////////////////////////////
//
// What a run is textured by: NULL for none, for a texture the mesh hasn't
// got, and for a mesh with no UVs.
//
//////////////////////////////////////////////////////////////////////////
static CRasterTexture* RasterRunTexture(CRasterMesh* pcMesh, SRasterTextureRun* psRun, SInt32Vec2* psUVs)
{
	if (psUVs == NULL)
	{
		return NULL;
	}
	return pcMesh->GetTexture(psRun->iTexture);
}


//////////////////////////////////////////////////////////////////////////
//
// The fronts of triangles whose normals are in the mesh's space.
//
//////////////////////////////////////////////////////////////////////////
void SRasterBump::Init(CRasterTexture* pcTheBump, SRasterInstanceLight* psTheLight, SRasterScreenVertex* psTheScreen)
{
	pcBump = pcTheBump;
	psLight = psTheLight;
	psScreen = psTheScreen;
	psVertices = NULL;
	psTangents = NULL;
	bBack = false;
}


//////////////////////////////////////////////////////////////////////////
//
// A textured run's bump, filled into *psBump, or false if it has none or
// its instance isn't lit per pixel.  One in tangent space is drawn only if
// the mesh has its tangent spaces.
//
//////////////////////////////////////////////////////////////////////////
static bool RasterRunBump(SRasterBump* psBump, CRasterMesh* pcMesh, SRasterTextureRun* psRun, SRasterInstanceLight* psLight, SRasterScreenVertex* psScreen)
{
	CRasterTexture*	pcBump;

	if ((psLight == NULL) || (psRun->iBump == RASTER_NO_TEXTURE))
	{
		return false;
	}
	pcBump = pcMesh->GetTexture(psRun->iBump);
	if (pcBump == NULL)
	{
		return false;
	}
	psBump->Init(pcBump, psLight, psScreen);
	if (psRun->iBumpSpace == RASTER_BUMP_TANGENT)
	{
		if (pcMesh->masTangents.NumElements() != pcMesh->masVertices.NumElements())
		{
			return false;
		}
		psBump->psVertices = pcMesh->masVertices.GetData();
		psBump->psTangents = pcMesh->masTangents.GetData();
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What lights its fronts per pixel, or its backs, which only a two sided
// run has.  NULL if nothing does.
//
//////////////////////////////////////////////////////////////////////////
FORCE_INLINE SRasterBump* SRasterDrawRun::Bump(bool bBack)
{
	if (!bBump)
	{
		return NULL;
	}
	return bBack ? &sBackBump : &sBump;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
FORCE_INLINE bool SRasterDrawRun::IsTextured(void) const
{
	return (pcTexture != NULL) || bVirtual;
}


//////////////////////////////////////////////////////////////////////////
//
// An instance whose mesh has bumps, and is lit and not posed (posing moves
// its normals away from its bump images'), has the lights far away turned
// into its mesh's space, as ProjectInstance turns them, and its vertices'
// point shades from uiScreenStart.  Done before any job runs.
//
//////////////////////////////////////////////////////////////////////////
void CRasteriser::PrepareInstanceLight(SRasterInstance* psInstance, size uiInstance, size uiScreenStart)
{
	SRasterInstanceLight*	psLight;
	SInt64Vec3				sLightAxes[3];
	size					i;

	psLight = masInstanceLights.Get(uiInstance);
	psLight->psPointShades = NULL;
	if ((meBumps == RBU_None) || psInstance->bUnlit || !psInstance->pcMesh->HasBumps())
	{
		return;
	}
	//A posed instance is bumped only if its pose kept its vertices' rotations.
	psLight->psRotations = NULL;
	if (psInstance->pcPosed != NULL)
	{
		if (psInstance->pcPosed->masRotations.NumElements() != psInstance->pcMesh->masVertices.NumElements())
		{
			return;
		}
		psLight->psRotations = psInstance->pcPosed->masRotations.GetData();
	}

	for (i = 0; i < 3; i++)
	{
		sLightAxes[i].Init(psInstance->asLightAxes[i].x, psInstance->asLightAxes[i].y, psInstance->asLightAxes[i].z);
		psLight->asLightAxes[i] = sLightAxes[i];
	}
	for (i = 0; i < muiNumTowards; i++)
	{
		psLight->asTowards[i].Init((sLightAxes[0].x * masTowards[i].x.miRaw + sLightAxes[1].x * masTowards[i].y.miRaw + sLightAxes[2].x * masTowards[i].z.miRaw) >> RASTER_AXIS_BITS,
								   (sLightAxes[0].y * masTowards[i].x.miRaw + sLightAxes[1].y * masTowards[i].y.miRaw + sLightAxes[2].y * masTowards[i].z.miRaw) >> RASTER_AXIS_BITS,
								   (sLightAxes[0].z * masTowards[i].x.miRaw + sLightAxes[1].z * masTowards[i].y.miRaw + sLightAxes[2].z * masTowards[i].z.miRaw) >> RASTER_AXIS_BITS);
	}
	psLight->psPointShades = masPointShades.GetData() + uiScreenStart;
	psLight->psBackPointShades = psInstance->pcMesh->IsTwoSided() ? psLight->psPointShades + psInstance->pcMesh->masVertices.NumElements() : NULL;
	psLight->psFrameTowards = masTowards;
	psLight->bAllLights = meBumps == RBU_AllLights;
	psLight->psMoved = psLight->bAllLights ? masMoved.GetData() + uiScreenStart : NULL;
	psLight->uiPointLights = mauiPointLights.GetValue(uiInstance);
}


//////////////////////////////////////////////////////////////////////////
//
// An instance's light this frame, NULL if it isn't lit per pixel.
//
//////////////////////////////////////////////////////////////////////////
SRasterInstanceLight* CRasteriser::InstanceLight(size uiInstance)
{
	SRasterInstanceLight*	psLight;

	psLight = masInstanceLights.Get(uiInstance);
	return (psLight->psPointShades != NULL) ? psLight : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// GrowInstances has made room for the drawables, as allocating them isn't
// for the jobs to do.
//
//////////////////////////////////////////////////////////////////////////
void CRasteriser::DrawWithJobs(SRasterInstance* asInstances, size uiNumInstances, CRasterCamera* pcCamera, CRasterTarget* pcTarget)
{
	SRasterProjectJob*		psProjectJob;
	SRasterBandJob*			psBandJob;
	SRasterScreenVertex*	psScreen;
	SRasterDrawable*		psDrawables;
	size					uiNumVertices;
	size					uiFirst;
	size					i;
	int32					iTop;
	int						iInstance;

	masProjectJobs.Resize(0);
	psScreen = masScreen.GetData();
	for (i = 0; i < uiNumInstances; i++)
	{
		uiNumVertices = asInstances[i].pcMesh->masVertices.NumElements();
		for (uiFirst = 0; uiFirst < uiNumVertices; uiFirst += RASTER_JOB_VERTICES)
		{
			psProjectJob = masProjectJobs.Add();
			psProjectJob->pcRasteriser = this;
			psProjectJob->psInstance = &asInstances[i];
			psProjectJob->pcCamera = pcCamera;
			psProjectJob->uiPointLights = mauiPointLights.GetValue(i);
			psProjectJob->psScreen = psScreen;
			psProjectJob->uiFirst = uiFirst;
			psProjectJob->uiNumVertices = ((uiNumVertices - uiFirst) < RASTER_JOB_VERTICES) ? (uiNumVertices - uiFirst) : RASTER_JOB_VERTICES;
			psProjectJob->psLight = InstanceLight(i);
		}
		psScreen += asInstances[i].pcMesh->NumScreenVertices();
	}
	for (i = 0; i < masProjectJobs.NumElements(); i++)
	{
		mpcJobs->Run(ProjectJob, masProjectJobs.Get(i));
	}
	mpcJobs->Wait();

	//An instance whose bounds reach nearer the eye than the near plane: its vertices in the eye's space, to cut its triangles with.
	psScreen = masScreen.GetData();
	for (i = 0; i < uiNumInstances; i++)
	{
		if (ReachesNear(&asInstances[i], asInstances[i].GetMin(), asInstances[i].GetMax(), pcCamera))
		{
			ViewInstance(&asInstances[i], pcCamera, masView.GetData() + (psScreen - masScreen.GetData()));
		}
		psScreen += asInstances[i].pcMesh->NumScreenVertices();
	}

	//All the opaque triangles, then the transparent ones the farthest first, then the additive ones, as without jobs.
	masListJobs.Resize(0);
	psDrawables = masDrawables.GetData();
	psScreen = masScreen.GetData();
	for (i = 0; i < uiNumInstances; i++)
	{
		DrawInstance(&asInstances[i], i, psScreen, pcTarget, RB_Opaque, &psDrawables);
		psScreen += asInstances[i].pcMesh->NumScreenVertices();
	}
	muiOpaqueLists = masListJobs.NumElements();
	SortFarFirst(asInstances, uiNumInstances, pcCamera);
	for (i = 0; i < uiNumInstances; i++)
	{
		iInstance = maiFarFirst.GetValue(i);
		DrawInstance(&asInstances[iInstance], iInstance, &masScreen.GetData()[maiScreenStart.GetValue(iInstance)], pcTarget, RB_Alpha, &psDrawables);
	}
	psScreen = masScreen.GetData();
	for (i = 0; i < uiNumInstances; i++)
	{
		DrawInstance(&asInstances[i], i, psScreen, pcTarget, RB_Additive, &psDrawables);
		psScreen += asInstances[i].pcMesh->NumScreenVertices();
	}
	for (i = 0; i < masListJobs.NumElements(); i++)
	{
		mpcJobs->Run(ListJob, masListJobs.Get(i));
	}
	AddEdgeJobs(asInstances, uiNumInstances, pcTarget);
	for (i = 0; i < masEdgeJobs.NumElements(); i++)
	{
		mpcJobs->Run(EdgeJob, masEdgeJobs.Get(i));
	}
	mpcJobs->Wait();

	masBandJobs.Resize(0);
	for (iTop = 0; iTop < pcTarget->miHeight; iTop += RASTER_JOB_ROWS)
	{
		psBandJob = masBandJobs.Add();
		psBandJob->pcRasteriser = this;
		psBandJob->pcTarget = pcTarget;
		psBandJob->iTop = iTop;
		psBandJob->iBottom = (iTop + RASTER_JOB_ROWS - 1 < pcTarget->miHeight - 1) ? iTop + RASTER_JOB_ROWS - 1 : pcTarget->miHeight - 1;
		psBandJob->puiWanted = (mpcVirtual != NULL) ? WantedLane(masBandJobs.NumElements()) : NULL;
	}
	for (i = 0; i < masBandJobs.NumElements(); i++)
	{
		mpcJobs->Run(BandJob, masBandJobs.Get(i));
	}
	mpcJobs->Wait();
}


//////////////////////////////////////////////////////////////////////////
//
// How many runs there are for InitDrawRun: one at least.
//
//////////////////////////////////////////////////////////////////////////
size CRasteriser::NumDrawRuns(CRasterMesh* pcMesh, ERasterBlend eBlend)
{
	size	uiNumRuns;

	uiNumRuns = RasterBlendRuns(pcMesh, eBlend)->NumElements();
	return (uiNumRuns != 0) ? uiNumRuns : 1;
}


//////////////////////////////////////////////////////////////////////////
//
// One of the runs an instance's triangles of a blend are drawn in, a
// texture's each.  A mesh with none has all its triangles in one, with no
// texture.  With the virtual texture every triangle is textured by it, and
// bumped by its normals.
//
//////////////////////////////////////////////////////////////////////////
void CRasteriser::InitDrawRun(SRasterDrawRun* psDest, CRasterMesh* pcMesh, size uiRun, SRasterScreenVertex* psScreen, ERasterBlend eBlend, bool bMirrored, SRasterInstanceLight* psLight)
{
	CArrayRasterTriangle*	pasTriangles;
	CArrayRasterTextureRun*	pasRuns;
	SRasterTextureRun*		psRun;

	pasTriangles = RasterBlendTriangles(pcMesh, eBlend);
	pasRuns = RasterBlendRuns(pcMesh, eBlend);
	psDest->psTriangles = pasTriangles->GetData();
	psDest->uiNumTriangles = pasTriangles->NumElements();
	psDest->psScreen = psScreen;
	psDest->uiBacks = 0;
	psDest->pcTexture = NULL;
	psDest->psUVs = RasterMeshUVs(pcMesh);
	psDest->iSecond = bMirrored ? 2 : 1;
	psDest->iThird = bMirrored ? 1 : 2;
	psDest->eBlend = eBlend;
	psDest->bVirtual = pcMesh->mbVirtual && (mpcVirtual != NULL) && (psDest->psUVs != NULL);
	psDest->bBump = psDest->bVirtual && (psLight != NULL);
	if (psDest->bBump)
	{
		psDest->sBump.Init(NULL, psLight, psScreen);
	}
	if (pasRuns->NumElements() == 0)
	{
		return;
	}

	psRun = pasRuns->Get(uiRun);
	psDest->psTriangles += psRun->uiFirst;
	psDest->uiNumTriangles = psRun->uiNumTriangles;
	psDest->uiBacks = (psRun->iTwoSided != 0) ? pcMesh->masVertices.NumElements() : 0;
	if (!psDest->bVirtual)
	{
		psDest->pcTexture = RasterRunTexture(pcMesh, psRun, psDest->psUVs);
		psDest->bBump = (psDest->pcTexture != NULL) && RasterRunBump(&psDest->sBump, pcMesh, psRun, psLight, psScreen);
	}
	if (psDest->bBump)
	{
		//The backs are uiBacks after the fronts on the screen.
		psDest->sBackBump = psDest->sBump;
		psDest->sBackBump.psScreen += psDest->uiBacks;
		psDest->sBackBump.bBack = true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A mesh's triangles of a blend, a run at a time: drawn, or given room for
// their drawables, added to the list jobs.
//
//////////////////////////////////////////////////////////////////////////
void CRasteriser::DrawMesh(CRasterMesh* pcMesh, SRasterScreenVertex* psScreen, CRasterTarget* pcTarget, ERasterBlend eBlend, bool bMirrored, SRasterInstanceLight* psLight, SRasterDrawable** ppsDrawables)
{
	SRasterDrawRun	sRun;
	size			i;

	for (i = 0; i < NumDrawRuns(pcMesh, eBlend); i++)
	{
		InitDrawRun(&sRun, pcMesh, i, psScreen, eBlend, bMirrored, psLight);
		if (ppsDrawables != NULL)
		{
			AddListJobs(&sRun, pcTarget, ppsDrawables);
		}
		else
		{
			DrawTriangles(&sRun, pcTarget);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An instance's triangles of a blend, as DrawMesh draws its mesh's: none if
// it hasn't its faces drawn.
//
//////////////////////////////////////////////////////////////////////////
void CRasteriser::DrawInstance(SRasterInstance* psInstance, size uiInstance, SRasterScreenVertex* psScreen, CRasterTarget* pcTarget, ERasterBlend eBlend, SRasterDrawable** ppsDrawables)
{
	if (psInstance->bFaces)
	{
		DrawMesh(psInstance->pcMesh, psScreen, pcTarget, eBlend, psInstance->bMirrored, InstanceLight(uiInstance), ppsDrawables);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A run's triangles, so many a job.
//
//////////////////////////////////////////////////////////////////////////
void CRasteriser::AddListJobs(SRasterDrawRun* psRun, CRasterTarget* pcTarget, SRasterDrawable** ppsDrawables)
{
	SRasterListJob*	psJob;
	size			uiFirst;
	size			uiLeft;

	for (uiFirst = 0; uiFirst < psRun->uiNumTriangles; uiFirst += RASTER_JOB_TRIANGLES)
	{
		uiLeft = psRun->uiNumTriangles - uiFirst;
		psJob = masListJobs.Add();
		psJob->pcRasteriser = this;
		psJob->pcTarget = pcTarget;
		psJob->sRun = *psRun;
		psJob->sRun.psTriangles = psRun->psTriangles + uiFirst;
		psJob->sRun.uiNumTriangles = (uiLeft < RASTER_JOB_TRIANGLES) ? uiLeft : RASTER_JOB_TRIANGLES;
		psJob->psDrawables = *ppsDrawables;
		psJob->uiNumDrawables = 0;
		psJob->iTop = 0x7FFFFFFF;
		psJob->iBottom = -0x7FFFFFFF;
		*ppsDrawables += psJob->sRun.uiNumTriangles;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// False if there isn't the memory.  masScreen's size says whether to grow
// them, so it's grown last, once those parallel to it are.
//
//////////////////////////////////////////////////////////////////////////
bool CRasteriser::GrowScreen(size uiNumVertices)
{
	if (masScreen.NumElements() >= uiNumVertices)
	{
		return true;
	}
	return RasterResize(&masPointShades, uiNumVertices) && RasterResize(&masMoved, uiNumVertices) && RasterResize(&masView, uiNumVertices) && RasterResize(&masScreen, uiNumVertices);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an instance's axis is exactly one of the mesh's or its opposite,
// and so nothing to multiply or round, and which.
//
//////////////////////////////////////////////////////////////////////////
static bool RasterQuarterTurn(SInt32Vec3* psAxis, int32* piFrom, int32* piSign)
{
	int32	iOne;

	iOne = 1 << RASTER_AXIS_BITS;
	if (((psAxis->x == iOne) || (psAxis->x == -iOne)) && (psAxis->y == 0) && (psAxis->z == 0))
	{
		*piFrom = 0;
		*piSign = (psAxis->x > 0) ? 1 : -1;
		return true;
	}
	if ((psAxis->x == 0) && ((psAxis->y == iOne) || (psAxis->y == -iOne)) && (psAxis->z == 0))
	{
		*piFrom = 1;
		*piSign = (psAxis->y > 0) ? 1 : -1;
		return true;
	}
	if ((psAxis->x == 0) && (psAxis->y == 0) && ((psAxis->z == iOne) || (psAxis->z == -iOne)))
	{
		*piFrom = 2;
		*piSign = (psAxis->z > 0) ? 1 : -1;
		return true;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Some of an instance's vertices on the screen, from psScreen, which is where
// its first vertex goes.  Turning the lights far away back into the mesh's
// space by the light axes, once, is the same as turning every normal out of
// it.  A board's vertices often have the normal of the one before, and so its
// shade from them.  A point light is worked out at each vertex, from the
// normal turned out by the light axes.  An unlit instance's vertices, and
// its mesh's from muiFirstUnlit, are shaded the most.  A two sided mesh's
// are written again after its last, lit by the opposite of their normals.
//
//////////////////////////////////////////////////////////////////////////
void CRasteriser::ProjectInstance(SRasterInstance* psInstance, CRasterCamera* pcCamera, uint64 uiPointLights, SRasterScreenVertex* psScreen, size uiFirst, size uiNumVertices, SRasterInstanceLight* psLight)
{
	size					i;
	size					j;
	SRasterVertex*			psVertex;
	SInt64Vec3				sAxes[3];
	SInt64Vec3				sLightAxes[3];
	SInt64Vec3				sPosition;
	SInt64Vec3				sNormal;
	SInt64Vec3				sTurnedNormal;
	SInt64Vec3				asTowards[RASTER_MAX_DIRECTIONAL_LIGHTS];
	SInt32Vec3				sMoved;
	int64					iDot;
	int32					aiFrom[3];
	int32					aiSign[3];
	int32*					piPosition;
	SRasterShade			sFarShade;
	SRasterShade			sBackShade;  //As sFarShade, of the opposite normal.
	SRasterShade			sShade;
	SRasterShade			sPoint;
	size					uiBacks;
	int32					iLastX;
	int32					iLastY;
	int32					iLastZ;
	bool					bQuarterTurns;

	bQuarterTurns = RasterQuarterTurn(&psInstance->asAxes[0], &aiFrom[0], &aiSign[0]) &&
					RasterQuarterTurn(&psInstance->asAxes[1], &aiFrom[1], &aiSign[1]) &&
					RasterQuarterTurn(&psInstance->asAxes[2], &aiFrom[2], &aiSign[2]);

	//No normal's parts are this.
	iLastX = 0x7FFFFFFF;
	iLastY = 0;
	iLastZ = 0;
	sFarShade.Init(0);
	sBackShade.Init(0);
	uiBacks = psInstance->pcMesh->IsTwoSided() ? psInstance->pcMesh->masVertices.NumElements() : 0;

	for (i = 0; i < 3; i++)
	{
		sAxes[i].Init(psInstance->asAxes[i].x, psInstance->asAxes[i].y, psInstance->asAxes[i].z);
		sLightAxes[i].Init(psInstance->asLightAxes[i].x, psInstance->asLightAxes[i].y, psInstance->asLightAxes[i].z);
	}
	for (j = 0; j < muiNumTowards; j++)
	{
		asTowards[j].Init((sLightAxes[0].x * masTowards[j].x.miRaw + sLightAxes[1].x * masTowards[j].y.miRaw + sLightAxes[2].x * masTowards[j].z.miRaw) >> RASTER_AXIS_BITS,
						  (sLightAxes[0].y * masTowards[j].x.miRaw + sLightAxes[1].y * masTowards[j].y.miRaw + sLightAxes[2].y * masTowards[j].z.miRaw) >> RASTER_AXIS_BITS,
						  (sLightAxes[0].z * masTowards[j].x.miRaw + sLightAxes[1].z * masTowards[j].y.miRaw + sLightAxes[2].z * masTowards[j].z.miRaw) >> RASTER_AXIS_BITS);
	}

	psVertex = psInstance->GetVertices();
	for (i = uiFirst; i < uiFirst + uiNumVertices; i++)
	{
		if (bQuarterTurns)
		{
			piPosition = &psVertex[i].sPosition.x;
			sMoved.Init(aiSign[0] * piPosition[aiFrom[0]] + psInstance->sOffset.x,
						aiSign[1] * piPosition[aiFrom[1]] + psInstance->sOffset.y,
						aiSign[2] * piPosition[aiFrom[2]] + psInstance->sOffset.z);
		}
		else
		{
			sPosition.Init(psVertex[i].sPosition.x, psVertex[i].sPosition.y, psVertex[i].sPosition.z);
			sMoved.Init((int32)(Int64Vec3Dot(&sPosition, &sAxes[0]) >> RASTER_AXIS_BITS) + psInstance->sOffset.x,
						(int32)(Int64Vec3Dot(&sPosition, &sAxes[1]) >> RASTER_AXIS_BITS) + psInstance->sOffset.y,
						(int32)(Int64Vec3Dot(&sPosition, &sAxes[2]) >> RASTER_AXIS_BITS) + psInstance->sOffset.z);
		}
		pcCamera->Project(&psScreen[i], &sMoved);
		if (psLight && psLight->psMoved)
		{
			psLight->psMoved[i] = sMoved;
		}
		if (psInstance->bUnlit || (i >= psInstance->pcMesh->muiFirstUnlit))
		{
			psScreen[i].aiShade[0] = RASTER_MAX_SHADE;
			psScreen[i].aiShade[1] = RASTER_MAX_SHADE;
			psScreen[i].aiShade[2] = RASTER_MAX_SHADE;
			if (uiBacks != 0)
			{
				psScreen[i + uiBacks] = psScreen[i];
			}
			continue;
		}

		if ((psVertex[i].sNormal.x.miRaw != iLastX) || (psVertex[i].sNormal.y.miRaw != iLastY) || (psVertex[i].sNormal.z.miRaw != iLastZ))
		{
			iLastX = psVertex[i].sNormal.x.miRaw;
			iLastY = psVertex[i].sNormal.y.miRaw;
			iLastZ = psVertex[i].sNormal.z.miRaw;
			sNormal.Init(iLastX, iLastY, iLastZ);
			sFarShade = mcLights.msAmbient;
			sBackShade = mcLights.msAmbient;
			for (j = 0; j < muiNumTowards; j++)
			{
				iDot = Int64Vec3Dot(&sNormal, &asTowards[j]);
				if (iDot >= 0)
				{
					RasterAddFacing(&sFarShade, iDot, &mcLights.masDirectional.Get(j)->sAmount, SRasterUnit::Bits * 2, mbGreyLights);
				}
				else if (uiBacks != 0)
				{
					RasterAddFacing(&sBackShade, -iDot, &mcLights.masDirectional.Get(j)->sAmount, SRasterUnit::Bits * 2, mbGreyLights);
				}
			}
		}
		if ((uiPointLights == 0) && (psLight == NULL))
		{
			//Most vertices: what's far away is all their light.
			if (mbGreyLights)
			{
				psScreen[i].aiShade[0] = RasterClampShade(sFarShade.r);
			}
			else
			{
				RasterSetShade(&psScreen[i], &sFarShade);
			}
			if (uiBacks != 0)
			{
				psScreen[i + uiBacks] = psScreen[i];
				RasterSetShade(&psScreen[i + uiBacks], &sBackShade);
			}
			continue;
		}

		sPoint.Init(0);
		if (uiPointLights != 0)
		{
			sTurnedNormal.Init(Int64Vec3Dot(&sNormal, &sLightAxes[0]) >> RASTER_AXIS_BITS, Int64Vec3Dot(&sNormal, &sLightAxes[1]) >> RASTER_AXIS_BITS, Int64Vec3Dot(&sNormal, &sLightAxes[2]) >> RASTER_AXIS_BITS);
			ShadePointLights(uiPointLights, &sTurnedNormal, &sMoved, &sPoint);
		}
		if (mbGreyLights)
		{
			psScreen[i].aiShade[0] = RasterClampShade(sFarShade.r + sPoint.r);
		}
		else
		{
			sShade.Init(sFarShade.r + sPoint.r, sFarShade.g + sPoint.g, sFarShade.b + sPoint.b);
			RasterSetShade(&psScreen[i], &sShade);
		}
		if (psLight)
		{
			psLight->psPointShades[i] = sPoint;
		}
		if (uiBacks == 0)
		{
			continue;
		}

		sPoint.Init(0);
		if (uiPointLights != 0)
		{
			sTurnedNormal.Init(-sTurnedNormal.x, -sTurnedNormal.y, -sTurnedNormal.z);
			ShadePointLights(uiPointLights, &sTurnedNormal, &sMoved, &sPoint);
		}
		psScreen[i + uiBacks] = psScreen[i];
		sShade.Init(sBackShade.r + sPoint.r, sBackShade.g + sPoint.g, sBackShade.b + sPoint.b);
		RasterSetShade(&psScreen[i + uiBacks], &sShade);
		if (psLight)
		{
			psLight->psBackPointShades[i] = sPoint;
		}
	}
}


static FORCE_INLINE bool RasterMayDraw(CRasterTarget* pcTarget, SRasterScreenVertex* psA, SRasterScreenVertex* psB, SRasterScreenVertex* psC, bool bCullBackFaces, int32* piTop, int32* piBottom);
static SRasterEdge RasterEdge(SRasterSubpixelVec2* psFrom, SRasterSubpixelVec2* psTo, SRasterSubpixel sX, SRasterSubpixel sY);


//////////////////////////////////////////////////////////////////////////
//
// Whether a triangle, all of it in front of the near plane, is seen from
// behind: with y down a front's area is negative.
//
//////////////////////////////////////////////////////////////////////////
static FORCE_INLINE bool RasterFacesAway(SRasterScreenVertex* psA, SRasterScreenVertex* psB, SRasterScreenVertex* psC)
{
	return RasterEdge(&psA->sPosition, &psB->sPosition, psC->sPosition.x, psC->sPosition.y).miRaw > 0;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a triangle has a corner behind the near plane, and so is drawn
// cut, if any of it is in front.
//
//////////////////////////////////////////////////////////////////////////
static FORCE_INLINE bool RasterCrossesNear(SRasterScreenVertex* psA, SRasterScreenVertex* psB, SRasterScreenVertex* psC)
{
	return (psA->iDepth == 0) || (psB->iDepth == 0) || (psC->iDepth == 0);
}


//////////////////////////////////////////////////////////////////////////
//
// A triangle's corners in the order it's drawn.
//
//////////////////////////////////////////////////////////////////////////
FORCE_INLINE void SRasterDrawRun::Corners(SRasterTriangle* psTriangle, int32* aiIndex) const
{
	aiIndex[0] = psTriangle->aiVertex[0];
	aiIndex[1] = psTriangle->aiVertex[iSecond];
	aiIndex[2] = psTriangle->aiVertex[iThird];
}


//////////////////////////////////////////////////////////////////////////
//
// The corners the other way round, as a back's are.
//
//////////////////////////////////////////////////////////////////////////
static FORCE_INLINE void RasterTurnCorners(int32* aiIndex)
{
	int32	iSwap;

	iSwap = aiIndex[1];
	aiIndex[1] = aiIndex[2];
	aiIndex[2] = iSwap;
}


//////////////////////////////////////////////////////////////////////////
//
// A triangle's corners in the order it's drawn, and which vertices of the
// screen they're of: its run's, or for a two sided one seen from behind
// their backs, the other way round.  One with a corner behind the near
// plane is its front, and ClipFace turns it.
//
//////////////////////////////////////////////////////////////////////////
FORCE_INLINE SRasterScreenVertex* SRasterDrawRun::Face(SRasterTriangle* psTriangle, int32* aiIndex) const
{
	SRasterScreenVertex*	psA;
	SRasterScreenVertex*	psB;
	SRasterScreenVertex*	psC;

	Corners(psTriangle, aiIndex);
	if (uiBacks == 0)
	{
		return psScreen;
	}
	psA = &psScreen[aiIndex[0]];
	psB = &psScreen[aiIndex[1]];
	psC = &psScreen[aiIndex[2]];
	if (RasterCrossesNear(psA, psB, psC) || !RasterFacesAway(psA, psB, psC))
	{
		return psScreen;
	}
	RasterTurnCorners(aiIndex);
	return psScreen + uiBacks;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a box (an instance's mesh's bounds, moved by its axes and offset,
// or a mesh's where it is for NULL) reaches nearer a perspective camera's
// eye than its near plane, so that some triangle may cross it.  Checked
// once an instance, at its corners, so a frame with nothing near the eye
// does nothing more for each vertex.
//
//////////////////////////////////////////////////////////////////////////
bool CRasteriser::ReachesNear(SRasterInstance* psInstance, SInt32Vec3* psMin, SInt32Vec3* psMax, CRasterCamera* pcCamera)
{
	SRasterViewVertex	sView;
	SInt64Vec3			asAxes[3];
	SInt64Vec3			sCorner;
	SInt32Vec3			sMoved;
	int					i;
	int					k;

	if (!mbPerspective)
	{
		return false;
	}
	if (psInstance)
	{
		for (k = 0; k < 3; k++)
		{
			asAxes[k].Init(psInstance->asAxes[k].x, psInstance->asAxes[k].y, psInstance->asAxes[k].z);
		}
	}
	for (i = 0; i < 8; i++)
	{
		sCorner.Init((i & 1) ? psMax->x : psMin->x, (i & 2) ? psMax->y : psMin->y, (i & 4) ? psMax->z : psMin->z);
		if (psInstance)
		{
			sMoved.Init((int32)(Int64Vec3Dot(&sCorner, &asAxes[0]) >> RASTER_AXIS_BITS) + psInstance->sOffset.x,
						(int32)(Int64Vec3Dot(&sCorner, &asAxes[1]) >> RASTER_AXIS_BITS) + psInstance->sOffset.y,
						(int32)(Int64Vec3Dot(&sCorner, &asAxes[2]) >> RASTER_AXIS_BITS) + psInstance->sOffset.z);
		}
		else
		{
			sMoved.Init((int32)sCorner.x, (int32)sCorner.y, (int32)sCorner.z);
		}
		pcCamera->ToView(&sView, &sMoved);
		if (sView.iDistance < pcCamera->GetNearDistance())
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// An instance's vertices in the eye's space, moved as ProjectInstance moves
// them.  Only an instance with a vertex behind the near plane needs them.
//
//////////////////////////////////////////////////////////////////////////
void CRasteriser::ViewInstance(SRasterInstance* psInstance, CRasterCamera* pcCamera, SRasterViewVertex* psView)
{
	SRasterVertex*	psVertex;
	SInt64Vec3		asAxes[3];
	SInt64Vec3		sPosition;
	SInt32Vec3		sMoved;
	size			uiNumVertices;
	size			i;
	int				k;

	for (k = 0; k < 3; k++)
	{
		asAxes[k].Init(psInstance->asAxes[k].x, psInstance->asAxes[k].y, psInstance->asAxes[k].z);
	}
	psVertex = psInstance->GetVertices();
	uiNumVertices = psInstance->pcMesh->masVertices.NumElements();
	for (i = 0; i < uiNumVertices; i++)
	{
		sPosition.Init(psVertex[i].sPosition.x, psVertex[i].sPosition.y, psVertex[i].sPosition.z);
		sMoved.Init((int32)(Int64Vec3Dot(&sPosition, &asAxes[0]) >> RASTER_AXIS_BITS) + psInstance->sOffset.x,
					(int32)(Int64Vec3Dot(&sPosition, &asAxes[1]) >> RASTER_AXIS_BITS) + psInstance->sOffset.y,
					(int32)(Int64Vec3Dot(&sPosition, &asAxes[2]) >> RASTER_AXIS_BITS) + psInstance->sOffset.z);
		pcCamera->ToView(&psView[i], &sMoved);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The triangle of the vertices aiIndex (in the order it's drawn) cut by
// the near plane (Sutherland and Hodgman's, for one plane): each corner in
// front of it as it is, and where an edge crosses it, on the plane, its
// place, depth and shades from its ends by how far along it is.  False if
// none of it is in front.
//
//////////////////////////////////////////////////////////////////////////
bool CRasteriser::ClipNear(SRasterClipped* psDest, SRasterScreenVertex* psScreen, SRasterViewVertex* psView, int32* aiIndex)
{
	SRasterClipVertex*	psOut;
	SRasterViewVertex*	psFrom;
	SRasterViewVertex*	psTo;
	SRasterViewVertex	sCut;
	SRasterScreenVertex*	psFromScreen;
	SRasterScreenVertex*	psToScreen;
	int64				iNear;
	int64				iAlong;
	bool				abInFront[3];
	int					k;
	int					l;
	int					c;

	iNear = mpcCamera->GetNearDistance();
	for (k = 0; k < 3; k++)
	{
		abInFront[k] = psView[aiIndex[k]].iDistance >= iNear;
	}
	psDest->iNumVertices = 0;
	for (k = 0; k < 3; k++)
	{
		l = (k + 1) % 3;
		psFromScreen = &psScreen[aiIndex[k]];
		if (abInFront[k])
		{
			psOut = &psDest->asVertices[psDest->iNumVertices++];
			psOut->sScreen = *psFromScreen;
			psOut->aiWeight[0] = 0;
			psOut->aiWeight[1] = 0;
			psOut->aiWeight[2] = 0;
			psOut->aiWeight[k] = RASTER_CLIP_ONE;
		}
		if (abInFront[k] != abInFront[l])
		{
			psFrom = &psView[aiIndex[k]];
			psTo = &psView[aiIndex[l]];
			psToScreen = &psScreen[aiIndex[l]];
			iAlong = ((iNear - psFrom->iDistance) * RASTER_CLIP_ONE) / (psTo->iDistance - psFrom->iDistance);
			iAlong = (iAlong < 0) ? 0 : ((iAlong > RASTER_CLIP_ONE) ? RASTER_CLIP_ONE : iAlong);
			sCut.iX = psFrom->iX + (((psTo->iX - psFrom->iX) * iAlong) / RASTER_CLIP_ONE);
			sCut.iY = psFrom->iY + (((psTo->iY - psFrom->iY) * iAlong) / RASTER_CLIP_ONE);
			sCut.iDistance = iNear;

			psOut = &psDest->asVertices[psDest->iNumVertices++];
			mpcCamera->FromView(&psOut->sScreen, &sCut);
			for (c = 0; c < 3; c++)
			{
				psOut->sScreen.aiShade[c] = (int32)((((int64)psFromScreen->aiShade[c] * (RASTER_CLIP_ONE - iAlong)) + ((int64)psToScreen->aiShade[c] * iAlong)) / RASTER_CLIP_ONE);
			}
			psOut->aiWeight[0] = 0;
			psOut->aiWeight[1] = 0;
			psOut->aiWeight[2] = 0;
			psOut->aiWeight[k] = RASTER_CLIP_ONE - (int32)iAlong;
			psOut->aiWeight[l] = (int32)iAlong;
		}
	}
	return psDest->iNumVertices >= 3;
}


//////////////////////////////////////////////////////////////////////////
//
// A triangle crossing the near plane, cut (ClipNear), and its corners.  If
// it's two sided and seen from behind, which only what it's cut into can
// say, *pbBack is true and it's its back, the other way round.  False if
// none of it is in front.
//
//////////////////////////////////////////////////////////////////////////
bool CRasteriser::ClipFace(SRasterClipped* psDest, SRasterDrawRun* psRun, SRasterTriangle* psTriangle, int32* aiIndex, bool* pbBack)
{
	SRasterViewVertex*	psView;
	int32				i;

	psRun->Corners(psTriangle, aiIndex);
	*pbBack = false;
	psView = masView.GetData() + (psRun->psScreen - masScreen.GetData());
	if (!mbPerspective || !ClipNear(psDest, psRun->psScreen, psView, aiIndex))
	{
		return false;
	}
	for (i = 1; (psRun->uiBacks != 0) && (i + 1 < psDest->iNumVertices); i++)
	{
		if (RasterFacesAway(&psDest->asVertices[0].sScreen, &psDest->asVertices[i].sScreen, &psDest->asVertices[i + 1].sScreen))
		{
			RasterTurnCorners(aiIndex);
			*pbBack = true;
			return ClipNear(psDest, psRun->psScreen + psRun->uiBacks, psView, aiIndex);
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The rows a triangle crossing the near plane may draw on, cut: those of
// the triangles it's cut into.  False if none may draw.
//
//////////////////////////////////////////////////////////////////////////
bool CRasteriser::ClippedRows(CRasterTarget* pcTarget, SRasterDrawRun* psRun, SRasterTriangle* psTriangle, int32* piTop, int32* piBottom)
{
	SRasterClipped	sClipped;
	int32			aiIndex[3];
	int32			iTop;
	int32			iBottom;
	int32			i;
	bool			bAny;
	bool			bBack;

	if (!ClipFace(&sClipped, psRun, psTriangle, aiIndex, &bBack))
	{
		return false;
	}
	bAny = false;
	for (i = 1; i + 1 < sClipped.iNumVertices; i++)
	{
		if (RasterMayDraw(pcTarget, &sClipped.asVertices[0].sScreen, &sClipped.asVertices[i].sScreen, &sClipped.asVertices[i + 1].sScreen, mbCullBackFaces, &iTop, &iBottom))
		{
			*piTop = (!bAny || (iTop < *piTop)) ? iTop : *piTop;
			*piBottom = (!bAny || (iBottom > *piBottom)) ? iBottom : *piBottom;
			bAny = true;
		}
	}
	return bAny;
}


//////////////////////////////////////////////////////////////////////////
//
// A corner a triangle's cut at's unit vector: its corners' by their
// weights.
//
//////////////////////////////////////////////////////////////////////////
static void RasterClipUnitVec3(SRasterUnitVec3* psOut, SRasterUnitVec3* ps0, SRasterUnitVec3* ps1, SRasterUnitVec3* ps2, SRasterClipVertex* psClip)
{
	psOut->x.miRaw = (int16)(((int64)ps0->x.miRaw * psClip->aiWeight[0] + (int64)ps1->x.miRaw * psClip->aiWeight[1] + (int64)ps2->x.miRaw * psClip->aiWeight[2]) / RASTER_CLIP_ONE);
	psOut->y.miRaw = (int16)(((int64)ps0->y.miRaw * psClip->aiWeight[0] + (int64)ps1->y.miRaw * psClip->aiWeight[1] + (int64)ps2->y.miRaw * psClip->aiWeight[2]) / RASTER_CLIP_ONE);
	psOut->z.miRaw = (int16)(((int64)ps0->z.miRaw * psClip->aiWeight[0] + (int64)ps1->z.miRaw * psClip->aiWeight[1] + (int64)ps2->z.miRaw * psClip->aiWeight[2]) / RASTER_CLIP_ONE);
}


//////////////////////////////////////////////////////////////////////////
//
// A triangle crossing the near plane, cut, drawn as the one or two
// triangles it's cut into, between rows iTop and iBottom.  What the
// corners it's cut at have (UVs, and a bump's point shades, places,
// rotations and tangent spaces) is its corners' by their weights, kept
// here for the pieces.
//
//////////////////////////////////////////////////////////////////////////
void CRasteriser::DrawClipped(CRasterTarget* pcTarget, SRasterDrawRun* psRun, SRasterTriangle* psTriangle, uint32* puiWanted, int32 iTop, int32 iBottom)
{
	SRasterClipped			sClipped;
	SRasterScreenVertex		asScreen[4];
	SInt32Vec2				asUVs[4];
	SRasterShade			asPointShades[4];
	SInt32Vec3				asMoved[4];
	SRasterRotation			asRotations[4];
	SRasterVertex			asVertices[4];
	SRasterTangent			asTangents[4];
	SRasterInstanceLight	sLight;
	SRasterBump				sBump;
	SRasterBump*			psBump;
	SRasterInstanceLight*	psLight;
	SRasterClipVertex*		psClip;
	SRasterShade*			psPointShades;
	int32					aiIndex[3];
	int64					aiSum[9];
	int32					i;
	int						k;
	int						r;
	bool					bTextured;
	bool					bBack;

	if (!ClipFace(&sClipped, psRun, psTriangle, aiIndex, &bBack))
	{
		return;
	}
	psBump = psRun->Bump(bBack);
	bTextured = psRun->IsTextured();
	psLight = (psBump != NULL) ? psBump->psLight : NULL;
	psPointShades = NULL;
	if (psLight)
	{
		psPointShades = bBack ? psLight->psBackPointShades : psLight->psPointShades;
		sLight = *psLight;
		sLight.psPointShades = asPointShades;
		sLight.psBackPointShades = asPointShades;
		sLight.psMoved = (psLight->psMoved != NULL) ? asMoved : NULL;
		sLight.psRotations = (psLight->psRotations != NULL) ? asRotations : NULL;
		sBump.pcBump = psBump->pcBump;
		sBump.psLight = &sLight;
		sBump.psScreen = asScreen;
		sBump.psVertices = (psBump->psTangents != NULL) ? asVertices : NULL;
		sBump.psTangents = (psBump->psTangents != NULL) ? asTangents : NULL;
		sBump.bBack = bBack;
	}

	for (i = 0; i < sClipped.iNumVertices; i++)
	{
		psClip = &sClipped.asVertices[i];
		asScreen[i] = psClip->sScreen;
		if (bTextured)
		{
			aiSum[0] = 0;
			aiSum[1] = 0;
			for (k = 0; k < 3; k++)
			{
				aiSum[0] += (int64)psRun->psUVs[aiIndex[k]].x * psClip->aiWeight[k];
				aiSum[1] += (int64)psRun->psUVs[aiIndex[k]].y * psClip->aiWeight[k];
			}
			asUVs[i].Init((int32)(aiSum[0] / RASTER_CLIP_ONE), (int32)(aiSum[1] / RASTER_CLIP_ONE));
		}
		if (psLight)
		{
			//The light's arrays are indexed from the instance's first vertex, as psBump's psScreen is.
			aiSum[0] = 0;
			aiSum[1] = 0;
			aiSum[2] = 0;
			for (k = 0; k < 3; k++)
			{
				aiSum[0] += (int64)psPointShades[aiIndex[k]].r * psClip->aiWeight[k];
				aiSum[1] += (int64)psPointShades[aiIndex[k]].g * psClip->aiWeight[k];
				aiSum[2] += (int64)psPointShades[aiIndex[k]].b * psClip->aiWeight[k];
			}
			asPointShades[i].Init((int32)(aiSum[0] / RASTER_CLIP_ONE), (int32)(aiSum[1] / RASTER_CLIP_ONE), (int32)(aiSum[2] / RASTER_CLIP_ONE));
			if (psLight->psMoved)
			{
				aiSum[0] = 0;
				aiSum[1] = 0;
				aiSum[2] = 0;
				for (k = 0; k < 3; k++)
				{
					aiSum[0] += (int64)psLight->psMoved[aiIndex[k]].x * psClip->aiWeight[k];
					aiSum[1] += (int64)psLight->psMoved[aiIndex[k]].y * psClip->aiWeight[k];
					aiSum[2] += (int64)psLight->psMoved[aiIndex[k]].z * psClip->aiWeight[k];
				}
				asMoved[i].Init((int32)(aiSum[0] / RASTER_CLIP_ONE), (int32)(aiSum[1] / RASTER_CLIP_ONE), (int32)(aiSum[2] / RASTER_CLIP_ONE));
			}
			if (psLight->psRotations)
			{
				for (r = 0; r < 9; r++)
				{
					aiSum[r] = 0;
				}
				for (k = 0; k < 3; k++)
				{
					for (r = 0; r < 3; r++)
					{
						aiSum[(r * 3)] += (int64)psLight->psRotations[aiIndex[k]].asRows[r].x * psClip->aiWeight[k];
						aiSum[(r * 3) + 1] += (int64)psLight->psRotations[aiIndex[k]].asRows[r].y * psClip->aiWeight[k];
						aiSum[(r * 3) + 2] += (int64)psLight->psRotations[aiIndex[k]].asRows[r].z * psClip->aiWeight[k];
					}
				}
				for (r = 0; r < 3; r++)
				{
					asRotations[i].asRows[r].Init((int32)(aiSum[r * 3] / RASTER_CLIP_ONE), (int32)(aiSum[(r * 3) + 1] / RASTER_CLIP_ONE), (int32)(aiSum[(r * 3) + 2] / RASTER_CLIP_ONE));
				}
			}
			if (psBump->psTangents)
			{
				RasterClipUnitVec3(&asVertices[i].sNormal, &psBump->psVertices[aiIndex[0]].sNormal, &psBump->psVertices[aiIndex[1]].sNormal, &psBump->psVertices[aiIndex[2]].sNormal, psClip);
				RasterClipUnitVec3(&asTangents[i].sTangent, &psBump->psTangents[aiIndex[0]].sTangent, &psBump->psTangents[aiIndex[1]].sTangent, &psBump->psTangents[aiIndex[2]].sTangent, psClip);
				RasterClipUnitVec3(&asTangents[i].sDown, &psBump->psTangents[aiIndex[0]].sDown, &psBump->psTangents[aiIndex[1]].sDown, &psBump->psTangents[aiIndex[2]].sDown, psClip);
			}
		}
	}

	for (i = 1; i + 1 < sClipped.iNumVertices; i++)
	{
		if (bTextured)
		{
			DrawTexturedTriangleRows(pcTarget, &asScreen[0], &asScreen[i], &asScreen[i + 1], &asUVs[0], &asUVs[i], &asUVs[i + 1], psTriangle->uiColour, psRun->pcTexture, psRun->eBlend, psLight ? &sBump : NULL, puiWanted, iTop, iBottom);
		}
		else
		{
			DrawTriangleRows(pcTarget, &asScreen[0], &asScreen[i], &asScreen[i + 1], psTriangle->uiColour, psRun->eBlend, iTop, iBottom);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SRasterSubpixel Min3(SRasterSubpixel a, SRasterSubpixel b, SRasterSubpixel c)
{
	SRasterSubpixel	s;

	s = (a < b) ? a : b;
	return (s < c) ? s : c;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SRasterSubpixel Max3(SRasterSubpixel a, SRasterSubpixel b, SRasterSubpixel c)
{
	SRasterSubpixel	s;

	s = (a > b) ? a : b;
	return (s > c) ? s : c;
}


//////////////////////////////////////////////////////////////////////////
//
// Positive inside a triangle with a positive area.  Edges that are a top or a left edge own the pixels exactly on them;
// the rest are moved inwards by the smallest amount.
//
//////////////////////////////////////////////////////////////////////////
static SRasterEdge RasterEdgeBias(SRasterSubpixelVec2* psFrom, SRasterSubpixelVec2* psTo)
{
	SRasterSubpixel	sDeltaX;
	SRasterSubpixel	sDeltaY;

	sDeltaX = psTo->x - psFrom->x;
	sDeltaY = psTo->y - psFrom->y;
	return SRasterEdge::FromRaw(((sDeltaY.miRaw < 0) || ((sDeltaY.miRaw == 0) && (sDeltaX.miRaw > 0))) ? 0 : -1);
}


struct SRasterEdges
{
	SRasterEdge	sBias0;
	SRasterEdge	sBias1;
	SRasterEdge	sBias2;
	SRasterEdge	sRow0;
	SRasterEdge	sRow1;
	SRasterEdge	sRow2;
	SRasterEdge	sStepX0;
	SRasterEdge	sStepX1;
	SRasterEdge	sStepX2;
	SRasterEdge	sStepY0;
	SRasterEdge	sStepY1;
	SRasterEdge	sStepY2;
};


//////////////////////////////////////////////////////////////////////////
//
// The three edges of a triangle of positive area, at the centre of the pixel at iMinX and iMinY: each edge's bias
// (RasterEdgeBias), its value there with the bias, and what a pixel along and a row down add to that.  Inlined, so that
// the loops over the rows keep the edges in registers.
//
//////////////////////////////////////////////////////////////////////////
static FORCE_INLINE void RasterEdgesInit(SRasterEdges* psEdges, SRasterScreenVertex* psA, SRasterScreenVertex* psB, SRasterScreenVertex* psC, int32 iMinX, int32 iMinY)
{
	SRasterSubpixel		sSampleX;
	SRasterSubpixel		sSampleY;
	SRasterSubpixel		sOnePixel;

	//A pixel's sample is at its centre.
	sOnePixel = SRasterSubpixel::FromInt(1);
	sSampleX = SRasterSubpixel::FromInt(iMinX) + SRasterSubpixel::FromRaw(8);
	sSampleY = SRasterSubpixel::FromInt(iMinY) + SRasterSubpixel::FromRaw(8);

	psEdges->sBias0 = RasterEdgeBias(&psB->sPosition, &psC->sPosition);
	psEdges->sBias1 = RasterEdgeBias(&psC->sPosition, &psA->sPosition);
	psEdges->sBias2 = RasterEdgeBias(&psA->sPosition, &psB->sPosition);

	psEdges->sRow0 = RasterEdge(&psB->sPosition, &psC->sPosition, sSampleX, sSampleY) + psEdges->sBias0;
	psEdges->sRow1 = RasterEdge(&psC->sPosition, &psA->sPosition, sSampleX, sSampleY) + psEdges->sBias1;
	psEdges->sRow2 = RasterEdge(&psA->sPosition, &psB->sPosition, sSampleX, sSampleY) + psEdges->sBias2;

	psEdges->sStepX0 = (psB->sPosition.y - psC->sPosition.y) * sOnePixel;
	psEdges->sStepX1 = (psC->sPosition.y - psA->sPosition.y) * sOnePixel;
	psEdges->sStepX2 = (psA->sPosition.y - psB->sPosition.y) * sOnePixel;
	psEdges->sStepY0 = (psC->sPosition.x - psB->sPosition.x) * sOnePixel;
	psEdges->sStepY1 = (psA->sPosition.x - psC->sPosition.x) * sOnePixel;
	psEdges->sStepY2 = (psB->sPosition.x - psA->sPosition.x) * sOnePixel;
}


//////////////////////////////////////////////////////////////////////////
//
// What RasterEdgeSpan divides by an edge's step along a row with; 0 for an edge that is level.
//
//////////////////////////////////////////////////////////////////////////
static FORCE_INLINE void RasterStepInverses(SRasterEdges* psEdges, uint64* puiStepInverse)
{
	puiStepInverse[0] = (psEdges->sStepX0.miRaw != 0) ? RasterDivideInverse((uint64)((psEdges->sStepX0.miRaw < 0) ? -psEdges->sStepX0.miRaw : psEdges->sStepX0.miRaw)) : 0;
	puiStepInverse[1] = (psEdges->sStepX1.miRaw != 0) ? RasterDivideInverse((uint64)((psEdges->sStepX1.miRaw < 0) ? -psEdges->sStepX1.miRaw : psEdges->sStepX1.miRaw)) : 0;
	puiStepInverse[2] = (psEdges->sStepX2.miRaw != 0) ? RasterDivideInverse((uint64)((psEdges->sStepX2.miRaw < 0) ? -psEdges->sStepX2.miRaw : psEdges->sStepX2.miRaw)) : 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SRasterEdge RasterEdge(SRasterSubpixelVec2* psFrom, SRasterSubpixelVec2* psTo, SRasterSubpixel sX, SRasterSubpixel sY)
{
	return (psTo->x - psFrom->x) * (sY - psFrom->y) - (psTo->y - psFrom->y) * (sX - psFrom->x);
}


//////////////////////////////////////////////////////////////////////////
//
// The weights are how far a pixel is inside each edge, so a value is the weighted sum over the area.  Depths and shades
// on one triangle share one format.
//
//////////////////////////////////////////////////////////////////////////
static FORCE_INLINE int32 RasterWeigh(SRasterEdge s0, SRasterEdge s1, SRasterEdge s2, SRasterWideWhole sA, SRasterWideWhole sB, SRasterWideWhole sC, SRasterEdge sArea, uint64 uiInverse)
{
	return (int32)RasterDivideFloor((s0 * sA + s1 * sB + s2 * sC).miRaw, (uint64)sArea.miRaw, uiInverse);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static SRasterGradient RasterGradient(SRasterWideWhole sDeltaB, SRasterWideWhole sDeltaC, SRasterSubpixel sDistanceB, SRasterSubpixel sDistanceC, SRasterEdge sArea)
{
	return (sDeltaB * sDistanceC.To<SRasterWideSubpixel>() - sDeltaC * sDistanceB.To<SRasterWideSubpixel>()).To<SFixed<int64, int64, 16> >().DivideFloor(sArea);
}


//////////////////////////////////////////////////////////////////////////
//
// A pixel already shaded (uiRB and uiG, as its colour's masks have them),
// over what's there by uiColour's alpha (RB_Alpha), or added to it, each
// channel no more than 255 (RB_Additive).  An opaque one writes its depth.
//
//////////////////////////////////////////////////////////////////////////
static FORCE_INLINE void RasterBlendPixel(uint32* puiPixel, int32* piDepth, int32 iDepth, uint32 uiRB, uint32 uiG, uint32 uiColour, ERasterBlend eBlend)
{
	uint32	uiAlpha;
	uint32	uiPixel;

	if (eBlend == RB_Additive)
	{
		uiPixel = *puiPixel;
		uiRB = (uiPixel & 0x00FF00FF) + uiRB;
		uiG = (uiPixel & 0x0000FF00) + uiG;
		uiRB = (uiRB | (((uiRB & 0x01000100) >> 8) * 0xFF)) & 0x00FF00FF;
		uiG = (uiG | (((uiG & 0x00010000) >> 8) * 0xFF)) & 0x0000FF00;
	}
	else if (eBlend == RB_Alpha)
	{
		uiAlpha = uiColour >> 24;
		uiAlpha += uiAlpha >> 7;
		uiPixel = *puiPixel;
		uiRB = ((uiRB * uiAlpha + (uiPixel & 0x00FF00FF) * (256 - uiAlpha)) >> 8) & 0x00FF00FF;
		uiG = ((uiG * uiAlpha + (uiPixel & 0x0000FF00) * (256 - uiAlpha)) >> 8) & 0x0000FF00;
	}
	else
	{
		*piDepth = iDepth;
	}
	*puiPixel = 0xFF000000 | uiRB | uiG;
}


//////////////////////////////////////////////////////////////////////////
//
// A pixel of colour uiColour times iShade, in every channel.  An opaque one
// writes its depth.
//
//////////////////////////////////////////////////////////////////////////
static FORCE_INLINE void RasterWritePixel(uint32* puiPixel, int32* piDepth, int32 iDepth, int32 iShade, uint32 uiColour, ERasterBlend eBlend)
{
	uint32	uiRB;
	uint32	uiG;

	uiRB = (((uiColour & 0x00FF00FF) * (uint32)iShade) >> 8) & 0x00FF00FF;
	uiG = (((uiColour & 0x0000FF00) * (uint32)iShade) >> 8) & 0x0000FF00;
	RasterBlendPixel(puiPixel, piDepth, iDepth, uiRB, uiG, uiColour, eBlend);
}


//////////////////////////////////////////////////////////////////////////
//
// A pixel of colour uiColour (0xAARRGGBB, as the target's) times aiShade,
// red, green and blue each its own.  With them all one it's the same as
// RasterWritePixel's.
//
//////////////////////////////////////////////////////////////////////////
static FORCE_INLINE void RasterWriteShadedPixel(uint32* puiPixel, int32* piDepth, int32 iDepth, int32* aiShade, uint32 uiColour, ERasterBlend eBlend)
{
	uint32	uiRB;
	uint32	uiG;

	uiRB = ((((uiColour & 0x00FF0000) * (uint32)aiShade[0]) >> 8) & 0x00FF0000) | (((uiColour & 0x000000FF) * (uint32)aiShade[2]) >> 8);
	uiG = (((uiColour & 0x0000FF00) * (uint32)aiShade[1]) >> 8) & 0x0000FF00;
	RasterBlendPixel(puiPixel, piDepth, iDepth, uiRB, uiG, uiColour, eBlend);
}


//////////////////////////////////////////////////////////////////////////
//
// A pixel of a grey triangle (aiShade[0] for every channel) or a coloured
// one.
//
//////////////////////////////////////////////////////////////////////////
static FORCE_INLINE void RasterWriteShades(uint32* puiPixel, int32* piDepth, int32 iDepth, int32* aiShade, bool bGrey, uint32 uiColour, ERasterBlend eBlend)
{
	if (bGrey)
	{
		RasterWritePixel(puiPixel, piDepth, iDepth, aiShade[0], uiColour, eBlend);
	}
	else
	{
		RasterWriteShadedPixel(puiPixel, piDepth, iDepth, aiShade, uiColour, eBlend);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a vertex's shade is the same in every channel.
//
//////////////////////////////////////////////////////////////////////////
static FORCE_INLINE bool RasterIsGrey(SRasterScreenVertex* psVertex)
{
	return (psVertex->aiShade[0] == psVertex->aiShade[1]) && (psVertex->aiShade[1] == psVertex->aiShade[2]);
}


#ifdef __AVX2__
//How far along a row each pixel's edge values are, for each edge, and which pixels are in the box.  Most of a
//board's triangles cover a few pixels at most of a small box, so nearly every test of a pixel on its own is a branch that
//can't be predicted.  Testing a row at once and then going to the hits has none.
struct SRasterLanes
{
	__m256i	asAlong[3];
	__m256i	asAlongNext[3];  //For the second eight pixels.
	bool	bNext;
	uint32	uiInBox;
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void RasterLanesInit(SRasterLanes* psLanes, SRasterEdge sStepX0, SRasterEdge sStepX1, SRasterEdge sStepX2, int32 iPixels)
{
	__m256i	sIndex;

	sIndex = _mm256_setr_epi32(0, 1, 2, 3, 4, 5, 6, 7);
	psLanes->asAlong[0] = _mm256_mullo_epi32(sIndex, _mm256_set1_epi32((int32)sStepX0.miRaw));
	psLanes->asAlong[1] = _mm256_mullo_epi32(sIndex, _mm256_set1_epi32((int32)sStepX1.miRaw));
	psLanes->asAlong[2] = _mm256_mullo_epi32(sIndex, _mm256_set1_epi32((int32)sStepX2.miRaw));
	psLanes->asAlongNext[0] = _mm256_add_epi32(psLanes->asAlong[0], _mm256_set1_epi32((int32)sStepX0.miRaw * 8));
	psLanes->asAlongNext[1] = _mm256_add_epi32(psLanes->asAlong[1], _mm256_set1_epi32((int32)sStepX1.miRaw * 8));
	psLanes->asAlongNext[2] = _mm256_add_epi32(psLanes->asAlong[2], _mm256_set1_epi32((int32)sStepX2.miRaw * 8));
	psLanes->bNext = iPixels > 8;
	psLanes->uiInBox = (1u << iPixels) - 1u;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an edge's value stays in the 32 bits a lane has, everywhere in a
// box of iRows rows and RASTER_LANES pixels.
//
//////////////////////////////////////////////////////////////////////////
static bool RasterLanesFit(SRasterEdge sRow, SRasterEdge sStepX, SRasterEdge sStepY, int32 iRows)
{
	int64	iBound;

	iBound = (sRow.miRaw < 0) ? -sRow.miRaw : sRow.miRaw;
	iBound += ((sStepX.miRaw < 0) ? -sStepX.miRaw : sStepX.miRaw) * RASTER_LANES;
	iBound += ((sStepY.miRaw < 0) ? -sStepY.miRaw : sStepY.miRaw) * iRows;
	return iBound <= 0x7FFFFFFF;
}


//////////////////////////////////////////////////////////////////////////
//
// A bit for each pixel of the row in the box that's inside all three edges.
//
//////////////////////////////////////////////////////////////////////////
static FORCE_INLINE uint32 RasterLaneHits(SRasterLanes* psLanes, SRasterEdge s0, SRasterEdge s1, SRasterEdge s2)
{
	__m256i	sRow0;
	__m256i	sRow1;
	__m256i	sRow2;
	__m256i	sAny;
	uint32	uiOutside;

	sRow0 = _mm256_set1_epi32((int32)s0.miRaw);
	sRow1 = _mm256_set1_epi32((int32)s1.miRaw);
	sRow2 = _mm256_set1_epi32((int32)s2.miRaw);
	sAny = _mm256_or_si256(_mm256_add_epi32(sRow0, psLanes->asAlong[0]), _mm256_add_epi32(sRow1, psLanes->asAlong[1]));
	sAny = _mm256_or_si256(sAny, _mm256_add_epi32(sRow2, psLanes->asAlong[2]));
	uiOutside = (uint32)_mm256_movemask_ps(_mm256_castsi256_ps(sAny));
	if (psLanes->bNext)
	{
		sAny = _mm256_or_si256(_mm256_add_epi32(sRow0, psLanes->asAlongNext[0]), _mm256_add_epi32(sRow1, psLanes->asAlongNext[1]));
		sAny = _mm256_or_si256(sAny, _mm256_add_epi32(sRow2, psLanes->asAlongNext[2]));
		uiOutside |= (uint32)_mm256_movemask_ps(_mm256_castsi256_ps(sAny)) << 8;
	}
	return ~uiOutside & psLanes->uiInBox;
}
#endif


//////////////////////////////////////////////////////////////////////////
//
// Narrows a row's pixels to those an edge lets in: where its value, sValue
// at pixel iX and changing by sStep each pixel, isn't negative.
//
//////////////////////////////////////////////////////////////////////////
static FORCE_INLINE void RasterEdgeSpan(SRasterEdge sValue, SRasterEdge sStep, uint64 uiInverse, int32 iX, int32* piFirstX, int32* piLastX)
{
	int64	iValue;
	int64	iStep;
	int64	iPixels;

	iValue = sValue.miRaw;
	iStep = sStep.miRaw;
	if (iStep > 0)
	{
		if (iValue < 0)
		{
			iPixels = RasterDivideFloor(-iValue + iStep - 1, (uint64)iStep, uiInverse);
			if (iX + iPixels > *piFirstX)
			{
				*piFirstX = (iX + iPixels > *piLastX) ? *piLastX + 1 : (int32)(iX + iPixels);
			}
		}
	}
	else if (iValue < 0)
	{
		*piLastX = iX - 1;  //It only falls from here, or stays.
	}
	else if (iStep < 0)
	{
		iPixels = RasterDivideFloor(iValue, (uint64)-iStep, uiInverse);
		if (iX + iPixels < *piLastX)
		{
			*piLastX = (int32)(iX + iPixels);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// False for a triangle DrawTriangle would return from without looking at a
// pixel, which is most of them, for less than it costs to call DrawTriangle.
//
//////////////////////////////////////////////////////////////////////////
static FORCE_INLINE bool RasterMayDraw(CRasterTarget* pcTarget, SRasterScreenVertex* psA, SRasterScreenVertex* psB, SRasterScreenVertex* psC, bool bCullBackFaces, int32* piTop, int32* piBottom)
{
	SRasterEdge	sArea;
	int32		iMinX;
	int32		iMaxX;
	int32		iMinY;
	int32		iMaxY;

	if ((psA->iDepth == 0) || (psB->iDepth == 0) || (psC->iDepth == 0))
	{
		return false;
	}
	sArea = RasterEdge(&psA->sPosition, &psB->sPosition, psC->sPosition.x, psC->sPosition.y);
	if ((sArea.miRaw == 0) || ((sArea.miRaw > 0) && bCullBackFaces))
	{
		return false;
	}
	iMinX = (Min3(psA->sPosition.x, psB->sPosition.x, psC->sPosition.x) + SRasterSubpixel::FromRaw(7)).Floor();
	iMinY = (Min3(psA->sPosition.y, psB->sPosition.y, psC->sPosition.y) + SRasterSubpixel::FromRaw(7)).Floor();
	iMaxX = (Max3(psA->sPosition.x, psB->sPosition.x, psC->sPosition.x) - SRasterSubpixel::FromRaw(8)).Floor();
	iMaxY = (Max3(psA->sPosition.y, psB->sPosition.y, psC->sPosition.y) - SRasterSubpixel::FromRaw(8)).Floor();
	*piTop = iMinY;
	*piBottom = iMaxY;
	return (iMinX <= iMaxX) && (iMinY <= iMaxY) && (iMinX < pcTarget->miWidth) && (iMinY < pcTarget->miHeight) && (iMaxX >= 0) && (iMaxY >= 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The pixels whose samples may be in a triangle, on the target and on rows
// iTop to iBottom.  False if there are none.
//
//////////////////////////////////////////////////////////////////////////
static FORCE_INLINE bool RasterTriangleBox(CRasterTarget* pcTarget, SRasterScreenVertex* psA, SRasterScreenVertex* psB, SRasterScreenVertex* psC, int32 iTop, int32 iBottom, int32* piMinX, int32* piMinY, int32* piMaxX, int32* piMaxY)
{
	int32	iMinX;
	int32	iMinY;
	int32	iMaxX;
	int32	iMaxY;

	iMinX = (Min3(psA->sPosition.x, psB->sPosition.x, psC->sPosition.x) + SRasterSubpixel::FromRaw(7)).Floor();
	iMinY = (Min3(psA->sPosition.y, psB->sPosition.y, psC->sPosition.y) + SRasterSubpixel::FromRaw(7)).Floor();
	iMaxX = (Max3(psA->sPosition.x, psB->sPosition.x, psC->sPosition.x) - SRasterSubpixel::FromRaw(8)).Floor();
	iMaxY = (Max3(psA->sPosition.y, psB->sPosition.y, psC->sPosition.y) - SRasterSubpixel::FromRaw(8)).Floor();
	if (iMinX < 0)
	{
		iMinX = 0;
	}
	if (iMinY < 0)
	{
		iMinY = 0;
	}
	if (iMaxX >= pcTarget->miWidth)
	{
		iMaxX = pcTarget->miWidth - 1;
	}
	if (iMaxY >= pcTarget->miHeight)
	{
		iMaxY = pcTarget->miHeight - 1;
	}
	if (iMinY < iTop)
	{
		iMinY = iTop;
	}
	if (iMaxY > iBottom)
	{
		iMaxY = iBottom;
	}
	*piMinX = iMinX;
	*piMinY = iMinY;
	*piMaxX = iMaxX;
	*piMaxY = iMaxY;
	return (iMinX <= iMaxX) && (iMinY <= iMaxY);
}


//////////////////////////////////////////////////////////////////////////
//
// How many bits a number needs: 0 for 0.
//
//////////////////////////////////////////////////////////////////////////
static int32 RasterBits(uint64 uiValue)
{
	int32	iBits;

	iBits = 0;
	while (uiValue != 0)
	{
		iBits++;
		uiValue >>= 1;
	}
	return iBits;
}


//////////////////////////////////////////////////////////////////////////
//
// Each of a colour's channels times a texel's, rounded, as the Vulkan
// renderer multiplies them.
//
//////////////////////////////////////////////////////////////////////////
static FORCE_INLINE uint32 RasterModulate(uint32 uiColour, uint32 uiTexel)
{
	uint32	uiResult;
	uint32	uiProduct;
	int		iShift;

	if (uiColour == 0xFFFFFFFF)
	{
		return uiTexel;
	}
	uiResult = 0;
	for (iShift = 0; iShift < 32; iShift += 8)
	{
		uiProduct = ((uiColour >> iShift) & 0xFF) * ((uiTexel >> iShift) & 0xFF) + 128;
		uiResult |= ((uiProduct + (uiProduct >> 8)) >> 8) << iShift;
	}
	return uiResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRasteriser::DrawTriangles(SRasterDrawRun* psRun, CRasterTarget* pcTarget)
{
	SRasterScreenVertex*	psFace;
	SRasterScreenVertex*	psA;
	SRasterScreenVertex*	psB;
	SRasterScreenVertex*	psC;
	SRasterTriangle*		psTriangle;
	uint32*					puiWanted;
	size					i;
	int32					aiIndex[3];
	int32					iTop;
	int32					iBottom;

	puiWanted = psRun->bVirtual ? WantedLane(0) : NULL;
	for (i = 0; i < psRun->uiNumTriangles; i++)
	{
		psTriangle = &psRun->psTriangles[i];
		psFace = psRun->Face(psTriangle, aiIndex);
		psA = &psFace[aiIndex[0]];
		psB = &psFace[aiIndex[1]];
		psC = &psFace[aiIndex[2]];
		if (RasterMayDraw(pcTarget, psA, psB, psC, mbCullBackFaces, &iTop, &iBottom))
		{
			if (!psRun->IsTextured())
			{
				DrawTriangleRows(pcTarget, psA, psB, psC, psTriangle->uiColour, psRun->eBlend, 0, pcTarget->miHeight - 1);
			}
			else
			{
				DrawTexturedTriangleRows(pcTarget, psA, psB, psC, &psRun->psUVs[aiIndex[0]], &psRun->psUVs[aiIndex[1]], &psRun->psUVs[aiIndex[2]], psTriangle->uiColour, psRun->pcTexture, psRun->eBlend, psRun->Bump(psFace != psRun->psScreen), puiWanted, 0, pcTarget->miHeight - 1);
			}
		}
		else if (RasterCrossesNear(psA, psB, psC))
		{
			DrawClipped(pcTarget, psRun, psTriangle, puiWanted, 0, pcTarget->miHeight - 1);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRasteriser::ProjectJob(void* pvJob)
{
	SRasterProjectJob*	psJob;

	psJob = (SRasterProjectJob*)pvJob;
	psJob->pcRasteriser->ProjectInstance(psJob->psInstance, psJob->pcCamera, psJob->uiPointLights, psJob->psScreen, psJob->uiFirst, psJob->uiNumVertices, psJob->psLight);
}


//////////////////////////////////////////////////////////////////////////
//
// Writes only to its own drawables.
//
//////////////////////////////////////////////////////////////////////////
void CRasteriser::ListJob(void* pvJob)
{
	SRasterListJob*			psJob;
	SRasterTriangle*		psTriangle;
	SRasterScreenVertex*	psFace;
	SRasterDrawable*		psDrawable;
	size					i;
	int32					aiIndex[3];
	int32					iTop;
	int32					iBottom;
	bool					bCullBackFaces;

	psJob = (SRasterListJob*)pvJob;
	bCullBackFaces = psJob->pcRasteriser->mbCullBackFaces;
	for (i = 0; i < psJob->sRun.uiNumTriangles; i++)
	{
		psTriangle = &psJob->sRun.psTriangles[i];
		psFace = psJob->sRun.Face(psTriangle, aiIndex);
		if (RasterMayDraw(psJob->pcTarget, &psFace[aiIndex[0]], &psFace[aiIndex[1]], &psFace[aiIndex[2]], bCullBackFaces, &iTop, &iBottom) ||
			(RasterCrossesNear(&psFace[aiIndex[0]], &psFace[aiIndex[1]], &psFace[aiIndex[2]]) &&
			 psJob->pcRasteriser->ClippedRows(psJob->pcTarget, &psJob->sRun, psTriangle, &iTop, &iBottom)))
		{
			psDrawable = &psJob->psDrawables[psJob->uiNumDrawables];
			psJob->uiNumDrawables++;
			psDrawable->psTriangle = psTriangle;
			psDrawable->iTop = iTop;
			psDrawable->iBottom = iBottom;
			psJob->iTop = (iTop < psJob->iTop) ? iTop : psJob->iTop;
			psJob->iBottom = (iBottom > psJob->iBottom) ? iBottom : psJob->iBottom;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Writes only to its own rows of the target.
//
//////////////////////////////////////////////////////////////////////////
void CRasteriser::BandJob(void* pvJob)
{
	SRasterBandJob*	psJob;
	CRasteriser*	pcRasteriser;

	psJob = (SRasterBandJob*)pvJob;
	pcRasteriser = psJob->pcRasteriser;
	pcRasteriser->BandTriangles(psJob, 0, pcRasteriser->muiOpaqueLists);
	pcRasteriser->BandEdges(psJob);
	pcRasteriser->BandTriangles(psJob, pcRasteriser->muiOpaqueLists, pcRasteriser->masListJobs.NumElements());
}


//////////////////////////////////////////////////////////////////////////
//
// The band's rows of the triangles in some of the list jobs, up to the
// one before uiEndList.
//
//////////////////////////////////////////////////////////////////////////
void CRasteriser::BandTriangles(SRasterBandJob* psJob, size uiFirstList, size uiEndList)
{
	SRasterListJob*			psList;
	SRasterDrawRun*			psRun;
	SRasterDrawable*		psDrawable;
	SRasterTriangle*		psTriangle;
	SRasterScreenVertex*	psFace;
	uint32*					puiWanted;
	size					uiList;
	size					i;
	int32					aiIndex[3];

	for (uiList = uiFirstList; uiList < uiEndList; uiList++)
	{
		psList = masListJobs.Get(uiList);
		if ((psList->iBottom >= psJob->iTop) && (psList->iTop <= psJob->iBottom))
		{
			psRun = &psList->sRun;
			puiWanted = psRun->bVirtual ? psJob->puiWanted : NULL;
			for (i = 0; i < psList->uiNumDrawables; i++)
			{
				psDrawable = &psList->psDrawables[i];
				if ((psDrawable->iBottom >= psJob->iTop) && (psDrawable->iTop <= psJob->iBottom))
				{
					psTriangle = psDrawable->psTriangle;
					psFace = psRun->Face(psTriangle, aiIndex);
					if (RasterCrossesNear(&psFace[aiIndex[0]], &psFace[aiIndex[1]], &psFace[aiIndex[2]]))
					{
						DrawClipped(psJob->pcTarget, psRun, psTriangle, puiWanted, psJob->iTop, psJob->iBottom);
					}
					else if (!psRun->IsTextured())
					{
						DrawTriangleRows(psJob->pcTarget, &psFace[aiIndex[0]], &psFace[aiIndex[1]], &psFace[aiIndex[2]], psTriangle->uiColour, psRun->eBlend, psJob->iTop, psJob->iBottom);
					}
					else
					{
						DrawTexturedTriangleRows(psJob->pcTarget, &psFace[aiIndex[0]], &psFace[aiIndex[1]], &psFace[aiIndex[2]], &psRun->psUVs[aiIndex[0]], &psRun->psUVs[aiIndex[1]], &psRun->psUVs[aiIndex[2]], psTriangle->uiColour, psRun->pcTexture, psRun->eBlend, psRun->Bump(psFace != psRun->psScreen), puiWanted, psJob->iTop, psJob->iBottom);
					}
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRasteriser::DrawTriangle(CRasterTarget* pcTarget, SRasterScreenVertex* psA, SRasterScreenVertex* psB, SRasterScreenVertex* psC, uint32 uiColour, bool bTransparent)
{
	DrawTriangleRows(pcTarget, psA, psB, psC, uiColour, bTransparent ? RB_Alpha : RB_Opaque, 0, pcTarget->miHeight - 1);
}


//////////////////////////////////////////////////////////////////////////
//
// As much of it as is on rows iTop to iBottom.  What's drawn on a row is the
// same whichever others are.
//
//////////////////////////////////////////////////////////////////////////
void CRasteriser::DrawTriangleRows(CRasterTarget* pcTarget, SRasterScreenVertex* psA, SRasterScreenVertex* psB, SRasterScreenVertex* psC, uint32 uiColour, ERasterBlend eBlend, int32 iTop, int32 iBottom)
{
	//A grey triangle, which nearly every one is, works out one shade for all three channels.  In a frame whose lights are all
	//grey every vertex is.
	if (mbGreyLights || (RasterIsGrey(psA) && RasterIsGrey(psB) && RasterIsGrey(psC)))
	{
		FillTriangleRows<1>(pcTarget, psA, psB, psC, uiColour, eBlend, iTop, iBottom);
	}
	else
	{
		FillTriangleRows<3>(pcTarget, psA, psB, psC, uiColour, eBlend, iTop, iBottom);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// DrawTriangleRows' work, shading CHANNELS channels: 1 for a grey
// triangle, whose one shade is every channel's, or 3.
//
//////////////////////////////////////////////////////////////////////////
template<int CHANNELS>
void CRasteriser::FillTriangleRows(CRasterTarget* pcTarget, SRasterScreenVertex* psA, SRasterScreenVertex* psB, SRasterScreenVertex* psC, uint32 uiColour, ERasterBlend eBlend, int32 iTop, int32 iBottom)
{
	SRasterScreenVertex*	psSwap;
	SRasterEdge				sArea;
	int32					iMinX;
	int32					iMaxX;
	int32					iMinY;
	int32					iMaxY;
	int32					x;
	int32					y;
	SRasterEdges			sEdges;
	SRasterEdge				s0;
	SRasterEdge				s1;
	SRasterEdge				s2;
	SRasterWideWhole		sDepthA;
	SRasterWideWhole		sDepthB;
	SRasterWideWhole		sDepthC;
	SRasterWideWhole		asShadeA[3];
	SRasterWideWhole		asShadeB[3];
	SRasterWideWhole		asShadeC[3];
	int32					iPush;
	int32					iMinDepth;
	int32					iMaxDepth;
	SRasterGradient			sDepthX;
	SRasterGradient			sDepthY;
	SRasterGradient			asShadeX[3];
	SRasterGradient			asShadeY[3];
	SRasterInterpolated		sDepth;
	SRasterInterpolated		asShade[3];
	SRasterInterpolated		sStepDepth;
	SRasterInterpolated		asStepShade[3];
	SRasterWideSubpixel		sOffsetX;
	SRasterWideSubpixel		sOffsetY;
	SRasterSubpixel			sDeltaBX;
	SRasterSubpixel			sDeltaBY;
	SRasterSubpixel			sDeltaCX;
	SRasterSubpixel			sDeltaCY;
	int32					iNextX;
	int32					iFirstX;
	int32					iLastX;
	bool					bWide;
	bool					bSmall;
	int32					iDepth;
	int32					aiShade[3];
	int32					c;
	uint32*					puiPixelRow;
	int32*					piDepthRow;
	uint64					uiAreaInverse;  //Made when a triangle first covers a pixel, and most don't cover any.
	uint64					auiStepInverse[3];
#ifdef __AVX2__
	SRasterLanes			sLanes;
	bool					bLanes;
	uint32					uiHits;
	int32					iHit;
	SRasterEdge				sHit0;
	SRasterEdge				sHit1;
	SRasterEdge				sHit2;
#endif

	if ((psA->iDepth == 0) || (psB->iDepth == 0) || (psC->iDepth == 0))
	{
		return;
	}

	sArea = RasterEdge(&psA->sPosition, &psB->sPosition, psC->sPosition.x, psC->sPosition.y);
	if (sArea.miRaw == 0)
	{
		return;
	}

	//The mesh's front faces wind anticlockwise looking at them with y up.  With y down their area is negative.
	if (sArea.miRaw < 0)
	{
		psSwap = psB;
		psB = psC;
		psC = psSwap;
		sArea = -sArea;
	}
	else if (mbCullBackFaces)
	{
		return;
	}

	//A pixel's sample is at its centre.
	if (!RasterTriangleBox(pcTarget, psA, psB, psC, iTop, iBottom, &iMinX, &iMinY, &iMaxX, &iMaxY))
	{
		return;
	}

	RasterEdgesInit(&sEdges, psA, psB, psC, iMinX, iMinY);

	iPush = mbPushFaces ? FacePush(psA, psB, psC) : 0;
	sDepthA = SRasterWideWhole::FromRaw(psA->iDepth - iPush);
	sDepthB = SRasterWideWhole::FromRaw(psB->iDepth - iPush);
	sDepthC = SRasterWideWhole::FromRaw(psC->iDepth - iPush);
	for (c = 0; c < CHANNELS; c++)
	{
		asShadeA[c] = SRasterWideWhole::FromRaw(psA->aiShade[c]);
		asShadeB[c] = SRasterWideWhole::FromRaw(psB->aiShade[c]);
		asShadeC[c] = SRasterWideWhole::FromRaw(psC->aiShade[c]);
		asShadeX[c] = SRasterGradient::FromRaw(0);
		asShadeY[c] = SRasterGradient::FromRaw(0);
	}

	bSmall = sArea < SRasterEdge::FromInt(RASTER_SMALL_AREA);
	sDepthX = SRasterGradient::FromRaw(0);
	sDepthY = SRasterGradient::FromRaw(0);
	iMinDepth = 0;
	iMaxDepth = 0;
	if (!bSmall)
	{
		sDeltaBX = psB->sPosition.x - psA->sPosition.x;
		sDeltaBY = psB->sPosition.y - psA->sPosition.y;
		sDeltaCX = psC->sPosition.x - psA->sPosition.x;
		sDeltaCY = psC->sPosition.y - psA->sPosition.y;
		sDepthX = RasterGradient(sDepthB - sDepthA, sDepthC - sDepthA, sDeltaBY, sDeltaCY, sArea);
		sDepthY = RasterGradient(sDepthC - sDepthA, sDepthB - sDepthA, sDeltaCX, sDeltaBX, sArea);
		for (c = 0; c < CHANNELS; c++)
		{
			asShadeX[c] = RasterGradient(asShadeB[c] - asShadeA[c], asShadeC[c] - asShadeA[c], sDeltaBY, sDeltaCY, sArea);
			asShadeY[c] = RasterGradient(asShadeC[c] - asShadeA[c], asShadeB[c] - asShadeA[c], sDeltaCX, sDeltaBX, sArea);
		}
		iMinDepth = psA->iDepth;
		iMinDepth = (psB->iDepth < iMinDepth) ? psB->iDepth : iMinDepth;
		iMinDepth = (psC->iDepth < iMinDepth) ? psC->iDepth : iMinDepth;
		iMaxDepth = psA->iDepth;
		iMaxDepth = (psB->iDepth > iMaxDepth) ? psB->iDepth : iMaxDepth;
		iMaxDepth = (psC->iDepth > iMaxDepth) ? psC->iDepth : iMaxDepth;
		iMinDepth -= iPush;
		iMaxDepth -= iPush;
	}
	sStepDepth = sDepthX.To<SRasterInterpolated>();
	for (c = 0; c < CHANNELS; c++)
	{
		asStepShade[c] = asShadeX[c].To<SRasterInterpolated>();
		asShade[c] = SRasterInterpolated::FromRaw(0);
	}

	puiPixelRow = &pcTarget->mpuiPixels[(lsize)iMinY * (lsize)pcTarget->miStride];
	piDepthRow = &pcTarget->mpiDepths[(lsize)iMinY * (lsize)pcTarget->miWidth];
	sDepth = SRasterInterpolated::FromRaw(0);
	bWide = (iMaxX - iMinX) >= RASTER_WIDE_PIXELS;
	uiAreaInverse = 0;
#ifdef __AVX2__
	bLanes = bSmall && ((iMaxX - iMinX) < RASTER_LANES) &&
			 RasterLanesFit(sEdges.sRow0, sEdges.sStepX0, sEdges.sStepY0, iMaxY - iMinY + 1) &&
			 RasterLanesFit(sEdges.sRow1, sEdges.sStepX1, sEdges.sStepY1, iMaxY - iMinY + 1) &&
			 RasterLanesFit(sEdges.sRow2, sEdges.sStepX2, sEdges.sStepY2, iMaxY - iMinY + 1);
	if (bLanes)
	{
		RasterLanesInit(&sLanes, sEdges.sStepX0, sEdges.sStepX1, sEdges.sStepX2, iMaxX - iMinX + 1);
		for (y = iMinY; y <= iMaxY; y++)
		{
			uiHits = RasterLaneHits(&sLanes, sEdges.sRow0, sEdges.sRow1, sEdges.sRow2);
			while (uiHits != 0)
			{
				iHit = (int32)_tzcnt_u32(uiHits);
				uiHits &= uiHits - 1;
				x = iMinX + iHit;
				if (uiAreaInverse == 0)
				{
					uiAreaInverse = RasterDivideInverse((uint64)sArea.miRaw);
				}
				sHit0 = SRasterEdge::FromRaw(sEdges.sRow0.miRaw + sEdges.sStepX0.miRaw * iHit);
				sHit1 = SRasterEdge::FromRaw(sEdges.sRow1.miRaw + sEdges.sStepX1.miRaw * iHit);
				sHit2 = SRasterEdge::FromRaw(sEdges.sRow2.miRaw + sEdges.sStepX2.miRaw * iHit);
				iDepth = RasterWeigh(sHit0 - sEdges.sBias0, sHit1 - sEdges.sBias1, sHit2 - sEdges.sBias2, sDepthA, sDepthB, sDepthC, sArea, uiAreaInverse);
				if (iDepth > piDepthRow[x])
				{
					for (c = 0; c < CHANNELS; c++)
					{
						aiShade[c] = RasterWeigh(sHit0 - sEdges.sBias0, sHit1 - sEdges.sBias1, sHit2 - sEdges.sBias2, asShadeA[c], asShadeB[c], asShadeC[c], sArea, uiAreaInverse);
					}
					RasterWriteShades(&puiPixelRow[x], &piDepthRow[x], iDepth, aiShade, CHANNELS == 1, uiColour, eBlend);
				}
			}
			sEdges.sRow0 += sEdges.sStepY0;
			sEdges.sRow1 += sEdges.sStepY1;
			sEdges.sRow2 += sEdges.sStepY2;
			puiPixelRow += pcTarget->miStride;
			piDepthRow += pcTarget->miWidth;
		}
		return;
	}
#endif
	if (bWide)
	{
		//A step of 0 never divides.
		RasterStepInverses(&sEdges, auiStepInverse);
	}
	for (y = iMinY; y <= iMaxY; y++)
	{
		s0 = sEdges.sRow0;
		s1 = sEdges.sRow1;
		s2 = sEdges.sRow2;
		iNextX = -1;
		//noinspection DuplicatedCode: DrawTexturedTriangleRows' too: a function for it costs up to 0.08% more instructions in the loops.
		iFirstX = iMinX;
		iLastX = iMaxX;
		if (bWide)
		{
			//A triangle is convex, so a row covers one run of pixels and each edge says where it can start or stop.
			RasterEdgeSpan(s0, sEdges.sStepX0, auiStepInverse[0], iMinX, &iFirstX, &iLastX);
			RasterEdgeSpan(s1, sEdges.sStepX1, auiStepInverse[1], iMinX, &iFirstX, &iLastX);
			RasterEdgeSpan(s2, sEdges.sStepX2, auiStepInverse[2], iMinX, &iFirstX, &iLastX);
			if (iFirstX > iMinX)
			{
				s0 += SRasterEdge::FromRaw(sEdges.sStepX0.miRaw * (iFirstX - iMinX));
				s1 += SRasterEdge::FromRaw(sEdges.sStepX1.miRaw * (iFirstX - iMinX));
				s2 += SRasterEdge::FromRaw(sEdges.sStepX2.miRaw * (iFirstX - iMinX));
			}
		}
		for (x = iFirstX; x <= iLastX; x++)
		{
			if ((s0.miRaw | s1.miRaw | s2.miRaw) >= 0)
			{
				if (bSmall)
				{
					if (uiAreaInverse == 0)
					{
						uiAreaInverse = RasterDivideInverse((uint64)sArea.miRaw);
					}
					iDepth = RasterWeigh(s0 - sEdges.sBias0, s1 - sEdges.sBias1, s2 - sEdges.sBias2, sDepthA, sDepthB, sDepthC, sArea, uiAreaInverse);
					//The shade is worked out below, if the pixel is to be drawn: most of a mesh's pixels are behind another.
				}
				else
				{
					//Each row's run of covered pixels only needs its start working out.
					if (iNextX != x)
					{
						sOffsetX = (SRasterSubpixel::FromInt(x) + SRasterSubpixel::FromRaw(8) - psA->sPosition.x).To<SRasterWideSubpixel>();
						sOffsetY = (SRasterSubpixel::FromInt(y) + SRasterSubpixel::FromRaw(8) - psA->sPosition.y).To<SRasterWideSubpixel>();
						sDepth = sDepthA.To<SRasterInterpolated>() + sDepthX * sOffsetX + sDepthY * sOffsetY;
						for (c = 0; c < CHANNELS; c++)
						{
							asShade[c] = asShadeA[c].To<SRasterInterpolated>() + asShadeX[c] * sOffsetX + asShadeY[c] * sOffsetY;
						}
					}
					iDepth = sDepth.Floor();
					sDepth += sStepDepth;
					for (c = 0; c < CHANNELS; c++)
					{
						aiShade[c] = asShade[c].Floor();
						asShade[c] += asStepShade[c];
						if (aiShade[c] < 0)
						{
							aiShade[c] = 0;
						}
						else if (aiShade[c] > 256)
						{
							aiShade[c] = 256;
						}
					}
					iNextX = x + 1;

					//Rounding must not move a pixel out of its triangle's depths, or 0 which is the empty depth.
					if (iDepth < iMinDepth)
					{
						iDepth = iMinDepth;
					}
					else if (iDepth > iMaxDepth)
					{
						iDepth = iMaxDepth;
					}
				}

				if (iDepth > piDepthRow[x])
				{
					if (bSmall)
					{
						for (c = 0; c < CHANNELS; c++)
						{
							aiShade[c] = RasterWeigh(s0 - sEdges.sBias0, s1 - sEdges.sBias1, s2 - sEdges.sBias2, asShadeA[c], asShadeB[c], asShadeC[c], sArea, uiAreaInverse);
						}
					}
					RasterWriteShades(&puiPixelRow[x], &piDepthRow[x], iDepth, aiShade, CHANNELS == 1, uiColour, eBlend);
				}
			}
			s0 += sEdges.sStepX0;
			s1 += sEdges.sStepX1;
			s2 += sEdges.sStepX2;
		}
		sEdges.sRow0 += sEdges.sStepY0;
		sEdges.sRow1 += sEdges.sStepY1;
		sEdges.sRow2 += sEdges.sStepY2;
		puiPixelRow += pcTarget->miStride;
		piDepthRow += pcTarget->miWidth;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What a textured triangle needs at each pixel, made once for it.  A pixel's
// weights are how far it is inside each edge, shifted right by iWeightShift
// for a triangle so big that they'd overflow, which they add up to.  Its
// depth and shade are its corners' by its weights.
//
// Its UV is its first corner's and a fraction of the way to the others', the
// fraction being by its weights times its corners' depths, which are the
// distance from the eye's inverse and so straight across the screen.  The
// depths are aiUVDepth, shifted right so that nothing can overflow.  With an
// orthographic camera they're all one, and the UV is straight across the
// screen too.  aiDeltaU and aiDeltaV are the second and third corners'
// differences from the first's times their aiUVDepth.
//
// Its mip level of detail (iLod, RASTER_LOD_BITS of fraction) is half
// the log of its texels at level 0 over its pixels (each squared to the
// other, as areas): a level coarser for each doubling of texels to a
// pixel across.  With perspective it's for its corners' mean depth, and
// each pixel's is moved a level for each doubling of its distance from
// that (bLodByDepth): far pixels have more texels each.
//
//////////////////////////////////////////////////////////////////////////
struct SRasterTextured
{
	int32	iWeightShift;
	uint64	uiArea;
	uint64	uiAreaInverse;  //Made when a pixel is first drawn, and most triangles draw none.
	int64	aiDepth[3];  //Less iPush.
	int32	iPush;  //How much farther it's drawn than it is (FacePush).
	int64	aaiShade[3][3];  //Each corner's red, green and blue.
	bool	bGrey;  //Every corner's shade the same in every channel: only [i][0] is worked out with.
	int64	aiUVDepth[3];
	int64	aiDeltaU[2];
	int64	aiDeltaV[2];
	int64	iU;
	int64	iV;
	bool	bConstantUV;
	int32	iLod;
	bool	bLodByDepth;

	//With a bump, the shades are the point lights' only (none with every light at each pixel), and the rest of the light is
	//worked out at each pixel.  psTowards are the lights far away in the bump's space (the instance's, or asTowards turned
	//by a posed triangle's rotation), and asTurn what turns its normals into the space the lights are in.  With every
	//light, uiLights are those whose reach meets the triangle's corners' box (asCorners).  A bump in tangent space has each
	//corner's tangent space in the mesh's (aasFrames: its tangent, down and normal, SRasterUnit::Bits of fraction), which turn
	//its normals into the mesh's space at each pixel, across the triangle as its UV is.
	SRasterBump*				psBump;
	CRasterLights*				pcLights;
	size						uiNumTowards;
	SInt64Vec3*					psTowards;
	SInt64Vec3					asTowards[RASTER_MAX_DIRECTIONAL_LIGHTS];
	SInt64Vec3					asTurn[3];
	SInt32Vec3					asCorners[3];
	uint64						uiLights;
	bool						bAllLights;
	bool						bLitByNormals;  //Lights far away, or point lights at each pixel that reach it (see RasterBumpUnlit).
	bool						bTangent;
	SInt64Vec3					aasFrames[3][3];
	bool						bBack;  //Its normals are turned to the opposite way.

	//With a virtual texture, it's sampled instead of a texture (and of a bump), noting the pages it wants in puiWanted.
	CRasterVirtual*				pcVirtual;
	uint32*						puiWanted;
};


//////////////////////////////////////////////////////////////////////////
//
// The log base 2 of a number, RASTER_LOD_BITS of fraction (0 for 0): its
// highest bit, and the log of the 16 bits after it (x, 0 to 1) as
// x + x(1 - x)(0.4230 - 0.1593x), within 1/350 of the log (rounded, a
// step of the fraction).  The bits themselves as the fraction were up to
// 0.086 low, enough for the rasteriser to pick a finer level than Vulkan's
// shader (which takes an exact log2) near where they change.
//
//////////////////////////////////////////////////////////////////////////
static FORCE_INLINE int32 RasterLog2(uint64 uiValue)
{
	uint64	uiHigh;
	int64	iFraction;
	int64	iCurve;
	int32	iBit;
	int32	iStep;

	if (uiValue == 0)
	{
		return 0;
	}
	iBit = 0;
	uiHigh = uiValue;
	for (iStep = 32; iStep > 0; iStep >>= 1)
	{
		if ((uiHigh >> iStep) != 0)
		{
			uiHigh >>= iStep;
			iBit += iStep;
		}
	}
	iFraction = (int64)(((uiValue << (63 - iBit)) >> (63 - 16)) & 0xFFFF);
	iCurve = (iFraction * (65536 - iFraction)) >> 16;
	iFraction += (iCurve * (110875 + ((-41750 * iFraction) >> 16))) >> 18;
	return (iBit << RASTER_LOD_BITS) + (int32)((iFraction + (1 << (15 - RASTER_LOD_BITS))) >> (16 - RASTER_LOD_BITS));
}


//////////////////////////////////////////////////////////////////////////
//
// A bumped vertex's shade: its point lights' only, or none when they're
// worked out at each pixel.
//
//////////////////////////////////////////////////////////////////////////
static FORCE_INLINE void RasterBumpShades(int64* aiShade, SRasterBump* psBump, SRasterScreenVertex* psVertex)
{
	SRasterShade*	psPoint;

	if (psBump->psLight->bAllLights)
	{
		aiShade[0] = 0;
		aiShade[1] = 0;
		aiShade[2] = 0;
		return;
	}
	psPoint = &(psBump->bBack ? psBump->psLight->psBackPointShades : psBump->psLight->psPointShades)[psVertex - psBump->psScreen];
	aiShade[0] = psPoint->r;
	aiShade[1] = psPoint->g;
	aiShade[2] = psPoint->b;
}


//////////////////////////////////////////////////////////////////////////
//
// A bumped triangle's light: what turns its bump's normals into the space
// the lights are in (the instance's light axes, after a posed triangle's
// corners' rotations averaged), the lights far away turned back by it, and
// with every light at each pixel, its corners and the point lights whose
// reach meets their box.  A bump in tangent space has its corners'
// tangent spaces.  Whether anything lights it by its normals.
//
//////////////////////////////////////////////////////////////////////////
static void RasterBumpTriangle(SRasterTextured* psTextured, SRasterBump* psBump, SRasterScreenVertex* psA, SRasterScreenVertex* psB, SRasterScreenVertex* psC)
{
	SRasterInstanceLight*	psLight;
	SRasterRotation*		apsRotations[3];
	SRasterPointLight*		psPoint;
	SRasterUnitVec3*		psFrame;
	SInt64Vec3				asAverage[3];
	SInt64Vec3*				psAxes;
	SInt32Vec3				sMin;
	SInt32Vec3				sMax;
	size					aiVertex[3];
	size					i;
	int						j;
	int						k;
	uint64					uiLights;
	int64					iReach;

	psLight = psBump->psLight;
	psTextured->bBack = psBump->bBack;
	aiVertex[0] = (size)(psA - psBump->psScreen);
	aiVertex[1] = (size)(psB - psBump->psScreen);
	aiVertex[2] = (size)(psC - psBump->psScreen);
	psAxes = psLight->asLightAxes;
	if (psLight->psRotations == NULL)
	{
		for (k = 0; k < 3; k++)
		{
			psTextured->asTurn[k] = psAxes[k];
		}
		psTextured->psTowards = psLight->asTowards;
	}
	else
	{
		//asTurn's row k is the light axes' row k times the rotation: a normal's x in the light's space is it dotted with it.
		for (j = 0; j < 3; j++)
		{
			apsRotations[j] = &psLight->psRotations[aiVertex[j]];
		}
		for (k = 0; k < 3; k++)
		{
			asAverage[k].Init(((int64)apsRotations[0]->asRows[k].x + apsRotations[1]->asRows[k].x + apsRotations[2]->asRows[k].x) / 3,
							  ((int64)apsRotations[0]->asRows[k].y + apsRotations[1]->asRows[k].y + apsRotations[2]->asRows[k].y) / 3,
							  ((int64)apsRotations[0]->asRows[k].z + apsRotations[1]->asRows[k].z + apsRotations[2]->asRows[k].z) / 3);
		}
		for (k = 0; k < 3; k++)
		{
			psTextured->asTurn[k].Init((psAxes[k].x * asAverage[0].x + psAxes[k].y * asAverage[1].x + psAxes[k].z * asAverage[2].x) >> RASTER_AXIS_BITS,
									   (psAxes[k].x * asAverage[0].y + psAxes[k].y * asAverage[1].y + psAxes[k].z * asAverage[2].y) >> RASTER_AXIS_BITS,
									   (psAxes[k].x * asAverage[0].z + psAxes[k].y * asAverage[1].z + psAxes[k].z * asAverage[2].z) >> RASTER_AXIS_BITS);
		}
		psFrame = psLight->psFrameTowards;
		for (i = 0; i < psTextured->uiNumTowards; i++)
		{
			psTextured->asTowards[i].Init((psTextured->asTurn[0].x * psFrame[i].x.miRaw + psTextured->asTurn[1].x * psFrame[i].y.miRaw + psTextured->asTurn[2].x * psFrame[i].z.miRaw) >> RASTER_AXIS_BITS,
										  (psTextured->asTurn[0].y * psFrame[i].x.miRaw + psTextured->asTurn[1].y * psFrame[i].y.miRaw + psTextured->asTurn[2].y * psFrame[i].z.miRaw) >> RASTER_AXIS_BITS,
										  (psTextured->asTurn[0].z * psFrame[i].x.miRaw + psTextured->asTurn[1].z * psFrame[i].y.miRaw + psTextured->asTurn[2].z * psFrame[i].z.miRaw) >> RASTER_AXIS_BITS);
		}
		psTextured->psTowards = psTextured->asTowards;
	}

	psTextured->bTangent = psBump->psTangents != NULL;
	if (psTextured->bTangent)
	{
		for (j = 0; j < 3; j++)
		{
			psFrame = &psBump->psTangents[aiVertex[j]].sTangent;
			psTextured->aasFrames[j][0].Init(psFrame->x.miRaw, psFrame->y.miRaw, psFrame->z.miRaw);
			psFrame = &psBump->psTangents[aiVertex[j]].sDown;
			psTextured->aasFrames[j][1].Init(psFrame->x.miRaw, psFrame->y.miRaw, psFrame->z.miRaw);
			psFrame = &psBump->psVertices[aiVertex[j]].sNormal;
			psTextured->aasFrames[j][2].Init(psFrame->x.miRaw, psFrame->y.miRaw, psFrame->z.miRaw);
		}
	}

	psTextured->bAllLights = psLight->bAllLights;
	psTextured->uiLights = 0;
	psTextured->bLitByNormals = psTextured->uiNumTowards > 0;
	if (!psLight->bAllLights)
	{
		return;
	}
	for (j = 0; j < 3; j++)
	{
		psTextured->asCorners[j] = psLight->psMoved[aiVertex[j]];
	}
	sMin = psTextured->asCorners[0];
	sMax = sMin;
	for (j = 1; j < 3; j++)
	{
		Int32Vec3Minimize(&sMin, &sMin, &psTextured->asCorners[j]);
		Int32Vec3Maximize(&sMax, &sMax, &psTextured->asCorners[j]);
	}
	uiLights = psLight->uiPointLights;
	for (i = 0; uiLights != 0; i++, uiLights >>= 1)
	{
		if (uiLights & 1)
		{
			psPoint = psTextured->pcLights->masPoint.Get(i);
			iReach = psPoint->iReach;
			if (((int64)psPoint->sPosition.x + iReach > sMin.x) && ((int64)psPoint->sPosition.x - iReach < sMax.x) &&
				((int64)psPoint->sPosition.y + iReach > sMin.y) && ((int64)psPoint->sPosition.y - iReach < sMax.y) &&
				((int64)psPoint->sPosition.z + iReach > sMin.z) && ((int64)psPoint->sPosition.z - iReach < sMax.z))
			{
				psTextured->uiLights |= (uint64)1 << i;
			}
		}
	}
	psTextured->bLitByNormals |= psTextured->uiLights != 0;
}


//////////////////////////////////////////////////////////////////////////
//
// How far iPart is through iWhole, with 16 bits of fraction (both
// positive, iPart no more than iWhole).
//
//////////////////////////////////////////////////////////////////////////
static FORCE_INLINE int64 RasterFraction16(int64 iPart, int64 iWhole)
{
	if (iWhole <= 0)
	{
		return 0;
	}
	if ((iWhole >> 46) == 0)
	{
		return (iPart << 16) / iWhole;
	}
	return iPart / (iWhole >> 16);
}


//////////////////////////////////////////////////////////////////////////
//
// A bump texel's normal channel (0 at -1, 255 at 1) with 16 bits of
// fraction.
//
//////////////////////////////////////////////////////////////////////////
static FORCE_INLINE int64 RasterBumpChannel(uint32 uiByte)
{
	return (((int64)uiByte * 2 - 255) * 65793) >> 8;
}


//////////////////////////////////////////////////////////////////////////
//
// A tangent space pixel's normal turned into the mesh's space (16 bits of
// fraction) made a unit.  It is nearly one already (its texel's and its
// frame's rounding, its corners' frames interpolated): there, by two
// Newton steps for one over its length from one, a few multiplies, within
// a few parts in ten thousand; otherwise by its length, a square root and
// three divides.
//
//////////////////////////////////////////////////////////////////////////
static FORCE_INLINE void RasterBumpUnit(SInt64Vec3* psNormal, SInt64Vec3* psTurned)
{
	int64		iSquared;
	int64		iInverse;
	uint64		uiLength;

	//Its length squared, from 0.8 to 1.25.
	iSquared = Int64Vec3Dot(psTurned, psTurned) >> 16;
	if ((iSquared >= 52429) && (iSquared <= 81920))
	{
		iInverse = (3 * 65536 - iSquared) >> 1;
		iInverse = (iInverse * (3 * 65536 - ((iSquared * ((iInverse * iInverse) >> 16)) >> 16))) >> 17;
		psNormal->Init((psTurned->x * iInverse) >> 16, (psTurned->y * iInverse) >> 16, (psTurned->z * iInverse) >> 16);
		return;
	}

	uiLength = RasterSquareRoot((uint64)Int64Vec3Dot(psTurned, psTurned));
	if (uiLength > 0)
	{
		psNormal->Init((psTurned->x * 65536) / (int64)uiLength, (psTurned->y * 65536) / (int64)uiLength, (psTurned->z * 65536) / (int64)uiLength);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A bumped triangle that nothing lights by its normals (no lights far away
// and no point lights at each pixel that reach it) drawn as an unbumped
// one, its bump never sampled: its corners' shades (their point lights')
// with the ambient light added, which a bumped pixel adds.  Only if no
// corner is then brighter than the most, as a bumped pixel is clamped and
// an unbumped one isn't, so it draws the same bytes.
//
//////////////////////////////////////////////////////////////////////////
static FORCE_INLINE bool RasterBumpUnlit(SRasterTextured* psTextured)
{
	SRasterShade*	psAmbient;
	int				j;

	psAmbient = &psTextured->pcLights->msAmbient;
	for (j = 0; j < 3; j++)
	{
		if ((psTextured->aaiShade[j][0] + psAmbient->r > RASTER_MAX_SHADE) || (psTextured->aaiShade[j][1] + psAmbient->g > RASTER_MAX_SHADE) || (psTextured->aaiShade[j][2] + psAmbient->b > RASTER_MAX_SHADE))
		{
			return false;
		}
	}
	for (j = 0; j < 3; j++)
	{
		psTextured->aaiShade[j][0] += psAmbient->r;
		psTextured->aaiShade[j][1] += psAmbient->g;
		psTextured->aaiShade[j][2] += psAmbient->b;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A bumped pixel's shade: its point lights' (interpolated into aiShade)
// with the ambient light and the lights far away on uiTexel's normal (x in
// red, y in green, z in blue), each channel clamped.  The normal is in the
// mesh's space, or in tangent space: turned into the mesh's by the
// pixel's tangent space, its corners' across the triangle, and made a
// unit, as Mesh.frag makes it.  A back's is the opposite.
//
//////////////////////////////////////////////////////////////////////////
static FORCE_INLINE void RasterBumpPixelShade(SRasterTextured* psTextured, uint32 uiTexel, int32* aiShade, int64 iW0, int64 iW1, int64 iW2)
{
	SInt64Vec3					sNormal;
	SInt64Vec3					sTurned;
	SInt64Vec3					asFrame[3];
	SInt32Vec3					sPosition;
	SRasterShade				sShade;
	SRasterDirectionalLight*	psDirectional;
	int64						iDot;
	int64						iWeight1;
	int64						iWeight2;
	int64						iF1;
	int64						iF2;
	int64						iTotal;
	uint64						uiLights;
	size						i;
	int							k;
	int							iTurnShift;

	sNormal.Init(RasterBumpChannel((uiTexel >> 16) & 0xFF), RasterBumpChannel((uiTexel >> 8) & 0xFF), RasterBumpChannel(uiTexel & 0xFF));

	//The pixel's place across the triangle as its UV is (by depth with a perspective camera).
	iF1 = 0;
	iF2 = 0;
	if (psTextured->bTangent || (psTextured->uiLights != 0))
	{
		iWeight1 = iW1 * psTextured->aiUVDepth[1];
		iWeight2 = iW2 * psTextured->aiUVDepth[2];
		iTotal = iW0 * psTextured->aiUVDepth[0] + iWeight1 + iWeight2;
		iF1 = RasterFraction16(iWeight1, iTotal);
		iF2 = RasterFraction16(iWeight2, iTotal);
	}
	if (psTextured->bTangent)
	{
		for (k = 0; k < 3; k++)
		{
			asFrame[k].Init(psTextured->aasFrames[0][k].x + (((psTextured->aasFrames[1][k].x - psTextured->aasFrames[0][k].x) * iF1 + (psTextured->aasFrames[2][k].x - psTextured->aasFrames[0][k].x) * iF2) >> 16),
							psTextured->aasFrames[0][k].y + (((psTextured->aasFrames[1][k].y - psTextured->aasFrames[0][k].y) * iF1 + (psTextured->aasFrames[2][k].y - psTextured->aasFrames[0][k].y) * iF2) >> 16),
							psTextured->aasFrames[0][k].z + (((psTextured->aasFrames[1][k].z - psTextured->aasFrames[0][k].z) * iF1 + (psTextured->aasFrames[2][k].z - psTextured->aasFrames[0][k].z) * iF2) >> 16));
		}
		sTurned.Init((asFrame[0].x * sNormal.x + asFrame[1].x * sNormal.y + asFrame[2].x * sNormal.z) >> SRasterUnit::Bits,
					 (asFrame[0].y * sNormal.x + asFrame[1].y * sNormal.y + asFrame[2].y * sNormal.z) >> SRasterUnit::Bits,
					 (asFrame[0].z * sNormal.x + asFrame[1].z * sNormal.y + asFrame[2].z * sNormal.z) >> SRasterUnit::Bits);
		RasterBumpUnit(&sNormal, &sTurned);
	}
	if (psTextured->bBack)
	{
		sNormal.Init(-sNormal.x, -sNormal.y, -sNormal.z);
	}

	sShade = psTextured->pcLights->msAmbient;
	sShade.r += aiShade[0];
	sShade.g += aiShade[1];
	sShade.b += aiShade[2];
	for (i = 0; i < psTextured->uiNumTowards; i++)
	{
		iDot = Int64Vec3Dot(&sNormal, &psTextured->psTowards[i]);
		if (iDot > 0)
		{
			psDirectional = psTextured->pcLights->masDirectional.Get(i);
			RasterAddFacing(&sShade, iDot, &psDirectional->sAmount, 16 + SRasterUnit::Bits, false);
		}
	}

	//Every light: the normal turned into the lights' space, a unit as a vertex's is, and the pixel's place there.
	if (psTextured->uiLights != 0)
	{
		iTurnShift = RASTER_AXIS_BITS + 16 - SRasterUnit::Bits;
		sTurned.Init(Int64Vec3Dot(&sNormal, &psTextured->asTurn[0]) >> iTurnShift, Int64Vec3Dot(&sNormal, &psTextured->asTurn[1]) >> iTurnShift, Int64Vec3Dot(&sNormal, &psTextured->asTurn[2]) >> iTurnShift);
		sPosition.Init(psTextured->asCorners[0].x + (int32)((((int64)psTextured->asCorners[1].x - psTextured->asCorners[0].x) * iF1 + ((int64)psTextured->asCorners[2].x - psTextured->asCorners[0].x) * iF2) >> 16),
					   psTextured->asCorners[0].y + (int32)((((int64)psTextured->asCorners[1].y - psTextured->asCorners[0].y) * iF1 + ((int64)psTextured->asCorners[2].y - psTextured->asCorners[0].y) * iF2) >> 16),
					   psTextured->asCorners[0].z + (int32)((((int64)psTextured->asCorners[1].z - psTextured->asCorners[0].z) * iF1 + ((int64)psTextured->asCorners[2].z - psTextured->asCorners[0].z) * iF2) >> 16));
		uiLights = psTextured->uiLights;
		for (i = 0; uiLights != 0; i++, uiLights >>= 1)
		{
			if (uiLights & 1)
			{
				RasterPointShade(psTextured->pcLights->masPoint.Get(i), &sTurned, &sPosition, &sShade);
			}
		}
	}
	aiShade[0] = RasterClampShade(sShade.r);
	aiShade[1] = RasterClampShade(sShade.g);
	aiShade[2] = RasterClampShade(sShade.b);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void RasterTexturedInit(SRasterTextured* psTextured, SRasterScreenVertex* psA, SRasterScreenVertex* psB, SRasterScreenVertex* psC, SInt32Vec2* psUVA, SInt32Vec2* psUVB, SInt32Vec2* psUVC, SRasterEdge sArea, bool bPerspective, bool bGreyLights, CRasterTexture* pcTexture, SRasterBump* psBump, CRasterLights* pcLights, size uiNumTowards, CRasterVirtual* pcVirtual, uint32* puiWanted)
{
	int64	aiDU[2];
	int64	aiDV[2];
	int64	iCross;
	uint64	uiMaxDelta;
	uint64	uiMaxDepth;
	int32	iWeightBits;
	int32	iDepthShift;
	int32	iTextureWidth;
	int32	iTextureHeight;
	int32	iTextureLevels;
	int		i;

	psTextured->uiArea = (uint64)sArea.miRaw;
	psTextured->uiAreaInverse = 0;
	psTextured->iWeightShift = RasterBits(psTextured->uiArea) - 30;
	if (psTextured->iWeightShift < 0)
	{
		psTextured->iWeightShift = 0;
	}
	iWeightBits = RasterBits(psTextured->uiArea) - psTextured->iWeightShift;

	psTextured->aiDepth[0] = psA->iDepth;
	psTextured->aiDepth[1] = psB->iDepth;
	psTextured->aiDepth[2] = psC->iDepth;
	//With grey lights a vertex's shade is aiShade[0] alone.
	psTextured->bGrey = bGreyLights || (RasterIsGrey(psA) && RasterIsGrey(psB) && RasterIsGrey(psC));
	for (i = 0; i < (psTextured->bGrey ? 1 : 3); i++)
	{
		psTextured->aaiShade[0][i] = psA->aiShade[i];
		psTextured->aaiShade[1][i] = psB->aiShade[i];
		psTextured->aaiShade[2][i] = psC->aiShade[i];
	}
	psTextured->psBump = psBump;
	if (psBump)
	{
		RasterBumpShades(psTextured->aaiShade[0], psBump, psA);
		RasterBumpShades(psTextured->aaiShade[1], psBump, psB);
		RasterBumpShades(psTextured->aaiShade[2], psBump, psC);
		psTextured->bGrey = false;
		psTextured->pcLights = pcLights;
		psTextured->uiNumTowards = uiNumTowards;
		RasterBumpTriangle(psTextured, psBump, psA, psB, psC);
		if (!psTextured->bLitByNormals && RasterBumpUnlit(psTextured))
		{
			psTextured->psBump = NULL;
		}
	}

	psTextured->iU = psUVA->x;
	psTextured->iV = psUVA->y;
	aiDU[0] = (int64)psUVB->x - psUVA->x;
	aiDU[1] = (int64)psUVC->x - psUVA->x;
	aiDV[0] = (int64)psUVB->y - psUVA->y;
	aiDV[1] = (int64)psUVC->y - psUVA->y;
	uiMaxDelta = 0;
	for (i = 0; i < 2; i++)
	{
		uiMaxDelta |= (uint64)((aiDU[i] < 0) ? -aiDU[i] : aiDU[i]);
		uiMaxDelta |= (uint64)((aiDV[i] < 0) ? -aiDV[i] : aiDV[i]);
	}
	psTextured->bConstantUV = uiMaxDelta == 0;

	if (bPerspective)
	{
		psTextured->aiUVDepth[0] = psA->iDepth;
		psTextured->aiUVDepth[1] = psB->iDepth;
		psTextured->aiUVDepth[2] = psC->iDepth;
	}
	else
	{
		psTextured->aiUVDepth[0] = 1;
		psTextured->aiUVDepth[1] = 1;
		psTextured->aiUVDepth[2] = 1;
	}
	uiMaxDepth = (uint64)(psTextured->aiUVDepth[0] | psTextured->aiUVDepth[1] | psTextured->aiUVDepth[2]);

	//The weights add up to under 2^iWeightBits, so a weighted sum of depth times delta is under 2^62.
	iDepthShift = iWeightBits + RasterBits(uiMaxDepth) + RasterBits(uiMaxDelta) - 62;
	if (iDepthShift > 0)
	{
		for (i = 0; i < 3; i++)
		{
			psTextured->aiUVDepth[i] >>= iDepthShift;
		}
	}
	for (i = 0; i < 2; i++)
	{
		psTextured->aiDeltaU[i] = aiDU[i] * psTextured->aiUVDepth[i + 1];
		psTextured->aiDeltaV[i] = aiDV[i] * psTextured->aiUVDepth[i + 1];
	}

	//Twice its area in UV has RASTER_UV_BITS of fraction each way, on screen 4 (a subpixel's) each way.
	iCross = (aiDU[0] * aiDV[1]) - (aiDU[1] * aiDV[0]);
	psTextured->pcVirtual = pcVirtual;
	psTextured->puiWanted = puiWanted;
	iTextureWidth = (pcVirtual != NULL) ? pcVirtual->GetSize() : pcTexture->GetWidth();
	iTextureHeight = (pcVirtual != NULL) ? pcVirtual->GetSize() : pcTexture->GetHeight();
	iTextureLevels = (pcVirtual != NULL) ? pcVirtual->miLevels : pcTexture->NumLevels();
	psTextured->iLod = (RasterLog2((uint64)((iCross < 0) ? -iCross : iCross)) + RasterLog2((uint64)iTextureWidth) + RasterLog2((uint64)iTextureHeight) - ((2 * RASTER_UV_BITS) << RASTER_LOD_BITS)
						- (RasterLog2(psTextured->uiArea) - (8 << RASTER_LOD_BITS))) / 2;
	psTextured->bLodByDepth = bPerspective && (iTextureLevels > 1);
	if (psTextured->bLodByDepth)
	{
		psTextured->iLod += RasterLog2((uint64)(((int64)psA->iDepth + psB->iDepth + psC->iDepth) / 3));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The texel for UV (iU, iV) at a pixel iDepth deep, by eFilter.
//
//////////////////////////////////////////////////////////////////////////
static FORCE_INLINE uint32 RasterTexturedSample(SRasterTextured* psTextured, CRasterTexture* pcTexture, ERasterFilter eFilter, int64 iU, int64 iV, int32 iDepth, bool bNormals)
{
	int32	iLod;
	int32	iLevel;

	iLod = psTextured->iLod;
	if (psTextured->bLodByDepth)
	{
		iLod -= RasterLog2((uint64)((iDepth > 0) ? iDepth : 1));
	}
	if (psTextured->pcVirtual != NULL)
	{
		return psTextured->pcVirtual->Sample(iU, iV, iLod, eFilter, bNormals, bNormals ? NULL : psTextured->puiWanted);
	}
	if (eFilter == RF_Trilinear)
	{
		return pcTexture->SampleTrilinear(iU, iV, iLod);
	}
	iLevel = (iLod + (RASTER_LOD_ONE / 2)) >> RASTER_LOD_BITS;
	if (eFilter == RF_Bilinear)
	{
		return pcTexture->SampleBilinear(iU, iV, iLevel);
	}
	return pcTexture->SampleNearest(iU, iV, iLevel);
}


//////////////////////////////////////////////////////////////////////////
//
// The pixel with edge values s0, s1 and s2, its biases taken off, if it's in
// front of what's at *piDepth.
//
//////////////////////////////////////////////////////////////////////////
static FORCE_INLINE void RasterTexturedPixel(SRasterTextured* psTextured, CRasterTexture* pcTexture, ERasterFilter eFilter, uint32* puiPixel, int32* piDepth, SRasterEdge s0, SRasterEdge s1, SRasterEdge s2, uint32 uiColour, ERasterBlend eBlend)
{
	int64	iW0;
	int64	iW1;
	int64	iW2;
	uint64	uiSum;
	uint64	uiInverse;
	int64	iWeighted;
	int32	iDepth;
	int32	aiShade[3];
	int32	c;
	int32	iChannels;
	int64	iU;
	int64	iV;

	iW0 = s0.miRaw >> psTextured->iWeightShift;
	iW1 = s1.miRaw >> psTextured->iWeightShift;
	iW2 = s2.miRaw >> psTextured->iWeightShift;
	if (psTextured->iWeightShift == 0)
	{
		//Unshifted, they add up to the area exactly.
		if (psTextured->uiAreaInverse == 0)
		{
			psTextured->uiAreaInverse = RasterDivideInverse(psTextured->uiArea);
		}
		uiSum = psTextured->uiArea;
		uiInverse = psTextured->uiAreaInverse;
	}
	else
	{
		uiSum = (uint64)(iW0 + iW1 + iW2);
		uiInverse = RasterDivideInverse(uiSum);
	}

	iDepth = (int32)RasterDivideFloor(iW0 * psTextured->aiDepth[0] + iW1 * psTextured->aiDepth[1] + iW2 * psTextured->aiDepth[2], uiSum, uiInverse);
	if (iDepth <= *piDepth)
	{
		return;
	}
	iChannels = psTextured->bGrey ? 1 : 3;
	for (c = 0; c < iChannels; c++)
	{
		aiShade[c] = (int32)RasterDivideFloor(iW0 * psTextured->aaiShade[0][c] + iW1 * psTextured->aaiShade[1][c] + iW2 * psTextured->aaiShade[2][c], uiSum, uiInverse);
	}

	iU = psTextured->iU;
	iV = psTextured->iV;
	if (!psTextured->bConstantUV)
	{
		iWeighted = iW0 * psTextured->aiUVDepth[0] + iW1 * psTextured->aiUVDepth[1] + iW2 * psTextured->aiUVDepth[2];
		if (iWeighted > 0)
		{
			uiInverse = RasterDivideInverse((uint64)iWeighted);
			iU += RasterDivideFloor(iW1 * psTextured->aiDeltaU[0] + iW2 * psTextured->aiDeltaU[1], (uint64)iWeighted, uiInverse);
			iV += RasterDivideFloor(iW1 * psTextured->aiDeltaV[0] + iW2 * psTextured->aiDeltaV[1], (uint64)iWeighted, uiInverse);
		}
	}
	if (psTextured->psBump)
	{
		RasterBumpPixelShade(psTextured, RasterTexturedSample(psTextured, psTextured->psBump->pcBump, eFilter, iU, iV, iDepth + psTextured->iPush, true), aiShade, iW0, iW1, iW2);
	}
	RasterWriteShades(puiPixel, piDepth, iDepth, aiShade, psTextured->bGrey, RasterModulate(uiColour, RasterTexturedSample(psTextured, pcTexture, eFilter, iU, iV, iDepth + psTextured->iPush, false)), eBlend);
}


//////////////////////////////////////////////////////////////////////////
//
// As DrawTriangleRows, with uiColour times pcTexture's texel at each pixel
// (by meFilter, at the pixel's mip level).
// Each pixel is worked out from its weights: a textured pixel costs a divide
// for its UV anyway.  psUVA, psUVB and psUVC are its corners' UVs.  With
// psBump each pixel is lit by its bump texel's normal (RasterBumpPixelShade).
//
//////////////////////////////////////////////////////////////////////////
void CRasteriser::DrawTexturedTriangleRows(CRasterTarget* pcTarget, SRasterScreenVertex* psA, SRasterScreenVertex* psB, SRasterScreenVertex* psC, SInt32Vec2* psUVA, SInt32Vec2* psUVB, SInt32Vec2* psUVC, uint32 uiColour, CRasterTexture* pcTexture, ERasterBlend eBlend, SRasterBump* psBump, uint32* puiWanted, int32 iTop, int32 iBottom)
{
	SRasterScreenVertex*	psSwap;
	SInt32Vec2*				psSwapUV;
	SRasterEdge				sArea;
	SRasterTextured			sTextured;
	int32					iMinX;
	int32					iMaxX;
	int32					iMinY;
	int32					iMaxY;
	int32					iFirstX;
	int32					iLastX;
	int32					x;
	int32					y;
	SRasterEdges			sEdges;
	SRasterEdge				s0;
	SRasterEdge				s1;
	SRasterEdge				s2;
	uint32*					puiPixelRow;
	int32*					piDepthRow;
	uint64					auiStepInverse[3];
	bool					bWide;
	int						i;

	if ((psA->iDepth == 0) || (psB->iDepth == 0) || (psC->iDepth == 0))
	{
		return;
	}

	sArea = RasterEdge(&psA->sPosition, &psB->sPosition, psC->sPosition.x, psC->sPosition.y);
	if (sArea.miRaw == 0)
	{
		return;
	}
	if (sArea.miRaw < 0)
	{
		psSwap = psB;
		psB = psC;
		psC = psSwap;
		psSwapUV = psUVB;
		psUVB = psUVC;
		psUVC = psSwapUV;
		sArea = -sArea;
	}
	else if (mbCullBackFaces)
	{
		return;
	}

	if (!RasterTriangleBox(pcTarget, psA, psB, psC, iTop, iBottom, &iMinX, &iMinY, &iMaxX, &iMaxY))
	{
		return;
	}

	RasterEdgesInit(&sEdges, psA, psB, psC, iMinX, iMinY);

	RasterTexturedInit(&sTextured, psA, psB, psC, psUVA, psUVB, psUVC, sArea, mbPerspective, mbGreyLights, pcTexture, psBump, &mcLights, muiNumTowards, (pcTexture == NULL) ? mpcVirtual : NULL, puiWanted);
	sTextured.iPush = mbPushFaces ? FacePush(psA, psB, psC) : 0;
	for (i = 0; i < 3; i++)
	{
		sTextured.aiDepth[i] -= sTextured.iPush;
	}

	bWide = (iMaxX - iMinX) >= RASTER_WIDE_PIXELS;
	if (bWide)
	{
		RasterStepInverses(&sEdges, auiStepInverse);
	}

	puiPixelRow = &pcTarget->mpuiPixels[(lsize)iMinY * (lsize)pcTarget->miStride];
	piDepthRow = &pcTarget->mpiDepths[(lsize)iMinY * (lsize)pcTarget->miWidth];
	for (y = iMinY; y <= iMaxY; y++)
	{
		s0 = sEdges.sRow0;
		s1 = sEdges.sRow1;
		s2 = sEdges.sRow2;
		//noinspection DuplicatedCode: FillTriangleRows' too: a function for it costs up to 0.08% more instructions in the loops.
		iFirstX = iMinX;
		iLastX = iMaxX;
		if (bWide)
		{
			RasterEdgeSpan(s0, sEdges.sStepX0, auiStepInverse[0], iMinX, &iFirstX, &iLastX);
			RasterEdgeSpan(s1, sEdges.sStepX1, auiStepInverse[1], iMinX, &iFirstX, &iLastX);
			RasterEdgeSpan(s2, sEdges.sStepX2, auiStepInverse[2], iMinX, &iFirstX, &iLastX);
			if (iFirstX > iMinX)
			{
				s0 += SRasterEdge::FromRaw(sEdges.sStepX0.miRaw * (iFirstX - iMinX));
				s1 += SRasterEdge::FromRaw(sEdges.sStepX1.miRaw * (iFirstX - iMinX));
				s2 += SRasterEdge::FromRaw(sEdges.sStepX2.miRaw * (iFirstX - iMinX));
			}
		}
		for (x = iFirstX; x <= iLastX; x++)
		{
			if ((s0.miRaw | s1.miRaw | s2.miRaw) >= 0)
			{
				RasterTexturedPixel(&sTextured, pcTexture, meFilter, &puiPixelRow[x], &piDepthRow[x], s0 - sEdges.sBias0, s1 - sEdges.sBias1, s2 - sEdges.sBias2, uiColour, eBlend);
			}
			s0 += sEdges.sStepX0;
			s1 += sEdges.sStepX1;
			s2 += sEdges.sStepX2;
		}
		sEdges.sRow0 += sEdges.sStepY0;
		sEdges.sRow1 += sEdges.sStepY1;
		sEdges.sRow2 += sEdges.sStepY2;
		puiPixelRow += pcTarget->miStride;
		piDepthRow += pcTarget->miWidth;
	}
}

