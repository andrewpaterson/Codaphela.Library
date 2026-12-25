/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela VulkanLib

Codaphela VulkanLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela VulkanLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela VulkanLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <math.h>
#include <string.h>
#include "BaseLib/ArrayFloat32.h"
#include "BaseLib/Float4x4.h"
#include "StandardLib/ClassDefines.h"
#include "SupportLib/Instance.h"
#include "SupportLib/Light.h"
#include "RenderLib/CookedMesh.h"
#include "RenderLib/ParticleQuads.h"
#include "VulkanFrame.h"


//As CRasteriser shades: the most a shade can be, and its light when a scene has none, 64 ambient and 192 from over the viewer's
//shoulder, which is towards x, y and z on the screen in 16384ths (see CRasterLights::Default).  That's a little short of a unit,
//and as the rasteriser doesn't make it one neither is it here.
#define VULKAN_MAX_SHADE		256.0f
#define VULKAN_DEFAULT_AMBIENT	64.0f
#define VULKAN_DEFAULT_DIFFUSE	192.0f
#define VULKAN_DEFAULT_TOWARDS	4096.0f, 6144.0f, 14336.0f
#define VULKAN_DEFAULT_UNIT		16384.0f

//The room a set of lines' mesh is first made with.
#define VULKAN_FRAME_LEAST_RIBBONS	32

//A point light that never falls off reaches this far.
#define VULKAN_FOREVER			1.0e30f

//The ways a point light falls off, as the shader has them.
#define VULKAN_DECAY_NONE		0.0f
#define VULKAN_DECAY_LINEAR		1.0f
#define VULKAN_DECAY_SQUARE		2.0f


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVulkanFrame::Init(Ptr<CRenderScene> pRenderScene, Ptr<CCamera> pCamera)
{
	PreInit();

	mpRenderScene = pRenderScene;
	mpCamera = pCamera;
	masInstances.Init();
	mapMeshes.Init();
	mcHeld.Init();
	memset(&msData, 0, sizeof(msData));
	masPalette.Init();
	maoiMirrorReported.Init();
	mpParticleDisc = NULL;
	mapParticleMeshes.Init();
	mapParticleSets.Init();
	mapParticleMaterials.Init();
	masParticleCorners.Init();
	mauiParticleColours.Init();
	masParticleUVs.Init();
	mpVirtual = NULL;
	mbVirtualDrawn = false;
	miVirtualSlots = VULKAN_FRAME_VIRTUAL_SLOTS;
	miPagesAFrame = VULKAN_FRAME_PAGES_A_FRAME;
	mbVirtualDecoded = false;
	muiPagesLoaded = 0;
	mpcEncoder = NULL;
	mpLines = NULL;
	mapLineMeshes.Init();
	masTop.Init();
	msShading.Init();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVulkanFrame::Class(void)
{
	Transient();  //A frame being drawn: never saved.
	M_Pointer(mpRenderScene);
	M_Pointer(mpCamera);
	U_Unknown(CArrayVulkanFrameInstance, masInstances);
	M_Embedded(mapMeshes);
	U_Unknown(CHashSetVulkanRenderMesh, mcHeld);
	U_Data(SVulkanFrameData, msData);
	U_Unknown(CArrayFloat4x4, masPalette);
	U_Unknown(CArrayVulkanOIndex, maoiMirrorReported);
	M_Pointer(mpParticleDisc);
	M_Embedded(mapParticleMeshes);
	M_Embedded(mapParticleSets);
	M_Embedded(mapParticleMaterials);
	U_Unknown(CArrayFloat32Vec3, masParticleCorners);
	U_Unknown(CArrayParticleColours, mauiParticleColours);
	U_Unknown(CArrayParticleUVs, masParticleUVs);
	M_Pointer(mpVirtual);
	U_Bool(mbVirtualDrawn);
	U_Int32(miVirtualSlots);
	U_Int32(miPagesAFrame);
	U_Bool(mbVirtualDecoded);
	U_Size(muiPagesLoaded);
	U_Pointer(mpcEncoder);
	M_Pointer(mpLines);
	M_Embedded(mapLineMeshes);
	U_Unknown(CArrayVulkanFrameInstance, masTop);
	U_Unknown(SRenderShading, msShading);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CVulkanFrame::Free(void)
{
	if (mpcEncoder)
	{
		mpcEncoder->Kill();
		SafeFree(mpcEncoder);
	}
	masTop.Kill();
	mcHeld.Kill();
	masParticleUVs.Kill();
	mauiParticleColours.Kill();
	masParticleCorners.Kill();
	maoiMirrorReported.Kill();
	masPalette.Kill();
	masInstances.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The rows of a matrix's inverse transpose, which turn a normal as the
// matrix turns what it's on.
//
//////////////////////////////////////////////////////////////////////////
static void VulkanNormalRows(float32 fRows[3][4], SFloat4x4* psWorld)
{
	SFloat4x4	sInverse;
	float32*	pfInverse;
	int			i;
	int			k;

	Float4x4Inverse(&sInverse, NULL, psWorld);
	pfInverse = (float32*)&sInverse;
	for (i = 0; i < 3; i++)
	{
		for (k = 0; k < 3; k++)
		{
			fRows[i][k] = pfInverse[k * 4 + i];
		}
		fRows[i][3] = 0.0f;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanFrame::IsMirrorReported(OIndex oiInstanceMesh)
{
	size	i;

	for (i = 0; i < maoiMirrorReported.NumElements(); i++)
	{
		if (maoiMirrorReported.GetValue(i) == oiInstanceMesh)
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Its palette, added to the frame's, into a psInstance that's all 0.  False
// if it can't be posed: a connection missing, a matrix that mirrors, or no
// room in the palette.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanFrame::ExtractSkinned(CInstance* pcInstance, CInstanceMesh* pcInstanceMesh, CVulkanRenderMesh* pcMesh, SVulkanFrameInstance* psInstance)
{
	Ptr<CVulkanRenderer>	pRenderer;
	uint32					uiNumMatrices;
	uint32					i;

	uiNumMatrices = pcMesh->NumMatrices();
	if (!pcInstanceMesh->GetPalette(&masPalette) || (masPalette.NumElements() < uiNumMatrices))
	{
		return false;
	}
	for (i = 0; i < uiNumMatrices; i++)
	{
		if (masPalette.Get(i)->Determinant() < 0.0f)
		{
			if (!IsMirrorReported(pcInstanceMesh->GetIndex()))
			{
				pcInstanceMesh->LogMirrored(pcInstance, i);
				maoiMirrorReported.Add(pcInstanceMesh->GetIndex());
			}
			return false;
		}
	}

	pRenderer = mpRenderScene->GetRenderer();
	if (!pRenderer->AddPalette((float32*)masPalette.GetData(), uiNumMatrices, &psInstance->uiPaletteOffset))
	{
		return false;
	}
	psInstance->sDraw.aafNormal[0][3] = 1.0f;
	psInstance->hSkin = pcMesh->GetSkin();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A rigid mesh is placed by its one connection, and a skinned one posed by
// its connections.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanFrame::ExtractInstances(void)
{
	Ptr<CScene>				pScene;
	Ptr<CInstance>			pInstance;
	Ptr<CInstanceMesh>		pInstanceMesh;
	Ptr<CVulkanRenderMesh>	pRenderMesh;
	Ptr<CVulkanRenderer>	pRenderer;
	SVulkanFrameInstance	sInstance;
	SFloat4x4*				psWorld;
	size					i;
	size					j;

	masInstances.ReInit();
	mapMeshes.RemoveAll();
	mcHeld.ReInit();
	pRenderer = mpRenderScene->GetRenderer();
	pRenderer->ClearPalette();
	pScene = mpRenderScene->GetScene();
	for (i = 0; i < pScene->mapInstances.NumElements(); i++)
	{
		pInstance = pScene->mapInstances.Get(i);
		if (!pInstance->IsShown())
		{
			continue;
		}
		for (j = 0; j < pInstance->mapMeshes.NumElements(); j++)
		{
			pInstanceMesh = pInstance->mapMeshes.Get(j);
			if (pInstanceMesh->mpEditor.IsNull() || (pInstanceMesh->mapConnections.NumElements() == 0))
			{
				continue;
			}
			pRenderMesh = mpRenderScene->GetInstanceMesh(&pInstanceMesh);
			if (pRenderMesh.IsNull() || !pRenderMesh->IsDrawable())
			{
				continue;
			}

			memset(&sInstance, 0, sizeof(sInstance));
			sInstance.pcMesh = &pRenderMesh;
			if (pRenderMesh->IsSkinned())
			{
				if (!ExtractSkinned(&pInstance, &pInstanceMesh, &pRenderMesh, &sInstance))
				{
					continue;
				}
			}
			else if (pInstanceMesh->mpEditor->mpMesh->mcSkin.InUse())
			{
				continue;
			}
			else
			{
				psWorld = &pInstanceMesh->mapConnections.Get(0)->msWorldMatrix;
				memcpy(sInstance.sDraw.afWorld, psWorld, sizeof(sInstance.sDraw.afWorld));
				VulkanNormalRows(sInstance.sDraw.aafNormal, psWorld);
				sInstance.bMirrored = psWorld->Determinant() < 0.0f;
			}
			sInstance.bUnlit = msShading.eShading != RSH_Shaded;
			sInstance.bEdgesOnly = !msShading.HasFaces();
			sInstance.bEdges = msShading.HasEdges();
			if (sInstance.bEdges)
			{
				sInstance.uiEdgeColour = msShading.EdgeColour(&pInstanceMesh);
			}
			Hold(pRenderMesh);
			masInstances.Add(&sInstance);
		}
	}
}


//pRenderMesh stays while the frame is drawn.
void CVulkanFrame::Hold(Ptr<CVulkanRenderMesh>& pRenderMesh)
{
	CVulkanRenderMesh*	pcRenderMesh;

	pcRenderMesh = &pRenderMesh;
	if (mcHeld.Add(&pcRenderMesh))
	{
		mapMeshes.Add(pRenderMesh);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Set uiSet's mesh, pcParticles as squares facing the camera: the one kept
// from an earlier frame with its corners moved, or made again if it was of
// another set, material or number of particles, or there was none.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CVulkanRenderMesh> CVulkanFrame::GetParticleMesh(size uiSet, CSceneParticles* pcParticles, Ptr<CMaterial> pMaterial, SFloat32Vec3* psRight, SFloat32Vec3* psUp, SFloat32Vec3* psEye, SFloat32Vec3* psForward, float32 fMinPerDepth)
{
	Ptr<CVulkanRenderMesh>	pRenderMesh;
	Ptr<CMesh>				pMesh;
	Ptr<CCookedMesh>		pCooked;
	size					uiNumCorners;

	uiNumCorners = (size)pcParticles->NumParticles() * 4;
	pRenderMesh = mapParticleMeshes.Get(uiSet);
	if (pRenderMesh.IsNotNull() && (&mapParticleSets.Get(uiSet) == pcParticles) && (&mapParticleMaterials.Get(uiSet) == &pMaterial) && (pRenderMesh->NumCorners() == uiNumCorners))
	{
		masParticleCorners.Resize(uiNumCorners);
		mauiParticleColours.Resize(uiNumCorners);
		masParticleUVs.Resize(uiNumCorners);
		MakeParticleCorners(masParticleCorners.GetData(), pcParticles, psRight, psUp, psEye, psForward, fMinPerDepth);
		MakeParticleLooks(mauiParticleColours.GetData(), masParticleUVs.GetData(), pcParticles);
		if (pRenderMesh->MoveCorners(masParticleCorners.GetData(), uiNumCorners) &&
			pRenderMesh->RecolourCorners(mauiParticleColours.GetData(), masParticleUVs.GetData(), uiNumCorners))
		{
			return pRenderMesh;
		}
	}

	pMesh = OLMalloc<CMesh>(Lifetime());
	MakeParticleQuads(&pMesh, pcParticles, psRight, psUp, pMaterial, psEye, psForward, fMinPerDepth);
	pCooked = OTMalloc<CCookedMesh>();
	pCooked->Cook(&pMesh);
	pRenderMesh = OTMalloc<CVulkanRenderMesh>(mpRenderScene->GetRenderer(), &pCooked);
	pRenderMesh->KeepCorners(&pCooked, (size)pMesh->NumCorners());
	mapParticleMeshes.Set(uiSet, pRenderMesh);
	mapParticleSets.Set(uiSet, mpRenderScene->GetScene()->mapParticles.Get(uiSet));
	mapParticleMaterials.Set(uiSet, pMaterial);
	return pRenderMesh;
}


//////////////////////////////////////////////////////////////////////////
//
// Each set of particles as squares facing the camera (GetParticleMesh),
// drawn unlit where they are in the world, as CRasterFrame draws them.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanFrame::ExtractParticles(int32 iWidth)
{
	Ptr<CScene>				pScene;
	Ptr<CSceneParticles>	pParticles;
	Ptr<CMaterial>			pMaterial;
	Ptr<CVulkanRenderMesh>	pRenderMesh;
	Ptr<CVulkanRenderMesh>	pNoMesh;
	Ptr<CSceneParticles>	pNoSet;
	Ptr<CMaterial>			pNoMaterial;
	SVulkanFrameInstance	sInstance;
	SFloat4x4*				psCamera;
	SFloat4x4				sIdentity;
	SFloat32Vec3			sRight;
	SFloat32Vec3			sUp;
	SFloat32Vec3			sEye;
	SFloat32Vec3			sForward;
	float32					fMinPerDepth;
	size					i;

	pScene = mpRenderScene->GetScene();
	if ((pScene->mapParticles.NumElements() == 0) || mpCamera.IsNull() || mpCamera->mpConnection.IsNull())
	{
		return;
	}

	//The kept meshes, one for each set.
	while (mapParticleMeshes.NumElements() < pScene->mapParticles.NumElements())
	{
		mapParticleMeshes.Add(pNoMesh);
		mapParticleSets.Add(pNoSet);
		mapParticleMaterials.Add(pNoMaterial);
	}
	while (mapParticleMeshes.NumElements() > pScene->mapParticles.NumElements())
	{
		mapParticleMeshes.RemoveAt(mapParticleMeshes.NumElements() - 1);
		mapParticleSets.RemoveAt(mapParticleSets.NumElements() - 1);
		mapParticleMaterials.RemoveAt(mapParticleMaterials.NumElements() - 1);
	}

	psCamera = &mpCamera->mpConnection->msWorldMatrix;
	sRight.Init(psCamera->x.x, psCamera->x.y, psCamera->x.z);
	sUp.Init(psCamera->y.x, psCamera->y.y, psCamera->y.z);
	sRight.Normalize();
	sUp.Normalize();
	sEye.Init(psCamera->pos.x, psCamera->pos.y, psCamera->pos.z);
	sForward.Init(-psCamera->z.x, -psCamera->z.y, -psCamera->z.z);
	sForward.Normalize();
	fMinPerDepth = (mpCamera->meCameraType == CAT_Perspective) ? ParticleMinPerDepth(mpCamera->mfFOV, iWidth) : 0.0f;
	sIdentity.Identity();
	for (i = 0; i < pScene->mapParticles.NumElements(); i++)
	{
		pParticles = pScene->mapParticles.Get(i);
		if (pParticles->NumParticles() == 0)
		{
			continue;
		}
		pMaterial = pParticles->mpMaterial;
		if (pMaterial.IsNull())
		{
			if (mpParticleDisc.IsNull())
			{
				mpParticleDisc = MakeParticleMaterial(Lifetime(), false);
			}
			pMaterial = mpParticleDisc;
		}

		pRenderMesh = GetParticleMesh(i, &pParticles, pMaterial, &sRight, &sUp, &sEye, &sForward, fMinPerDepth);
		if (!pRenderMesh->IsDrawable())
		{
			continue;
		}

		memset(&sInstance, 0, sizeof(sInstance));
		sInstance.pcMesh = &pRenderMesh;
		memcpy(sInstance.sDraw.afWorld, &sIdentity, sizeof(sInstance.sDraw.afWorld));
		VulkanNormalRows(sInstance.sDraw.aafNormal, &sIdentity);
		sInstance.bUnlit = true;
		mapMeshes.Add(pRenderMesh);
		masInstances.Add(&sInstance);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever draws the frame's lines, theirs to change between frames, NULL
// for none.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanFrame::SetLines(Ptr<CArrayRenderLines> pLines)
{
	mpLines = pLines;
}


void CVulkanFrame::SetShading(SRenderShading* psShading) { msShading = *psShading; }


//////////////////////////////////////////////////////////////////////////
//
// Each set of lines' ribbons in view, drawn unlit where they are in the
// world, as CRasterFrame draws them.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanFrame::ExtractLines(int32 iWidth, int32 iHeight)
{
	Ptr<CRenderLines>		pLines;
	Ptr<CVulkanRenderMesh>	pRenderMesh;
	SVulkanFrameInstance	sInstance;
	SRenderLinesView		sView;
	SFloat4x4				sIdentity;
	size					uiNumRibbons;
	size					i;

	masTop.ReInit();
	if (mpLines.IsNull() || !sView.Init(&mpCamera, iWidth, iHeight))
	{
		return;
	}

	sIdentity.Identity();
	while (mapLineMeshes.NumElements() < mpLines->NumElements())
	{
		mapLineMeshes.Add(pRenderMesh);
	}
	while (mapLineMeshes.NumElements() > mpLines->NumElements())
	{
		mapLineMeshes.RemoveAt(mapLineMeshes.NumElements() - 1);
	}
	for (i = 0; i < mpLines->NumElements(); i++)
	{
		pLines = mpLines->Get(i);
		if (!pLines->IsShown())
		{
			continue;
		}
		uiNumRibbons = pLines->MakeRibbons(&masParticleCorners, &mauiParticleColours, &sView);
		if (uiNumRibbons == 0)
		{
			continue;
		}
		pRenderMesh = GetLineMesh(i, uiNumRibbons);
		if (pRenderMesh.IsNull())
		{
			continue;
		}

		memset(&sInstance, 0, sizeof(sInstance));
		sInstance.pcMesh = &pRenderMesh;
		memcpy(sInstance.sDraw.afWorld, &sIdentity, sizeof(sInstance.sDraw.afWorld));
		VulkanNormalRows(sInstance.sDraw.aafNormal, &sIdentity);
		sInstance.bUnlit = true;
		(pLines->IsOnTop() ? &masTop : &masInstances)->Add(&sInstance);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Set uiSet's mesh, its first uiNumRibbons ribbons moved to the corners
// just found and the only ones drawn: the one kept, or one with twice the
// room if they don't fit it.  NULL if it can't be made or moved.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CVulkanRenderMesh> CVulkanFrame::GetLineMesh(size uiSet, size uiNumRibbons)
{
	Ptr<CVulkanRenderMesh>	pRenderMesh;
	Ptr<CCookedMesh>		pCooked;
	size					uiRoom;
	size					i;

	pRenderMesh = mapLineMeshes.Get(uiSet);
	uiRoom = pRenderMesh.IsNull() ? VULKAN_FRAME_LEAST_RIBBONS : (pRenderMesh->NumCorners() / 4);
	if (pRenderMesh.IsNull() || (uiRoom < uiNumRibbons))
	{
		while (uiRoom < uiNumRibbons)
		{
			uiRoom *= 2;
		}
		pCooked = OTMalloc<CCookedMesh>();
		CookLineRibbons(&pCooked, uiRoom);
		pRenderMesh = OTMalloc<CVulkanRenderMesh>(mpRenderScene->GetRenderer(), &pCooked);
		pRenderMesh->KeepCorners(&pCooked, uiRoom * 4);
		mapLineMeshes.Set(uiSet, pRenderMesh);
	}

	//The rest of its corners are moved too, somewhere: their ribbons aren't drawn.
	masParticleCorners.Resize(uiRoom * 4);
	mauiParticleColours.Resize(uiRoom * 4);
	for (i = uiNumRibbons * 4; i < uiRoom * 4; i++)
	{
		*masParticleCorners.Get(i) = *masParticleCorners.Get(0);
		mauiParticleColours.SetValue(i, 0);
	}
	if (!pRenderMesh->MoveCorners(masParticleCorners.GetData(), uiRoom * 4) ||
		!pRenderMesh->RecolourCorners(mauiParticleColours.GetData(), NULL, uiRoom * 4))
	{
		return Ptr<CVulkanRenderMesh>();
	}
	pRenderMesh->GetSubmesh(0)->uiNumIndices = (uint32)(uiNumRibbons * 6);
	return pRenderMesh;
}


//////////////////////////////////////////////////////////////////////////
//
// The view is the camera's world matrix's inverse.  The projection's y is
// down the screen, and its depth 0 at the near plane and 1 at the far, as
// Vulkan has them.  Vectors are on the left.
//
// An edge is nearer by RENDER_EDGE_PIXELS pixels' width where it is, which
// is more the farther it is in perspective: that much of the distance is
// the same amount of clip z wherever it is.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanFrame::ExtractCamera(int32 iWidth, int32 iHeight)
{
	Ptr<CConnection>	pConnection;
	SFloat4x4			sView;
	SFloat4x4			sProjection;
	SFloat4x4			sViewProjection;
	float32				fAcross;
	float32				fNearer;
	float32				fNear;
	float32				fFar;

	if (mpCamera.IsNull() || mpCamera->mpConnection.IsNull())
	{
		return false;
	}
	pConnection = mpCamera->mpConnection;
	Float4x4Inverse(&sView, NULL, &pConnection->msWorldMatrix);

	fNear = mpCamera->mfNear;
	fFar = mpCamera->mfFar;
	memset(&sProjection, 0, sizeof(sProjection));
	if (mpCamera->IsFlat())
	{
		fAcross = 2.0f / mpCamera->mfWidth;
		sProjection.z.z = 1.0f / (fNear - fFar);
		sProjection.pos.z = fNear / (fNear - fFar);
		sProjection.pos.w = 1.0f;
	}
	else
	{
		fAcross = 1.0f / tanf(mpCamera->mfFOV * 0.5f);
		sProjection.z.z = fFar / (fNear - fFar);
		sProjection.z.w = -1.0f;
		sProjection.pos.z = fNear * fFar / (fNear - fFar);
	}
	fNearer = (float32)RENDER_EDGE_PIXELS * 2.0f / (fAcross * (float32)iWidth);
	msData.afLights[0] = fNearer * (mpCamera->IsFlat() ? sProjection.z.z : sProjection.pos.z);
	sProjection.x.x = fAcross;
	sProjection.y.y = -fAcross * (float32)iWidth / (float32)iHeight;

	Float4x4Multiply(&sViewProjection, &sView, &sProjection);
	memcpy(msData.afViewProjection, &sViewProjection, sizeof(msData.afViewProjection));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What a point light falls off by, and how far it reaches before what it
// adds is less than a shade, as CRasterLights works it out, or its range if
// that's nearer.
//
//////////////////////////////////////////////////////////////////////////
static void VulkanPointLight(float32* pafLight, CLight* pcLight, SFloat4x4* psWorld, float32* pafAmount)
{
	float32	fAmount;
	float32	fLength;
	float32	fStart;
	float32	fReach;
	float32	fDecay;

	fAmount = fmaxf(pafAmount[0], fmaxf(pafAmount[1], pafAmount[2]));
	fStart = (pcLight->mfDecayStart > 0.0f) ? pcLight->mfDecayStart : 1.0e-6f;
	if (pcLight->meDecay == LDT_Linear)
	{
		fDecay = VULKAN_DECAY_LINEAR;
		fReach = fAmount * fStart;
	}
	else if (pcLight->meDecay == LDT_Square)
	{
		fDecay = VULKAN_DECAY_SQUARE;
		fReach = fStart * (floorf(sqrtf(fAmount)) + 1.0f);
	}
	else
	{
		fDecay = VULKAN_DECAY_NONE;
		fReach = VULKAN_FOREVER;
	}
	if ((pcLight->mfRange > 0.0f) && (pcLight->mfRange < fReach))
	{
		fReach = pcLight->mfRange;
	}

	pafLight[0] = psWorld->pos.x;
	pafLight[1] = psWorld->pos.y;
	pafLight[2] = psWorld->pos.z;
	pafLight[3] = fAmount;
	pafLight[4] = fStart;
	pafLight[5] = fReach;
	pafLight[6] = fDecay;
	pafLight[7] = 0.0f;
	pafLight[8] = pafAmount[0];
	pafLight[9] = pafAmount[1];
	pafLight[10] = pafAmount[2];
	pafLight[11] = 0.0f;

	//A spot with a cone shines along its -z.
	pafLight[12] = 0.0f;
	pafLight[13] = 0.0f;
	pafLight[14] = 0.0f;
	pafLight[15] = 0.0f;
	fLength = sqrtf(psWorld->z.x * psWorld->z.x + psWorld->z.y * psWorld->z.y + psWorld->z.z * psWorld->z.z);
	if (pcLight->HasCone() && (fLength > 0.0f))
	{
		pafLight[7] = cosf(fminf(pcLight->mfConeInner, pcLight->mfConeOuter));
		pafLight[11] = cosf(pcLight->mfConeOuter);
		pafLight[12] = -psWorld->z.x / fLength;
		pafLight[13] = -psWorld->z.y / fLength;
		pafLight[14] = -psWorld->z.z / fLength;
		pafLight[15] = 1.0f;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A unit towards a light far away, and its amount of red, green and blue.
//
//////////////////////////////////////////////////////////////////////////
static void VulkanDirectionalLight(float32* pafLight, float32 x, float32 y, float32 z, float32* pafAmount)
{
	float32	fLength;

	fLength = sqrtf(x * x + y * y + z * z);
	pafLight[0] = (fLength > 0.0f) ? x / fLength : 0.0f;
	pafLight[1] = (fLength > 0.0f) ? y / fLength : 0.0f;
	pafLight[2] = (fLength > 0.0f) ? z / fLength : 0.0f;
	pafLight[3] = 0.0f;
	pafLight[4] = (fLength > 0.0f) ? pafAmount[0] : 0.0f;
	pafLight[5] = (fLength > 0.0f) ? pafAmount[1] : 0.0f;
	pafLight[6] = (fLength > 0.0f) ? pafAmount[2] : 0.0f;
	pafLight[7] = 0.0f;
}


//////////////////////////////////////////////////////////////////////////
//
// A light's amount of red, green and blue, of VULKAN_MAX_SHADE: its
// intensity times that channel of its colour, rounded as CRasterFrame
// rounds it.
//
//////////////////////////////////////////////////////////////////////////
static void VulkanLightAmount(float32* pafAmount, CLight* pcLight)
{
	float64	fIntensity;

	fIntensity = VULKAN_MAX_SHADE * (float64)pcLight->mfIntensity;
	pafAmount[0] = (float32)floor(fIntensity * pcLight->msColour.mfRed + 0.5);
	pafAmount[1] = (float32)floor(fIntensity * pcLight->msColour.mfGreen + 0.5);
	pafAmount[2] = (float32)floor(fIntensity * pcLight->msColour.mfBlue + 0.5);
}


//////////////////////////////////////////////////////////////////////////
//
// The default light is over the shoulder of the camera, so it's turned out
// of the camera's space.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanFrame::ExtractLights(void)
{
	Ptr<CScene>		pScene;
	Ptr<CLight>		pLight;
	SFloat4x4*		psWorld;
	SFloat4x4*		psCamera;
	SFloat32Vec3	sOnScreen;
	float32			afAmount[3];
	float32			afAmbient[3];
	size			uiNumDirectional;
	size			uiNumPoint;
	size			i;

	pScene = mpRenderScene->GetScene();
	afAmbient[0] = 0.0f;
	afAmbient[1] = 0.0f;
	afAmbient[2] = 0.0f;
	uiNumDirectional = 0;
	uiNumPoint = 0;
	for (i = 0; i < pScene->mapLights.NumElements(); i++)
	{
		pLight = pScene->mapLights.Get(i);
		VulkanLightAmount(afAmount, &pLight);
		if ((afAmount[0] <= 0.0f) && (afAmount[1] <= 0.0f) && (afAmount[2] <= 0.0f))
		{
			continue;
		}
		if (pLight->meType == LT_Ambient)
		{
			afAmbient[0] += afAmount[0];
			afAmbient[1] += afAmount[1];
			afAmbient[2] += afAmount[2];
		}
		else if (pLight->mpConnection.IsNotNull())
		{
			psWorld = &pLight->mpConnection->msWorldMatrix;
			if ((pLight->meType == LT_Directional) && (uiNumDirectional < VULKAN_MAX_DIRECTIONAL_LIGHTS))
			{
				VulkanDirectionalLight(msData.aafDirectional[uiNumDirectional], psWorld->z.x, psWorld->z.y, psWorld->z.z, afAmount);
				uiNumDirectional++;
			}
			else if ((pLight->meType != LT_Directional) && (uiNumPoint < VULKAN_MAX_POINT_LIGHTS))
			{
				VulkanPointLight(msData.aafPoint[uiNumPoint], &pLight, psWorld, afAmount);
				uiNumPoint++;
			}
		}
	}

	if (pScene->mapLights.NumElements() == 0)
	{
		afAmbient[0] = VULKAN_DEFAULT_AMBIENT;
		afAmbient[1] = VULKAN_DEFAULT_AMBIENT;
		afAmbient[2] = VULKAN_DEFAULT_AMBIENT;
		psCamera = &mpCamera->mpConnection->msWorldMatrix;
		sOnScreen.Init(VULKAN_DEFAULT_TOWARDS);
		msData.aafDirectional[0][0] = (sOnScreen.x * psCamera->x.x + sOnScreen.y * psCamera->y.x + sOnScreen.z * psCamera->z.x) / VULKAN_DEFAULT_UNIT;
		msData.aafDirectional[0][1] = (sOnScreen.x * psCamera->x.y + sOnScreen.y * psCamera->y.y + sOnScreen.z * psCamera->z.y) / VULKAN_DEFAULT_UNIT;
		msData.aafDirectional[0][2] = (sOnScreen.x * psCamera->x.z + sOnScreen.y * psCamera->y.z + sOnScreen.z * psCamera->z.z) / VULKAN_DEFAULT_UNIT;
		msData.aafDirectional[0][3] = 0.0f;
		msData.aafDirectional[0][4] = VULKAN_DEFAULT_DIFFUSE;
		msData.aafDirectional[0][5] = VULKAN_DEFAULT_DIFFUSE;
		msData.aafDirectional[0][6] = VULKAN_DEFAULT_DIFFUSE;
		msData.aafDirectional[0][7] = 0.0f;
		uiNumDirectional = 1;
	}

	msData.afAmbient[0] = afAmbient[0];
	msData.afAmbient[1] = afAmbient[1];
	msData.afAmbient[2] = afAmbient[2];
	msData.afAmbient[3] = 0.0f;
	msData.afLights[1] = (float32)uiNumDirectional;
	msData.afLights[2] = (float32)uiNumPoint;
	msData.afLights[3] = 0.0f;
}


//////////////////////////////////////////////////////////////////////////
//
// False, drawing nothing, with no camera.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanFrame::Extract(int32 iWidth, int32 iHeight)
{
	if (msShading.HasEdges())
	{
		mpRenderScene->WantEdges();
	}
	mpRenderScene->Update();
	ExtractInstances();
	if (!ExtractCamera(iWidth, iHeight))
	{
		return false;
	}
	ExtractParticles(iWidth);
	ExtractLines(iWidth, iHeight);
	ExtractLights();
	return true;
}


//0xAARRGGBB as red, green, blue and alpha, each to 1.
static void VulkanColour(float32* pafColour, uint32 uiColour)
{
	pafColour[0] = (float32)((uiColour >> 16) & 0xFF) / 255.0f;
	pafColour[1] = (float32)((uiColour >> 8) & 0xFF) / 255.0f;
	pafColour[2] = (float32)(uiColour & 0xFF) / 255.0f;
	pafColour[3] = (float32)(uiColour >> 24) / 255.0f;
}


//////////////////////////////////////////////////////////////////////////
//
// The instances' triangles blended as eBlend.  The farthest first is only
// the frame's own instances, which it sorts.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanFrame::DrawSubmeshes(CArrayVulkanFrameInstance* pasInstances, CVulkanRenderer* pcRenderer, EVulkanBlend eBlend, bool bFarFirst)
{
	SVulkanFrameInstance*	psInstance;
	SVulkanSubmesh*			psSubmesh;
	CArrayInt				aiOrder;
	EVulkanBlend			eSubmesh;
	ERenderBumps			eBumps;
	size					i;
	size					j;
	bool					bBound;
	bool					bVirtual;

	eBumps = pcRenderer->GetBumps();
	aiOrder.Init();
	if (bFarFirst)
	{
		SortFarFirst(&aiOrder);
	}
	for (i = 0; i < pasInstances->NumElements(); i++)
	{
		psInstance = pasInstances->Get(bFarFirst ? (size)aiOrder.GetValue(i) : i);
		if (psInstance->bEdgesOnly)
		{
			continue;
		}
		bBound = false;
		bVirtual = mbVirtualDrawn && psInstance->pcMesh->IsVirtual();
		for (j = 0; j < psInstance->pcMesh->NumSubmeshes(); j++)
		{
			psSubmesh = psInstance->pcMesh->GetSubmesh(j);
			eSubmesh = psSubmesh->bAdditive ? VB_Additive : (psSubmesh->bTransparent ? VB_Alpha : VB_Opaque);
			if (eSubmesh != eBlend)
			{
				continue;
			}
			if (!bBound)
			{
				psInstance->pcMesh->Bind();
				if (psInstance->hSkin)
				{
					pcRenderer->UseSkin(psInstance->hSkin, psInstance->uiPaletteOffset);
				}
				else
				{
					pcRenderer->UseNoSkin();
				}
				bBound = true;
			}
			VulkanColour(psInstance->sDraw.afColour, psSubmesh->uiColour);
			pcRenderer->UseTexture(psSubmesh->hTexture);
			pcRenderer->UseBump(psSubmesh->hBump ? psSubmesh->hBump : pcRenderer->GetWhite());
			psInstance->sDraw.aafNormal[1][3] = (psInstance->bUnlit || psSubmesh->bUnlit) ? 1.0f : 0.0f;
			psInstance->sDraw.aafNormal[2][3] = 0.0f;
			psInstance->sDraw.afWorld[3] = bVirtual ? 1.0f : 0.0f;
			psInstance->sDraw.afWorld[7] = psSubmesh->bTwoSided ? 1.0f : 0.0f;
			if ((psSubmesh->hBump || bVirtual) && (psInstance->sDraw.aafNormal[1][3] == 0.0f) && (eBumps != REB_None))
			{
				psInstance->sDraw.aafNormal[2][3] = (eBumps == REB_AllLights) ? 2.0f : 1.0f;
				if (psSubmesh->bTangentBump && !bVirtual)
				{
					psInstance->sDraw.aafNormal[2][3] = -psInstance->sDraw.aafNormal[2][3];
				}
			}
			pcRenderer->Draw(&psInstance->sDraw, psInstance->bMirrored, psSubmesh->bTwoSided, psSubmesh->uiFirstIndex, psSubmesh->uiNumIndices);
		}
	}
	aiOrder.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The edges of the instances that have them drawn, one draw a mesh whatever
// its submeshes are.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanFrame::DrawEdges(CVulkanRenderer* pcRenderer)
{
	SVulkanFrameInstance*	psInstance;
	SVulkanDraw				sDraw;
	size					i;
	bool					bUsed;

	bUsed = false;
	for (i = 0; i < masInstances.NumElements(); i++)
	{
		psInstance = masInstances.Get(i);
		if (!psInstance->bEdges || (psInstance->pcMesh->NumEdgeIndices() == 0))
		{
			continue;
		}
		if (!bUsed)
		{
			pcRenderer->UseEdges();
			pcRenderer->UseTexture(pcRenderer->GetWhite());
			pcRenderer->UseBump(pcRenderer->GetWhite());
			bUsed = true;
		}
		psInstance->pcMesh->BindEdges();
		if (psInstance->hSkin)
		{
			pcRenderer->UseSkin(psInstance->hSkin, psInstance->uiPaletteOffset);
		}
		else
		{
			pcRenderer->UseNoSkin();
		}
		sDraw = psInstance->sDraw;
		sDraw.afWorld[3] = 0.0f;
		sDraw.afWorld[7] = 0.0f;
		sDraw.aafNormal[2][3] = 0.0f;
		VulkanColour(sDraw.afColour, psInstance->uiEdgeColour | 0xFF000000);
		pcRenderer->Draw(&sDraw, false, true, 0, psInstance->pcMesh->NumEdgeIndices());
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The instances farthest first, by how far the middle of each's bounds is
// along the camera's view (its -z), as CRasteriser orders transparent
// instances.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanFrame::SortFarFirst(CArrayInt* paiOrder)
{
	SVulkanFrameInstance*	psInstance;
	SFloat4x4*				psCamera;
	SFloat32Vec3*			psMiddle;
	CArrayFloat32			afDepth;
	float32*				pfWorld;
	float32					afWorld[3];
	float32					fDepth;
	size					i;
	size					j;

	psCamera = &mpCamera->mpConnection->msWorldMatrix;
	afDepth.Init();
	for (i = 0; i < masInstances.NumElements(); i++)
	{
		psInstance = masInstances.Get(i);
		psMiddle = psInstance->pcMesh->GetMiddle();
		pfWorld = psInstance->sDraw.afWorld;
		afWorld[0] = psMiddle->x * pfWorld[0] + psMiddle->y * pfWorld[4] + psMiddle->z * pfWorld[8] + pfWorld[12];
		afWorld[1] = psMiddle->x * pfWorld[1] + psMiddle->y * pfWorld[5] + psMiddle->z * pfWorld[9] + pfWorld[13];
		afWorld[2] = psMiddle->x * pfWorld[2] + psMiddle->y * pfWorld[6] + psMiddle->z * pfWorld[10] + pfWorld[14];

		//How far in front of the eye: along -z.
		fDepth = -((afWorld[0] - psCamera->pos.x) * psCamera->z.x + (afWorld[1] - psCamera->pos.y) * psCamera->z.y + (afWorld[2] - psCamera->pos.z) * psCamera->z.z);
		for (j = 0; j < afDepth.NumElements(); j++)
		{
			if (afDepth.GetValue(j) < fDepth)
			{
				break;
			}
		}
		afDepth.InsertAt(fDepth, j);
		paiOrder->InsertAt((int)i, j);
	}
	afDepth.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Draws the frame and reads it back into puiPixels, waiting for it; then
// the pages it wanted are loaded.  False if nothing could be drawn.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanFrame::Draw(uint32* puiPixels, int32 iWidth, int32 iHeight, uint32 uiBackground)
{
	Ptr<CVulkanRenderer>	pRenderer;
	bool					bDrawn;
	bool					bOwn;

	pRenderer = mpRenderScene->GetRenderer();
	if (!pRenderer->IsReady() || !pRenderer->BeginRecording(NULL))
	{
		return false;
	}
	if (!BeginDraw(iWidth, iHeight, uiBackground))
	{
		pRenderer->EndRecording();
		return false;
	}
	bDrawn = pRenderer->EndFrame(puiPixels);
	bOwn = pRenderer->BeginTransfer();
	bDrawn = EndDraw(bDrawn);
	pRenderer->EndTransfer(bOwn);
	return bDrawn;
}


//////////////////////////////////////////////////////////////////////////
//
// Draws the frame iWidth by iHeight and copies the area of it at iX, iY
// the target's size into the target, recorded into the target's commands,
// which it submits later without waiting (Vulkan.txt Q18).  The pages the
// frame wanted are loaded once it's been drawn, a frame or so late.  False,
// drawing nothing, if the target isn't on the renderer's device.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanFrame::Draw(CVulkanTarget* pcTarget, int32 iWidth, int32 iHeight, int32 iX, int32 iY, uint32 uiBackground)
{
	Ptr<CVulkanRenderer>	pRenderer;
	SVulkanTarget			sTarget;
	bool					bResult;

	pRenderer = mpRenderScene->GetRenderer();
	if (!pRenderer->IsReady() || (&pcTarget->GetTargetDevice() != &pRenderer->GetVulkanDevice()))
	{
		return false;
	}
	if (!pcTarget->BeginTarget(&sTarget))
	{
		return false;
	}
	bResult = pRenderer->BeginRecording(&sTarget) && BeginDraw(iWidth, iHeight, uiBackground);
	if (bResult)
	{
		bResult = EndDraw(pRenderer->EndFrame(&sTarget, iX, iY));
	}
	pRenderer->EndRecording();
	pcTarget->EndTarget(sTarget.eLayout);
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Extracts the frame and records its draws, while the renderer records
// (what the CPU writes for it is copied in its commands), for EndDraw once
// the renderer's frame has ended: every opaque triangle, then the edges,
// then the transparent triangles the farthest instance first, then the
// additive ones, as CRasteriser draws them, and last the lines on top.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanFrame::BeginDraw(int32 iWidth, int32 iHeight, uint32 uiBackground)
{
	Ptr<CVulkanRenderer>	pRenderer;

	pRenderer = mpRenderScene->GetRenderer();
	if (!pRenderer->IsReady() || !Extract(iWidth, iHeight))
	{
		return false;
	}
	mbVirtualDrawn = PrepareVirtual();
	pRenderer->UseVirtual(mbVirtualDrawn ? &mpVirtual : NULL);
	if (!pRenderer->BeginFrame(iWidth, iHeight, uiBackground, &msData))
	{
		return false;
	}
	pRenderer->PushFaces(msShading.HasEdges());
	pRenderer->UseOpaque();
	DrawSubmeshes(&masInstances, &pRenderer, VB_Opaque, false);
	DrawEdges(&pRenderer);
	pRenderer->UseTransparent();
	DrawSubmeshes(&masInstances, &pRenderer, VB_Alpha, true);
	pRenderer->UseAdditive();
	DrawSubmeshes(&masInstances, &pRenderer, VB_Additive, false);
	if (masTop.NumElements() > 0)
	{
		pRenderer->ClearDepth();
		pRenderer->PushFaces(false);
		pRenderer->UseOpaque();
		DrawSubmeshes(&masTop, &pRenderer, VB_Opaque, false);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// After a frame drawn, while the renderer records: the virtual texture's
// pages the last frame drawn wanted are loaded.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanFrame::EndDraw(bool bDrawn)
{
	if (bDrawn && mbVirtualDrawn)
	{
		LoadWanted();
	}
	return bDrawn;
}


//////////////////////////////////////////////////////////////////////////
//
// The page cache's size, slots (pages) a side, made again when it's next
// drawn from; the most pages loaded after a frame; and whether pages are
// copied in decoded even where the device samples BC7 (to compare them).
//
//////////////////////////////////////////////////////////////////////////
void CVulkanFrame::SetVirtualCache(int32 iSlots, int32 iPagesAFrame, bool bDecoded)
{
	mpVirtual = NULL;
	miVirtualSlots = iSlots;
	miPagesAFrame = iPagesAFrame;
	mbVirtualDecoded = bDecoded;
}


//////////////////////////////////////////////////////////////////////////
//
// With a virtual texture laid out, the cache (made the size of it the
// first time, and again if it's grown), with the last level's page in it,
// is what virtual meshes are drawn from.  False, drawing none from it, if
// the scene hasn't one or the cache can't be made.
//
//////////////////////////////////////////////////////////////////////////
bool CVulkanFrame::PrepareVirtual(void)
{
	Ptr<CVirtualTexture>	pTexture;
	Ptr<CVulkanRenderer>	pRenderer;
	int32					iLast;

	pTexture = mpRenderScene->GetScene()->mpVirtualTexture;
	if (pTexture.IsNull() || (pTexture->miPages <= 0))
	{
		return false;
	}
	if (mpVirtual.IsNotNull() && (mpVirtual->GetPages() != pTexture->miPages))
	{
		mpVirtual = NULL;
	}
	if (mpVirtual.IsNull())
	{
		pRenderer = mpRenderScene->GetRenderer();
		mpVirtual = OTMalloc<CVulkanVirtual>(pRenderer, pTexture->miPages, miVirtualSlots, mbVirtualDecoded);
	}
	if (!mpVirtual->IsMade())
	{
		return false;
	}
	iLast = mpVirtual->NumLevels() - 1;
	if (!mpVirtual->HasPage(iLast, 0, 0))
	{
		LoadPage(&pTexture, iLast, 0, 0);
		mpVirtual->Flush();
	}
	mpVirtual->BeginFrame();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A page into the cache: read from the database if it was stored, baked
// if not, and let go once its blocks are waiting to be copied.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanFrame::LoadPage(CVirtualTexture* pcTexture, int32 iLevel, int32 iX, int32 iY)
{
	Ptr<CVirtualPage>	pPage;

	if (mpcEncoder == NULL)
	{
		mpcEncoder = NewMalloc<CBC7Encoder>();
		mpcEncoder->Init();
	}
	pPage = pcTexture->GetPage(iLevel, iX, iY, mpcEncoder);
	if (mpVirtual->AddPage(iLevel, iX, iY, &pPage) >= 0)
	{
		muiPagesLoaded++;
	}
	pPage = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The pages the frame wanted and the cache hasn't, the coarsest first, at
// most miPagesAFrame, and none once the cache has no slot it can let go
// (every page there used this frame), copied into the cache.
//
//////////////////////////////////////////////////////////////////////////
void CVulkanFrame::LoadWanted(void)
{
	Ptr<CVirtualTexture>	pTexture;
	CArrayInt				aiWanted;
	size					i;

	pTexture = mpRenderScene->GetScene()->mpVirtualTexture;
	aiWanted.Init();
	mpVirtual->WantedPages(&aiWanted);
	for (i = 0; (i + 2 < aiWanted.NumElements()) && ((int32)(i / 3) < miPagesAFrame); i += 3)
	{
		if (!mpVirtual->CanAdd(aiWanted.GetValue(i), aiWanted.GetValue(i + 1), aiWanted.GetValue(i + 2)))
		{
			break;
		}
		LoadPage(&pTexture, aiWanted.GetValue(i), aiWanted.GetValue(i + 1), aiWanted.GetValue(i + 2));
	}
	mpVirtual->Flush();
	aiWanted.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CVulkanVirtual> CVulkanFrame::GetVirtual(void) const
{
	return mpVirtual;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CVulkanFrame::NumPagesLoaded(void) const
{
	return muiPagesLoaded;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CVulkanFrame::NumInstances(void) const
{
	return masInstances.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CRenderScene> CVulkanFrame::GetRenderScene(void) const
{
	return mpRenderScene;
}

