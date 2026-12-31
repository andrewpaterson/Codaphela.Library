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
#include "StandardLib/ClassDefines.h"
#include "MeshGenerator.h"
#include "SolidStems.h"


#define SOLID_STEMS_SPREAD	20.0f	//How far apart stems are read, each way.
#define SOLID_STEMS_DOWN	(-0.9999f)


//What a random number is for (GeneratorRandom).
enum ESolidStemsRandom
{
	SSR_Apart = 1200,
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSolidStems::Init(Ptr<CSolidTexture> pTexture, Ptr<CShapeStems> pStems)
{
	PreInit();
	CSolidTexture::Init();
	mpTexture = pTexture;
	mpStems = pStems;
	PostInit();
}


void CSolidStems::Class(void)
{
	Transient();  //Made for one bake: never saved.
	CSolidTexture::Class();
	M_Pointer(mpTexture);
	M_Pointer(mpStems);
}


//////////////////////////////////////////////////////////////////////////
//
// The least turn that has the stem's way pointing up.  It's as smooth as
// the way is, but for a stem that points straight down.
//
//////////////////////////////////////////////////////////////////////////
static void TurnStemUp(SFloat32Vec3* psDest, SFloat32Vec3* psWay, SFloat32Vec3* psVector)
{
	SFloat32Vec3	sAbout;
	SFloat32Vec3	sAcross;

	if (psWay->y < SOLID_STEMS_DOWN)
	{
		psDest->Init(psVector->x, -psVector->y, -psVector->z);
		return;
	}
	sAbout.Init(-psWay->z, 0.0f, psWay->x);
	Float32Vec3Cross(&sAcross, &sAbout, psVector);
	*psDest = *psVector * psWay->y + sAcross + sAbout * (Float32Vec3Dot(&sAbout, psVector) / (1.0f + psWay->y));
}


void StandStemUp(SFloat32Vec3* psDest, SFloat32Vec3* psDestNormal, SShapeStemPlace* psPlace, SFloat32Vec3* psPosition, SFloat32Vec3* psNormal)
{
	SFloat32Vec3	sOffset;

	sOffset = *psPosition - psPlace->sCentre;
	TurnStemUp(psDest, &psPlace->sWay, &sOffset);
	psDest->x += GeneratorRandomBetween(-SOLID_STEMS_SPREAD, SOLID_STEMS_SPREAD, 0, SSR_Apart, psPlace->iStem, 0);
	psDest->y += psPlace->fAlong + GeneratorRandomBetween(-SOLID_STEMS_SPREAD, SOLID_STEMS_SPREAD, 0, SSR_Apart, psPlace->iStem, 1);
	psDest->z += GeneratorRandomBetween(-SOLID_STEMS_SPREAD, SOLID_STEMS_SPREAD, 0, SSR_Apart, psPlace->iStem, 2);
	TurnStemUp(psDestNormal, &psPlace->sWay, psNormal);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSolidStems::TextureSample(SFloat32Vec3* psPosition, SFloat32Vec3* psNormal, float32 fWidth, SSolidSample* psSample)
{
	SShapeStemPlace	asPlaces[SOLID_STEMS_PLACES];
	SSolidSample	sSample;
	SFloat32Vec3	sPlaced;
	SFloat32Vec3	sPlacedNormal;
	SFloat32Vec3	sPosition;
	SFloat32Vec3	sNormal;
	int32			iPlaces;
	int32			i;

	FromOwn(&sPlaced, &sPlacedNormal, psPosition, psNormal);
	iPlaces = mpStems->FindPlaces(&sPlaced, asPlaces, SOLID_STEMS_PLACES);
	if (iPlaces == 0)
	{
		mpTexture->Sample(psPosition, psNormal, fWidth, psSample);
		return;
	}
	for (i = 0; i < iPlaces; i++)
	{
		StandStemUp(&sPosition, &sNormal, &asPlaces[i], &sPlaced, &sPlacedNormal);
		sPosition /= mfScale;
		if (i == 0)
		{
			mpTexture->Sample(&sPosition, &sNormal, fWidth, psSample);
			continue;
		}
		mpTexture->Sample(&sPosition, &sNormal, fWidth, &sSample);
		psSample->Blend(&sSample, asPlaces[i].fShare);
	}
}

