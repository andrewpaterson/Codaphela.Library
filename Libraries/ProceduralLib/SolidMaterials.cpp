/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela ProceduralLib

Codaphela ProceduralLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela ProceduralLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela ProceduralLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "StandardLib/Objects.h"
#include "SolidAdjust.h"
#include "SolidBricks.h"
#include "SolidCavity.h"
#include "SolidCells.h"
#include "SolidFlat.h"
#include "SolidGradient.h"
#include "SolidMask.h"
#include "SolidMerge.h"
#include "SolidNoise.h"
#include "SolidRamp.h"
#include "SolidSlope.h"
#include "SolidWarp.h"
#include "SolidMaterials.h"
#include "TreeSpecies.h"


//////////////////////////////////////////////////////////////////////////
//
// A key of a colour, a height, and a highlight's strength and tightness.
//
//////////////////////////////////////////////////////////////////////////
static void SolidMaterialKey(Ptr<CSolidRamp> pRamp, float32 fValue, uint8 uiRed, uint8 uiGreen, uint8 uiBlue, float32 fHeight, float32 fShine, float32 fGloss)
{
	SSolidSample	sSample;

	sSample.Init(Set32BitColour(uiRed, uiGreen, uiBlue));
	sSample.fHeight = fHeight;
	sSample.fShine = fShine;
	sSample.fGloss = fGloss;
	pRamp->AddKey(fValue, &sSample);
}


//////////////////////////////////////////////////////////////////////////
//
// A ramp of pInput that is black up to fBlack and white from fWhite: a
// mask's amount, none of its second input before the one and all of it
// after the other (either way round).
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CSolidRamp> SolidMaterialWhere(ELifetime eLifetime, Ptr<CSolidTexture> pInput, float32 fBlack, float32 fWhite)
{
	Ptr<CSolidRamp>	pRamp;

	pRamp = OLMalloc<CSolidRamp>(eLifetime, pInput);
	pRamp->AddKey(fBlack, Set32BitColour((uint8)0, (uint8)0, (uint8)0));
	pRamp->AddKey(fWhite, Set32BitColour((uint8)255, (uint8)255, (uint8)255));
	return pRamp;
}


//////////////////////////////////////////////////////////////////////////
//
// A noise whose first octave's lumps are fScale across.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CSolidNoise> SolidMaterialNoise(ELifetime eLifetime, EFractalNoise eKind, size uiOctaves, uint32 uiSeed, float32 fScale)
{
	Ptr<CSolidNoise>	pNoise;

	pNoise = OLMalloc<CSolidNoise>(eLifetime, eKind, uiOctaves, uiSeed);
	pNoise->mfScale = fScale;
	return pNoise;
}


//////////////////////////////////////////////////////////////////////////
//
// Perlin's marble: bands (a wave along x, three to the unit) read where a
// noise has pushed the point about, so they fold into veins, then through
// a ramp that is pale for most of a band and dark only at its crest.  It's
// polished: flat, with a strong tight highlight.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSolidTexture> MakeSolidMarble(ELifetime eLifetime, uint32 uiSeed)
{
	Ptr<CSolidGradient>	pBands;
	Ptr<CSolidRamp>		pRamp;

	pBands = OLMalloc<CSolidGradient>(eLifetime, SG_Plane, SR_Wave);
	pBands->mfScale = 0.7f;
	pRamp = OLMalloc<CSolidRamp>(eLifetime, OLMalloc<CSolidWarp>(eLifetime, pBands, SolidMaterialNoise(eLifetime, FN_Sum, 5, uiSeed, 0.8f), 0.9f));
	SolidMaterialKey(pRamp, 0.00f, 244, 240, 232, 0.0f, 0.8f, 0.8f);
	SolidMaterialKey(pRamp, 0.55f, 232, 226, 216, 0.0f, 0.8f, 0.8f);
	SolidMaterialKey(pRamp, 0.80f, 176, 172, 176, 0.0f, 0.8f, 0.8f);
	SolidMaterialKey(pRamp, 0.93f, 96, 98, 112, 0.0f, 0.8f, 0.8f);
	SolidMaterialKey(pRamp, 1.00f, 52, 56, 72, 0.0f, 0.8f, 0.8f);
	return pRamp;
}


//////////////////////////////////////////////////////////////////////////
//
// Rings round the y axis, up, eight to the unit, each a saw: pale early wood
// darkening to a thin line of late wood, then pale again.  A broad noise
// wobbles them, as a tree's aren't circles, and a fine one multiplies in
// streaks of grain.  Late wood stands a little proud and shines less.
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: the material's colours, a line each.
Ptr<CSolidTexture> MakeSolidWood(ELifetime eLifetime, uint32 uiSeed)
{
	Ptr<CSolidGradient>	pRings;
	Ptr<CSolidRamp>		pRamp;
	Ptr<CSolidRamp>		pGrain;

	pRings = OLMalloc<CSolidGradient>(eLifetime, SG_Axis, SR_Saw);
	pRings->mfScale = 0.125f;
	pRamp = OLMalloc<CSolidRamp>(eLifetime, OLMalloc<CSolidWarp>(eLifetime, pRings, SolidMaterialNoise(eLifetime, FN_Sum, 3, uiSeed, 1.2f), 0.22f));
	SolidMaterialKey(pRamp, 0.00f, 206, 158, 98, 0.00f, 0.35f, 0.4f);
	SolidMaterialKey(pRamp, 0.60f, 188, 136, 78, 0.00f, 0.35f, 0.4f);
	SolidMaterialKey(pRamp, 0.90f, 138, 90, 46, 0.01f, 0.20f, 0.3f);
	SolidMaterialKey(pRamp, 1.00f, 112, 70, 34, 0.01f, 0.20f, 0.3f);

	pGrain = OLMalloc<CSolidRamp>(eLifetime, SolidMaterialNoise(eLifetime, FN_Sum, 3, uiSeed + 1, 0.04f));
	SolidMaterialKey(pGrain, 0.30f, 214, 204, 196, 1.0f, 1.0f, 1.0f);
	SolidMaterialKey(pGrain, 0.60f, 255, 255, 255, 1.0f, 1.0f, 1.0f);
	return OLMalloc<CSolidMerge>(eLifetime, SM_Multiply, pRamp, pGrain);
}


//////////////////////////////////////////////////////////////////////////
//
// Two rocks, each a noise through its own ramp of greys and browns, one
// or the other by cell (cells a third of a unit across, their edges a
// little soft), so it's in patches; then cracks, dark and sunk, where a
// second set of cells' edges are.  It's rough: its height follows the
// noise and it has almost no highlight.
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: the material's colours, a line each.
Ptr<CSolidTexture> MakeSolidStone(ELifetime eLifetime, uint32 uiSeed)
{
	Ptr<CSolidRamp>		pPale;
	Ptr<CSolidRamp>		pDark;
	Ptr<CSolidRamp>		pPatches;
	Ptr<CSolidRamp>		pCracks;
	Ptr<CSolidCells>	pCells;

	pPale = OLMalloc<CSolidRamp>(eLifetime, SolidMaterialNoise(eLifetime, FN_Sum, 6, uiSeed, 0.35f));
	SolidMaterialKey(pPale, 0.25f, 118, 112, 104, 0.00f, 0.05f, 0.1f);
	SolidMaterialKey(pPale, 0.75f, 196, 188, 172, 0.04f, 0.10f, 0.1f);

	pDark = OLMalloc<CSolidRamp>(eLifetime, SolidMaterialNoise(eLifetime, FN_Sum, 6, uiSeed + 1, 0.2f));
	SolidMaterialKey(pDark, 0.25f, 72, 66, 62, 0.00f, 0.05f, 0.1f);
	SolidMaterialKey(pDark, 0.75f, 142, 126, 108, 0.03f, 0.10f, 0.1f);

	pCells = OLMalloc<CSolidCells>(eLifetime, SC_Cell, uiSeed + 2);
	pCells->mfScale = 0.33f;
	pPatches = OLMalloc<CSolidRamp>(eLifetime, pCells);
	pPatches->AddKey(0.55f, Set32BitColour((uint8)0, (uint8)0, (uint8)0));
	pPatches->AddKey(0.65f, Set32BitColour((uint8)255, (uint8)255, (uint8)255));

	pCells = OLMalloc<CSolidCells>(eLifetime, SC_Edge, uiSeed + 3);
	pCells->mfScale = 0.6f;
	pCracks = OLMalloc<CSolidRamp>(eLifetime, OLMalloc<CSolidWarp>(eLifetime, pCells, SolidMaterialNoise(eLifetime, FN_Sum, 3, uiSeed + 4, 0.15f), 0.05f));
	SolidMaterialKey(pCracks, 0.000f, 70, 64, 60, 0.0f, 1.0f, 1.0f);
	SolidMaterialKey(pCracks, 0.045f, 255, 255, 255, 1.0f, 1.0f, 1.0f);

	return OLMalloc<CSolidMerge>(eLifetime, SM_Multiply, OLMalloc<CSolidMask>(eLifetime, pPale, pDark, pPatches), pCracks);
}


//////////////////////////////////////////////////////////////////////////
//
// Steel (even, bright, a strong tight highlight) and rust (a fine noise
// from dark brown to orange, raised, with no highlight), the rust where a
// ridged noise is high, so it spreads in branching patches with a narrow
// edge.
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: the material's colours, a line each.
Ptr<CSolidTexture> MakeSolidRust(ELifetime eLifetime, uint32 uiSeed)
{
	Ptr<CSolidRamp>	pSteel;
	Ptr<CSolidRamp>	pRust;
	Ptr<CSolidRamp>	pWhere;

	pSteel = OLMalloc<CSolidRamp>(eLifetime, SolidMaterialNoise(eLifetime, FN_Sum, 2, uiSeed, 0.5f));
	SolidMaterialKey(pSteel, 0.3f, 138, 144, 152, 0.0f, 0.9f, 0.7f);
	SolidMaterialKey(pSteel, 0.7f, 170, 176, 184, 0.0f, 0.9f, 0.7f);

	pRust = OLMalloc<CSolidRamp>(eLifetime, SolidMaterialNoise(eLifetime, FN_Sum, 5, uiSeed + 1, 0.12f));
	SolidMaterialKey(pRust, 0.25f, 74, 34, 20, 0.02f, 0.0f, 0.0f);
	SolidMaterialKey(pRust, 0.55f, 150, 72, 30, 0.04f, 0.0f, 0.0f);
	SolidMaterialKey(pRust, 0.80f, 204, 120, 52, 0.05f, 0.0f, 0.0f);

	pWhere = OLMalloc<CSolidRamp>(eLifetime, SolidMaterialNoise(eLifetime, FN_Ridged, 5, uiSeed + 2, 0.9f));
	pWhere->AddKey(0.62f, Set32BitColour((uint8)0, (uint8)0, (uint8)0));
	pWhere->AddKey(0.70f, Set32BitColour((uint8)255, (uint8)255, (uint8)255));

	return OLMalloc<CSolidMask>(eLifetime, pSteel, pRust, pWhere);
}


//////////////////////////////////////////////////////////////////////////
//
// Blocks with mortar between: pBlocks (each block's colour, from its own
// number) times a fine noise's grit where pInside says the point is more
// than fBevel inside a block, pMortar where it's in the mortar, and a
// blend of them across the bevel, so a block's edges slope down to it.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CSolidTexture> SolidMaterialBlocks(ELifetime eLifetime, Ptr<CSolidTexture> pBlocks, Ptr<CSolidTexture> pMortar, Ptr<CSolidTexture> pInside, float32 fBevel, uint32 uiSeed)
{
	Ptr<CSolidRamp>	pGrit;

	pGrit = OLMalloc<CSolidRamp>(eLifetime, SolidMaterialNoise(eLifetime, FN_Sum, 4, uiSeed, 0.03f));
	SolidMaterialKey(pGrit, 0.3f, 206, 200, 196, 1.0f, 1.0f, 1.0f);
	SolidMaterialKey(pGrit, 0.7f, 255, 255, 255, 1.0f, 1.0f, 1.0f);
	return OLMalloc<CSolidMask>(eLifetime, pMortar, OLMalloc<CSolidMerge>(eLifetime, SM_Multiply, pBlocks, pGrit), SolidMaterialWhere(eLifetime, pInside, 0.0f, fBevel));
}


//////////////////////////////////////////////////////////////////////////
//
// A wall in running bond.  A brick's red is its own, from dark to orange;
// the mortar is a pale gritty grey, lower than the bricks' faces.
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: the material's colours, a line each.
Ptr<CSolidTexture> MakeSolidBricks(ELifetime eLifetime, uint32 uiSeed)
{
	Ptr<CSolidRamp>	pBricks;
	Ptr<CSolidRamp>	pMortar;
	SFloat32Vec3	sSize;

	sSize.Init(0.3f, 0.1f, 0.15f);  //Long, high, deep.
	pBricks = OLMalloc<CSolidRamp>(eLifetime, OLMalloc<CSolidBricks>(eLifetime, SB_Brick, &sSize, 0.016f, 0.5f, uiSeed));
	SolidMaterialKey(pBricks, 0.0f, 124, 50, 38, 0.008f, 0.10f, 0.2f);
	SolidMaterialKey(pBricks, 0.5f, 162, 68, 46, 0.008f, 0.10f, 0.2f);
	SolidMaterialKey(pBricks, 1.0f, 190, 98, 62, 0.008f, 0.10f, 0.2f);

	pMortar = OLMalloc<CSolidRamp>(eLifetime, SolidMaterialNoise(eLifetime, FN_Sum, 3, uiSeed + 1, 0.02f));
	SolidMaterialKey(pMortar, 0.3f, 150, 146, 138, 0.000f, 0.0f, 0.0f);
	SolidMaterialKey(pMortar, 0.7f, 192, 188, 178, 0.002f, 0.0f, 0.0f);

	return SolidMaterialBlocks(eLifetime, pBricks, pMortar, OLMalloc<CSolidBricks>(eLifetime, SB_Inside, &sSize, 0.016f, 0.5f, uiSeed), 0.008f, uiSeed + 2);
}


//////////////////////////////////////////////////////////////////////////
//
// Tiles in a grid: cubes a quarter of a unit each way, so every face of a
// thing square to them is tiled.  Half are cream and half terracotta, by
// their own numbers (two keys at a half are the edge between), each a
// little lighter or darker; they're glazed, and the grout is dark.
//
//////////////////////////////////////////////////////////////////////////
//noinspection DuplicatedCode: the material's colours, a line each.
Ptr<CSolidTexture> MakeSolidTiles(ELifetime eLifetime, uint32 uiSeed)
{
	Ptr<CSolidRamp>	pTiles;
	Ptr<CSolidRamp>	pGrout;
	SFloat32Vec3	sSize;

	sSize.Init(0.25f, 0.25f, 0.25f);
	pTiles = OLMalloc<CSolidRamp>(eLifetime, OLMalloc<CSolidBricks>(eLifetime, SB_Brick, &sSize, 0.012f, 0.0f, uiSeed));
	SolidMaterialKey(pTiles, 0.0f, 214, 200, 172, 0.004f, 0.8f, 0.7f);
	SolidMaterialKey(pTiles, 0.5f, 238, 228, 204, 0.004f, 0.8f, 0.7f);
	SolidMaterialKey(pTiles, 0.5f, 156, 82, 54, 0.004f, 0.8f, 0.7f);
	SolidMaterialKey(pTiles, 1.0f, 192, 108, 70, 0.004f, 0.8f, 0.7f);

	pGrout = OLMalloc<CSolidRamp>(eLifetime, SolidMaterialNoise(eLifetime, FN_Sum, 3, uiSeed + 1, 0.02f));
	SolidMaterialKey(pGrout, 0.3f, 58, 56, 54, 0.0f, 0.0f, 0.0f);
	SolidMaterialKey(pGrout, 0.7f, 88, 84, 80, 0.0f, 0.0f, 0.0f);

	return SolidMaterialBlocks(eLifetime, pTiles, pGrout, OLMalloc<CSolidBricks>(eLifetime, SB_Inside, &sSize, 0.012f, 0.0f, uiSeed), 0.004f, uiSeed + 2);
}


static uint8 SolidMaterialShaded(uint8 uiChannel, float32 fShade) { return (uint8)((uiChannel * fShade > 255.0f) ? 255.0f : uiChannel * fShade); }


//////////////////////////////////////////////////////////////////////////
//
// A key of a colour from a table, lighter or darker by fShade.
//
//////////////////////////////////////////////////////////////////////////
static void SolidMaterialShade(Ptr<CSolidRamp> pRamp, float32 fValue, const SSolidShade* psShade, float32 fShade, float32 fHeight, float32 fShine, float32 fGloss)
{
	SolidMaterialKey(pRamp, fValue, SolidMaterialShaded(psShade->uiRed, fShade), SolidMaterialShaded(psShade->uiGreen, fShade), SolidMaterialShaded(psShade->uiBlue, fShade), fHeight, fShine, fGloss);
}


//////////////////////////////////////////////////////////////////////////
//
// A colour some of the way from one shade to another.
//
//////////////////////////////////////////////////////////////////////////
static SSolidShade SolidMaterialBetween(const SSolidShade* psFrom, const SSolidShade* psTo, float32 fShare)
{
	SSolidShade	sShade;

	sShade.uiRed = SolidMaterialShaded(psFrom->uiRed, 1.0f - fShare) + SolidMaterialShaded(psTo->uiRed, fShare);
	sShade.uiGreen = SolidMaterialShaded(psFrom->uiGreen, 1.0f - fShare) + SolidMaterialShaded(psTo->uiGreen, fShare);
	sShade.uiBlue = SolidMaterialShaded(psFrom->uiBlue, 1.0f - fShare) + SolidMaterialShaded(psTo->uiBlue, fShare);
	return sShade;
}


//////////////////////////////////////////////////////////////////////////
//
// A smooth bark's colours with a fine grain over them, and their edges
// bent by a noise.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CSolidTexture> SolidMaterialSmoothBark(ELifetime eLifetime, Ptr<CSolidTexture> pColours, float32 fSize, float32 fWander, uint32 uiSeed)
{
	Ptr<CSolidRamp>	pGrain;

	pGrain = OLMalloc<CSolidRamp>(eLifetime, SolidMaterialNoise(eLifetime, FN_Sum, 4, uiSeed + 1, fSize * 0.5f));
	SolidMaterialKey(pGrain, 0.30f, 196, 194, 188, 1.0f, 1.0f, 1.0f);
	SolidMaterialKey(pGrain, 0.65f, 255, 255, 255, 1.0f, 1.0f, 1.0f);
	return OLMalloc<CSolidMerge>(eLifetime, SM_Multiply, OLMalloc<CSolidWarp>(eLifetime, pColours, SolidMaterialNoise(eLifetime, FN_Sum, 4, uiSeed + 2, fSize * 1.2f), fWander), pGrain);
}


//////////////////////////////////////////////////////////////////////////
//
// Each cell is where a flake came off, all of it as long ago: a quarter of
// them are the oldest.  The two ages between are yellower than a blend of
// the others would be.  A flake is a step in the bark, lowest where it's
// freshest.
//
//////////////////////////////////////////////////////////////////////////
static Ptr<CSolidTexture> MakeSolidFlakingBark(ELifetime eLifetime, const SSolidBark* psBark, uint32 uiSeed)
{
	const SSolidBarkForm*	psForm;
	Ptr<CSolidCells>		pCells;
	Ptr<CSolidRamp>			pFlakes;
	SSolidShade				sOlder;
	SSolidShade				sNewer;

	psForm = psBark->psForm;
	sOlder = SolidMaterialBetween(&psBark->sFurrow, &psBark->sPlate, 0.42f);
	sNewer = SolidMaterialBetween(&psBark->sFurrow, &psBark->sPlate, 0.74f);
	sOlder.uiBlue = SolidMaterialShaded(sOlder.uiBlue, 0.88f);
	sNewer.uiBlue = SolidMaterialShaded(sNewer.uiBlue, 0.88f);

	pCells = OLMalloc<CSolidCells>(eLifetime, SC_Cell, uiSeed);
	pCells->mfScale = psForm->afSize[0];
	pFlakes = OLMalloc<CSolidRamp>(eLifetime, pCells);
	SolidMaterialShade(pFlakes, 0.00f, &psBark->sFurrow, 1.0f, psForm->fDepth, 0.05f, 0.1f);
	SolidMaterialShade(pFlakes, 0.24f, &psBark->sFurrow, 1.0f, psForm->fDepth, 0.05f, 0.1f);
	SolidMaterialShade(pFlakes, 0.24f, &sOlder, 1.0f, psForm->fDepth * 0.6f, 0.05f, 0.1f);
	SolidMaterialShade(pFlakes, 0.50f, &sOlder, 1.0f, psForm->fDepth * 0.6f, 0.05f, 0.1f);
	SolidMaterialShade(pFlakes, 0.50f, &sNewer, 1.0f, psForm->fDepth * 0.3f, 0.05f, 0.1f);
	SolidMaterialShade(pFlakes, 0.76f, &sNewer, 1.0f, psForm->fDepth * 0.3f, 0.05f, 0.1f);
	SolidMaterialShade(pFlakes, 0.76f, &psBark->sPlate, 1.0f, 0.0f, 0.05f, 0.1f);
	SolidMaterialShade(pFlakes, 1.00f, &psBark->sPlate, 1.0f, 0.0f, 0.05f, 0.1f);
	return SolidMaterialSmoothBark(eLifetime, pFlakes, psForm->afSize[0], psForm->fWander, uiSeed);
}


//////////////////////////////////////////////////////////////////////////
//
// Bricks for plates, as nothing else is longer one way than another: tall
// ones are an oak's ridges and flat ones a birch's marks.  All of it is
// bent by a noise, so no edge is straight.
//
// A plate slopes down to its furrows over a quarter of whichever is less,
// how far across it is or how high, so that a flat one has a middle.  A
// smooth bark's marks don't slope at all.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSolidTexture> MakeSolidBark(ELifetime eLifetime, const SSolidBark* psBark, uint32 uiSeed)
{
	const SSolidBarkForm*	psForm;
	Ptr<CSolidRamp>			pPlates;
	Ptr<CSolidRamp>			pFurrow;
	Ptr<CSolidTexture>		pBark;
	SFloat32Vec3			sSize;
	float32					fPlain;
	float32					fSlope;

	psForm = psBark->psForm;
	if (psForm->eKind == SBK_Flakes)
	{
		return MakeSolidFlakingBark(eLifetime, psBark, uiSeed);
	}

	sSize.Init(psForm->afSize[0], psForm->afSize[1], psForm->afSize[2]);
	pPlates = OLMalloc<CSolidRamp>(eLifetime, OLMalloc<CSolidBricks>(eLifetime, SB_Brick, &sSize, psForm->fFurrow, 0.5f, uiSeed));
	fPlain = 1.0f - psForm->fMarks;
	SolidMaterialShade(pPlates, 0.0f, &psBark->sPlate, 0.85f, psForm->fDepth, 0.05f, 0.1f);
	SolidMaterialShade(pPlates, fPlain, &psBark->sPlate, 1.1f, psForm->fDepth, 0.05f, 0.1f);
	if (psForm->fMarks > 0.0f)
	{
		SolidMaterialShade(pPlates, fPlain, &psBark->sFurrow, 1.0f, 0.0f, 0.0f, 0.0f);
		SolidMaterialShade(pPlates, 1.0f, &psBark->sFurrow, 1.0f, 0.0f, 0.0f, 0.0f);
	}

	if (psForm->eKind == SBK_Marks)
	{
		return SolidMaterialSmoothBark(eLifetime, pPlates, psForm->afSize[0], psForm->fWander, uiSeed);
	}

	pFurrow = OLMalloc<CSolidRamp>(eLifetime, SolidMaterialNoise(eLifetime, FN_Sum, 3, uiSeed + 1, 0.03f));
	SolidMaterialShade(pFurrow, 0.3f, &psBark->sFurrow, 0.8f, 0.0f, 0.0f, 0.0f);
	SolidMaterialShade(pFurrow, 0.7f, &psBark->sFurrow, 1.2f, 0.0f, 0.0f, 0.0f);

	fSlope = ((sSize.x < sSize.y) ? sSize.x : sSize.y) * 0.25f;
	pBark = SolidMaterialBlocks(eLifetime, pPlates, pFurrow, OLMalloc<CSolidBricks>(eLifetime, SB_Inside, &sSize, psForm->fFurrow, 0.5f, uiSeed), fSlope, uiSeed + 2);
	return OLMalloc<CSolidWarp>(eLifetime, pBark, SolidMaterialNoise(eLifetime, FN_Sum, 3, uiSeed + 3, psForm->afSize[0] * 3.0f), psForm->fWander);
}


//////////////////////////////////////////////////////////////////////////
//
// Its colour lighter and darker in patches, and its vein's in a line down
// its middle, where a wave along x is least.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSolidTexture> MakeSolidLeaf(ELifetime eLifetime, const SSolidLeaf* psLeaf, uint32 uiSeed)
{
	Ptr<CSolidGradient>	pAcross;
	Ptr<CSolidRamp>		pBlade;
	SSolidSample		sVein;

	pBlade = OLMalloc<CSolidRamp>(eLifetime, SolidMaterialNoise(eLifetime, FN_Sum, 4, uiSeed, 0.3f));
	SolidMaterialShade(pBlade, 0.3f, &psLeaf->sBlade, 0.8f, 0.0f, psLeaf->fShine, 0.3f);
	SolidMaterialShade(pBlade, 0.7f, &psLeaf->sBlade, 1.2f, 0.0f, psLeaf->fShine, 0.3f);

	sVein.Init(Set32BitColour(psLeaf->sVein.uiRed, psLeaf->sVein.uiGreen, psLeaf->sVein.uiBlue));
	sVein.fHeight = 0.004f;
	sVein.fShine = psLeaf->fShine;
	sVein.fGloss = 0.3f;
	pAcross = OLMalloc<CSolidGradient>(eLifetime, SG_Plane, SR_Wave);
	pAcross->mfScale = 2.0f;
	return OLMalloc<CSolidMask>(eLifetime, OLMalloc<CSolidFlat>(eLifetime, &sVein), pBlade, SolidMaterialWhere(eLifetime, pAcross, 0.008f, 0.03f));
}


Ptr<CSolidTexture> MakeSolidBark(ELifetime eLifetime, uint32 uiSeed) { return MakeSolidBark(eLifetime, &GetTreeSpecies(0)->sStem, uiSeed); }
Ptr<CSolidTexture> MakeSolidLeaf(ELifetime eLifetime, uint32 uiSeed) { return MakeSolidLeaf(eLifetime, &GetTreeSpecies(0)->sLeaf, uiSeed); }


//////////////////////////////////////////////////////////////////////////
//
// How hollowed or edged the shape is (a CSolidCavity reaching 0.15) with
// a noise added, so that what follows it has a ragged edge; then, over
// the material: itself paler and greyer where that's well past a half
// (worn edges), a dark earth where it's well under (dirt in the hollows),
// and a green moss where the surface faces up and a broad noise is high
// (in patches).  With no shape it's as if on something flat, until the
// cavity is given one.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSolidTexture> MakeSolidWeathered(ELifetime eLifetime, Ptr<CSolidTexture> pMaterial, Ptr<CShape> pShape, uint32 uiSeed)
{
	Ptr<CSolidTexture>	pCavity;
	Ptr<CSolidTexture>	pWeathered;
	Ptr<CSolidAdjust>	pWorn;
	Ptr<CSolidRamp>		pRagged;
	Ptr<CSolidRamp>		pDirt;
	Ptr<CSolidRamp>		pMoss;
	SSolidSample		sSample;

	pRagged = OLMalloc<CSolidRamp>(eLifetime, SolidMaterialNoise(eLifetime, FN_Sum, 4, uiSeed, 0.12f));
	sSample.InitValue(-0.12f);
	pRagged->AddKey(0.3f, &sSample);
	sSample.InitValue(0.12f);
	pRagged->AddKey(0.7f, &sSample);
	pCavity = OLMalloc<CSolidMerge>(eLifetime, SM_Add, OLMalloc<CSolidCavity>(eLifetime, pShape, 0.15f), pRagged);

	pWorn = OLMalloc<CSolidAdjust>(eLifetime, pMaterial);
	pWorn->mfSaturation = 0.5f;
	pWorn->mfBrightness = 0.22f;
	pWeathered = OLMalloc<CSolidMask>(eLifetime, pMaterial, pWorn, SolidMaterialWhere(eLifetime, pCavity, 0.62f, 0.8f));

	pDirt = OLMalloc<CSolidRamp>(eLifetime, SolidMaterialNoise(eLifetime, FN_Sum, 4, uiSeed + 1, 0.08f));
	SolidMaterialKey(pDirt, 0.3f, 40, 33, 26, 0.004f, 0.0f, 0.0f);
	SolidMaterialKey(pDirt, 0.7f, 76, 62, 46, 0.008f, 0.0f, 0.0f);
	pWeathered = OLMalloc<CSolidMask>(eLifetime, pWeathered, pDirt, SolidMaterialWhere(eLifetime, pCavity, 0.42f, 0.22f));

	pMoss = OLMalloc<CSolidRamp>(eLifetime, SolidMaterialNoise(eLifetime, FN_Sum, 5, uiSeed + 2, 0.06f));
	SolidMaterialKey(pMoss, 0.3f, 44, 72, 30, 0.006f, 0.0f, 0.0f);
	SolidMaterialKey(pMoss, 0.7f, 104, 136, 58, 0.016f, 0.0f, 0.0f);
	return OLMalloc<CSolidMask>(eLifetime, pWeathered, pMoss, OLMalloc<CSolidMerge>(eLifetime, SM_Multiply, SolidMaterialWhere(eLifetime, OLMalloc<CSolidSlope>(eLifetime), 0.72f, 0.9f), SolidMaterialWhere(eLifetime, SolidMaterialNoise(eLifetime, FN_Sum, 4, uiSeed + 3, 0.5f), 0.46f, 0.56f)));
}
