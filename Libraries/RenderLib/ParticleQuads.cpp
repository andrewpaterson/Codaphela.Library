/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela RenderLib

Codaphela RenderLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela RenderLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela RenderLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <math.h>
#include "SupportLib/Camera.h"
#include "SupportLib/ColourARGB32.h"
#include "SupportLib/Connection.h"
#include "SupportLib/Image.h"
#include "SupportLib/ImageChannel.h"
#include "StandardLib/Objects.h"
#include "ParticleQuads.h"


//A square's corners anticlockwise from the bottom left, seen from the eye: how far right and up of the middle each is, and
//its UV (v 0 the top of the image), and the square's two faces.
static const float32	gafParticleCornerRight[4] = { -1.0f, 1.0f, 1.0f, -1.0f };
static const float32	gafParticleCornerUp[4] = { -1.0f, -1.0f, 1.0f, 1.0f };
static const float32	gafParticleCornerU[4] = { 0.0f, 1.0f, 1.0f, 0.0f };
static const float32	gafParticleCornerV[4] = { 1.0f, 1.0f, 0.0f, 0.0f };
static const int		gaaiParticleFaces[2][3] = { { 0, 1, 2 }, { 0, 2, 3 } };


//////////////////////////////////////////////////////////////////////////
//
// A colour channel times an intensity, no more than one.
//
//////////////////////////////////////////////////////////////////////////
static float32 ParticleChannel(float32 fColour, float32 fIntensity)
{
	float32	f;

	f = fColour * fIntensity;
	if (f < 0.0f)
	{
		return 0.0f;
	}
	return (f > 1.0f) ? 1.0f : f;
}


//////////////////////////////////////////////////////////////////////////
//
// Particle uiParticle's colour times its intensity, white and one for a
// set that hasn't them.
//
//////////////////////////////////////////////////////////////////////////
static ARGB32 ParticleColour(CSceneParticles* pcParticles, lsize uiParticle)
{
	float32*	pfColour;
	float32		fIntensity;

	fIntensity = (pcParticles->mafIntensities.NumElements() > uiParticle) ? *pcParticles->mafIntensities.Get(uiParticle) : 1.0f;
	if (pcParticles->mafColours.NumElements() >= (uiParticle + 1) * 3)
	{
		pfColour = pcParticles->mafColours.Get(uiParticle * 3);
		return Set32BitColour(ParticleChannel(pfColour[0], fIntensity), ParticleChannel(pfColour[1], fIntensity), ParticleChannel(pfColour[2], fIntensity), 1.0f);
	}
	return Set32BitColour(ParticleChannel(1.0f, fIntensity), ParticleChannel(1.0f, fIntensity), ParticleChannel(1.0f, fIntensity), 1.0f);
}


//////////////////////////////////////////////////////////////////////////
//
// The UVs of particle uiParticle's four corners: its cell of the image, or
// all of it.
//
//////////////////////////////////////////////////////////////////////////
static void ParticleUVs(SFloat32Vec2* asUVs, CSceneParticles* pcParticles, lsize uiParticle)
{
	float32*	pfCell;
	int			k;

	if (pcParticles->mafCells.NumElements() >= (uiParticle + 1) * 4)
	{
		pfCell = pcParticles->mafCells.Get(uiParticle * 4);
		for (k = 0; k < 4; k++)
		{
			asUVs[k].Init(pfCell[0] + (pfCell[2] - pfCell[0]) * gafParticleCornerU[k], pfCell[1] + (pfCell[3] - pfCell[1]) * gafParticleCornerV[k]);
		}
	}
	else
	{
		for (k = 0; k < 4; k++)
		{
			asUVs[k].Init(gafParticleCornerU[k], gafParticleCornerV[k]);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The four corners of particle uiParticle's square, in the order the
// tables above have them.  MakeParticleQuads and MakeParticleCorners both
// place them here, so a mesh moved by the second is where the first would
// have made it.
//
//////////////////////////////////////////////////////////////////////////
static void ParticleCorners(SFloat32Vec3* asCorners, CSceneParticles* pcParticles, lsize uiParticle, SParticleView* psView)
{
	float32			fDepth;
	float32			fMin;
	float32			fRadius;
	float32*		pfPosition;
	SFloat32Vec3	sMiddle;
	SFloat32Vec3	sRight;
	SFloat32Vec3	sUp;
	int				k;

	pfPosition = pcParticles->mafPositions.Get(uiParticle * 3);
	sMiddle.Init(pfPosition[0], pfPosition[1], pfPosition[2]);
	fRadius = (pcParticles->mafRadii.NumElements() > uiParticle) ? *pcParticles->mafRadii.Get(uiParticle) : PARTICLE_DEFAULT_RADIUS;
	fDepth = (sMiddle.x - psView->sEye.x) * psView->sForward.x + (sMiddle.y - psView->sEye.y) * psView->sForward.y + (sMiddle.z - psView->sEye.z) * psView->sForward.z;
	fMin = fDepth * psView->fMinPerDepth * 0.5f;
	if (fRadius < fMin)
	{
		fRadius = fMin;
	}

	sRight = psView->sRight * fRadius;
	sUp = psView->sUp * fRadius;
	for (k = 0; k < 4; k++)
	{
		asCorners[k] = sMiddle + sRight * gafParticleCornerRight[k] + sUp * gafParticleCornerUp[k];
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void MakeParticleCorners(SFloat32Vec3* asCorners, CSceneParticles* pcParticles, SParticleView* psView)
{
	lsize	uiNumParticles;
	lsize	i;

	uiNumParticles = pcParticles->NumParticles();
	for (i = 0; i < uiNumParticles; i++)
	{
		ParticleCorners(&asCorners[i * 4], pcParticles, i, psView);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void MakeParticleLooks(ARGB32* auiColours, SFloat32Vec2* asUVs, CSceneParticles* pcParticles)
{
	lsize	uiNumParticles;
	lsize	i;
	ARGB32	uiColour;
	int		k;

	uiNumParticles = pcParticles->NumParticles();
	for (i = 0; i < uiNumParticles; i++)
	{
		if (auiColours != NULL)
		{
			uiColour = ParticleColour(pcParticles, i);
			for (k = 0; k < 4; k++)
			{
				auiColours[i * 4 + k] = uiColour;
			}
		}
		if (asUVs != NULL)
		{
			ParticleUVs(&asUVs[i * 4], pcParticles, i);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void MakeParticleQuads(CMesh* pcMesh, CSceneParticles* pcParticles, SParticleView* psView, Ptr<CMaterial> pMaterial)
{
	CMeshUVLayer*		pcLayer;
	SMeshUVFace*		psUVFace;
	SMeshFaceColour*	psColourFace;
	SFloat32Vec3		asCorners[4];
	SFloat32Vec2		asUVs[4];
	lsize				uiNumParticles;
	lsize				i;
	int					iCorner;
	int					iFace;
	int					k;
	CMFRet				r;

	pcMesh->mcUVs.mbInUse = true;
	pcMesh->mcUVs.AddLayer(pcMesh->GetConnectivity());
	pcMesh->mcColours.mbInUse = true;
	pcMesh->mcMaterials.mbInUse = true;
	pcMesh->mcMaterials.mapMaterials.Add(pMaterial);
	pcLayer = pcMesh->mcUVs.mcLayers.Get(0);

	uiNumParticles = pcParticles->NumParticles();
	for (i = 0; i < uiNumParticles; i++)
	{
		pcMesh->mcColours.mcColours.Add(ParticleColour(pcParticles, i));
		ParticleCorners(asCorners, pcParticles, i, psView);
		ParticleUVs(asUVs, pcParticles, i);
		iCorner = pcMesh->NumCorners();
		for (k = 0; k < 4; k++)
		{
			pcMesh->AddCorner(&asCorners[k]);
			*pcLayer->mcUVs.Add() = asUVs[k];
		}
		for (iFace = 0; iFace < 2; iFace++)
		{
			r = pcMesh->AddFace(iCorner + gaaiParticleFaces[iFace][0], iCorner + gaaiParticleFaces[iFace][1], iCorner + gaaiParticleFaces[iFace][2]);
			psUVFace = pcLayer->mcFaces.Get(r.miFirstFace);
			psColourFace = pcMesh->mcColours.mcFaces.Get(r.miFirstFace);
			for (k = 0; k < 3; k++)
			{
				psUVFace->aiUVs[k] = iCorner + gaaiParticleFaces[iFace][k];
				psColourFace->aiCornerColours[k] = (int)i;
			}
			pcMesh->mcMaterials.mcFaces.SetValue((size)r.miFirstFace, 0);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A pixel and a half at a depth of one, for a camera seeing fFOV radians
// across iWidth pixels.
//
//////////////////////////////////////////////////////////////////////////
static float32 ParticleMinPerDepth(float32 fFOV, int32 iWidth)
{
	if ((fFOV <= 0.0f) || (iWidth <= 0))
	{
		return 0.0f;
	}
	return 1.5f * 2.0f * tanf(fFOV * 0.5f) / (float32)iWidth;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SParticleView::Init(CCamera* pcCamera, int32 iWidth)
{
	SFloat4x4*	psCamera;

	psCamera = &pcCamera->mpConnection->msWorldMatrix;
	sRight.Init(psCamera->x.x, psCamera->x.y, psCamera->x.z);
	sUp.Init(psCamera->y.x, psCamera->y.y, psCamera->y.z);
	sRight.Normalize();
	sUp.Normalize();
	sEye.Init(psCamera->pos.x, psCamera->pos.y, psCamera->pos.z);
	sForward.Init(-psCamera->z.x, -psCamera->z.y, -psCamera->z.z);
	sForward.Normalize();
	fMinPerDepth = (pcCamera->meCameraType == CAT_Perspective) ? ParticleMinPerDepth(pcCamera->mfFOV, iWidth) : 0.0f;
}


//////////////////////////////////////////////////////////////////////////
//
// A texel's distance from the middle is from its centre, over the radius
// to the edge of the image.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMaterial> MakeParticleMaterial(ELifetime eLifetime, bool bGlow)
{
	Ptr<CMaterial>	pMaterial;
	Ptr<CImage>		pImage;
	uint8*			puiTexel;
	float32			fHalf;
	float32			fX;
	float32			fY;
	float32			fDistance;
	float32			fGlow;
	int				x;
	int				y;

	pImage = OLMalloc<CImage>(eLifetime, (uint32)PARTICLE_IMAGE_SIZE, (uint32)PARTICLE_IMAGE_SIZE, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, IMAGE_OPACITY, CHANNEL_STOP);
	puiTexel = (uint8*)pImage->GetData();
	fHalf = PARTICLE_IMAGE_SIZE * 0.5f;
	for (y = 0; y < PARTICLE_IMAGE_SIZE; y++)
	{
		for (x = 0; x < PARTICLE_IMAGE_SIZE; x++)
		{
			fX = ((float32)x + 0.5f - fHalf) / fHalf;
			fY = ((float32)y + 0.5f - fHalf) / fHalf;
			fDistance = sqrtf(fX * fX + fY * fY);
			if (bGlow)
			{
				fGlow = (fDistance < 1.0f) ? (1.0f - fDistance * fDistance) : 0.0f;
				fGlow *= fGlow;
				puiTexel[0] = (uint8)(fGlow * 255.0f + 0.5f);
				puiTexel[1] = puiTexel[0];
				puiTexel[2] = puiTexel[0];
				puiTexel[3] = 255;
			}
			else
			{
				puiTexel[0] = 255;
				puiTexel[1] = 255;
				puiTexel[2] = 255;
				puiTexel[3] = (fDistance < 1.0f) ? 255 : 0;
			}
			puiTexel += 4;
		}
	}

	pMaterial = OLMalloc<CMaterial>(eLifetime);
	pMaterial->mszName.Append(bGlow ? "ParticleGlow" : "ParticleDisc");
	pMaterial->msProperties.mcDiffuseColour.Init(1.0f, 1.0f, 1.0f, 1.0f);
	pMaterial->msProperties.meOpacity = bGlow ? MO_Additive : MO_Translucent;
	pMaterial->GetImage(MI_Diffuse)->mpImage = pImage;
	return pMaterial;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMaterial> GetParticleMaterial(CSceneParticles* pcParticles, Ptr<CMaterial>& pDisc, ELifetime eLifetime)
{
	if (pcParticles->mpMaterial.IsNotNull())
	{
		return pcParticles->mpMaterial;
	}
	if (pDisc.IsNull())
	{
		pDisc = MakeParticleMaterial(eLifetime, false);
	}
	return pDisc;
}

