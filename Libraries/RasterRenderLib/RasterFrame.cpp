/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela RasterRenderLib

Codaphela RasterRenderLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela RasterRenderLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela RasterRenderLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <math.h>
#include <stdlib.h>
#include "BaseLib/ConstructorCall.h"
#include "BaseLib/Logger.h"
#include "StandardLib/ClassDefines.h"
#include "SupportLib/Instance.h"
#include "SupportLib/Light.h"
#include "RenderLib/CookedMesh.h"
#include "RenderLib/ParticleQuads.h"
#include "RasterMeshBuild.h"
#include "RasterRenderer.h"
#include "RasterRenderMesh.h"
#include "RasterFrame.h"


//How far the point the camera turns around is in front of it when there's nothing to put it in the middle of, and the nearest
//it's put, as it can't be where the eye is.
#define RASTER_FRAME_DISTANCE		(1 << 22)
#define RASTER_FRAME_MIN_DISTANCE	1


//////////////////////////////////////////////////////////////////////////
//
// A part of a matrix's row: x, y, z or the position.
//
//////////////////////////////////////////////////////////////////////////
static float32* RasterRow(SFloat4x4* psMatrix, int iRow)
{
	return &(&psMatrix->x)[iRow].x;
}


//////////////////////////////////////////////////////////////////////////
//
// The rotation of a matrix's x, y and z rows: each a unit, at right angles
// to those before it, and pointing as it did, so that a mirror stays one.
//
//////////////////////////////////////////////////////////////////////////
static void RasterRotation(SFloat4x4* psDest, SFloat4x4* psSource)
{
	float64		afRows[3][3];
	float64		fDot;
	float64		fLength;
	float32*	pfRow;
	int			iRow;
	int			iBefore;
	int			k;

	psDest->Identity();
	for (iRow = 0; iRow < 3; iRow++)
	{
		pfRow = RasterRow(psSource, iRow);
		for (k = 0; k < 3; k++)
		{
			afRows[iRow][k] = pfRow[k];
		}
		for (iBefore = 0; iBefore < iRow; iBefore++)
		{
			fDot = afRows[iRow][0] * afRows[iBefore][0] + afRows[iRow][1] * afRows[iBefore][1] + afRows[iRow][2] * afRows[iBefore][2];
			for (k = 0; k < 3; k++)
			{
				afRows[iRow][k] -= fDot * afRows[iBefore][k];
			}
		}
		fLength = sqrt(afRows[iRow][0] * afRows[iRow][0] + afRows[iRow][1] * afRows[iRow][1] + afRows[iRow][2] * afRows[iRow][2]);
		if (fLength <= 0.0)
		{
			for (k = 0; k < 3; k++)
			{
				afRows[iRow][k] = (k == iRow) ? 1.0 : 0.0;
			}
			fLength = 1.0;
		}
		pfRow = RasterRow(psDest, iRow);
		for (k = 0; k < 3; k++)
		{
			afRows[iRow][k] /= fLength;
			pfRow[k] = (float32)afRows[iRow][k];
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A scene distance in the renderer's units, kept in an int32.
//
//////////////////////////////////////////////////////////////////////////
static int32 RasterUnits(float64 fValue, int32 iScale)
{
	fValue = floor(fValue * iScale + 0.5);
	if (fValue > 2147483647.0)
	{
		return 2147483647;
	}
	if (fValue < -2147483647.0)
	{
		return -2147483647;
	}
	return (int32)fValue;
}


//////////////////////////////////////////////////////////////////////////
//
// The axes, light axes and offset of where a world matrix puts a mesh.
// What a position is dotted with for a new part is that part's column.
//
//////////////////////////////////////////////////////////////////////////
static void RasterAxes(SInt32Vec3* asAxes, SInt32Vec3* asLightAxes, SInt32Vec3* psOffset, SFloat4x4* psWorld, int32 iScale)
{
	SFloat4x4	sRotation;
	int			k;

	RasterRotation(&sRotation, psWorld);
	for (k = 0; k < 3; k++)
	{
		asAxes[k].Init(SRasterAxis::FromFloat(RasterRow(psWorld, 0)[k]).miRaw, SRasterAxis::FromFloat(RasterRow(psWorld, 1)[k]).miRaw, SRasterAxis::FromFloat(RasterRow(psWorld, 2)[k]).miRaw);
		asLightAxes[k].Init(SRasterAxis::FromFloat(RasterRow(&sRotation, 0)[k]).miRaw, SRasterAxis::FromFloat(RasterRow(&sRotation, 1)[k]).miRaw, SRasterAxis::FromFloat(RasterRow(&sRotation, 2)[k]).miRaw);
	}
	psOffset->Init(RasterUnits(psWorld->pos.x, iScale), RasterUnits(psWorld->pos.y, iScale), RasterUnits(psWorld->pos.z, iScale));
}


//////////////////////////////////////////////////////////////////////////
//
// A mesh where a world matrix puts it.
//
//////////////////////////////////////////////////////////////////////////
static void RasterPlace(SRasterInstance* psInstance, CRasterMesh* pcMesh, SFloat4x4* psWorld, int32 iScale)
{
	psInstance->Init(pcMesh);
	RasterAxes(psInstance->asAxes, psInstance->asLightAxes, &psInstance->sOffset, psWorld, iScale);
	psInstance->bMirrored = psWorld->Determinant() < 0.0f;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRasterFrame::Init(Ptr<CRenderScene> pRenderScene, Ptr<CCamera> pCamera)
{
	PreInit();

	mpRenderScene = pRenderScene;
	mpCamera = pCamera;
	masInstances.Init();
	mapMeshes.Init();
	mcHeld.Init();
	masPosed.Init();
	masPalette.Init();
	masBones.Init();
	mbPoseRotations = false;
	mbVirtual = false;
	miVirtualSlots = RASTER_FRAME_VIRTUAL_SLOTS;
	miPagesAFrame = RASTER_FRAME_PAGES_A_FRAME;
	muiPagesLoaded = 0;
	mpcEncoder = NULL;
	mcCamera.Init();
	msCameraWorld.Identity();
	muiCameraChanges = 0;
	mbCameraSet = false;
	mpParticleDisc = NULL;
	mpLines = NULL;
	mapLineMeshes.Init();
	masTop.Init();
	masLineCorners.Init();
	mauiLineColours.Init();
	msShading.Init();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRasterFrame::Class(void)
{
	Transient();  //A frame being drawn: never saved.
	M_Pointer(mpRenderScene);
	M_Pointer(mpCamera);
	U_Unknown(CArrayRasterInstance, masInstances);
	M_Embedded(mapMeshes);
	U_Unknown(CHashSetRasterMesh, mcHeld);
	U_Unknown(CArrayRasterFramePosed, masPosed);
	U_Unknown(CArrayFloat4x4, masPalette);
	U_Unknown(CArrayRasterBone, masBones);
	U_Data(CRasterCamera, mcCamera);
	U_4x4Float32(msCameraWorld);
	U_Size(muiCameraChanges);
	U_Bool(mbCameraSet);
	U_Bool(mbPoseRotations);
	U_Unknown(CRasterVirtual, mcVirtual);
	U_Bool(mbVirtual);
	U_Int32(miVirtualSlots);
	U_Int32(miPagesAFrame);
	U_Size(muiPagesLoaded);
	U_Pointer(mpcEncoder);
	M_Pointer(mpParticleDisc);
	//noinspection RepeatedExpression: the field described, as each class describes its own.
	M_Pointer(mpLines);
	M_Embedded(mapLineMeshes);
	U_Unknown(CArrayRasterInstance, masTop);
	U_Unknown(CArrayFloat32Vec3, masLineCorners);
	U_Unknown(CArrayRenderColour, mauiLineColours);
	U_Unknown(SRenderShading, msShading);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRasterFrame::Free(void)
{
	size	i;

	for (i = 0; i < masPosed.NumElements(); i++)
	{
		ReleasePosed(masPosed.Get(i));
	}
	mauiLineColours.Kill();
	masLineCorners.Kill();
	masTop.Kill();
	mcHeld.Kill();
	masPosed.Kill();
	masBones.Kill();
	masPalette.Kill();
	masInstances.Kill();
	if (mbVirtual)
	{
		mcVirtual.Kill();
	}
	if (mpcEncoder)
	{
		mpcEncoder->Kill();
		SafeFree(mpcEncoder);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The posed vertices of the instance mesh with that object index, made the
// first time.  Each is made once, so an instance's pointer to it stays good
// however many more are made.
//
//////////////////////////////////////////////////////////////////////////
SRasterFramePosed* CRasterFrame::GetPosed(OIndex oiInstanceMesh)
{
	SRasterFramePosed*	psPosed;
	size				i;

	for (i = 0; i < masPosed.NumElements(); i++)
	{
		psPosed = masPosed.Get(i);
		if (psPosed->oiInstanceMesh == oiInstanceMesh)
		{
			psPosed->bUsed = true;
			return psPosed;
		}
	}
	psPosed = masPosed.Add();
	psPosed->oiInstanceMesh = oiInstanceMesh;
	psPosed->pcPosed = NewMalloc<CRasterPosed>();
	psPosed->pcPosed->Init();
	psPosed->bMirrorReported = false;
	psPosed->bUsed = true;
	return psPosed;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRasterFrame::ReleasePosed(SRasterFramePosed* psPosed)
{
	psPosed->pcPosed->Kill();
	free(psPosed->pcPosed);
	psPosed->pcPosed = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// What this frame didn't draw or try is let go, so that a mesh that comes
// back starts again, and can report again.
//
//////////////////////////////////////////////////////////////////////////
void CRasterFrame::ReleaseUnusedPosed(void)
{
	size	i;

	for (i = masPosed.NumElements(); i > 0; i--)
	{
		if (!masPosed.Get(i - 1)->bUsed)
		{
			ReleasePosed(masPosed.Get(i - 1));
			masPosed.RemoveAt(i - 1);
		}
	}
	for (i = 0; i < masPosed.NumElements(); i++)
	{
		masPosed.Get(i)->bUsed = false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Poses a skinned mesh, and adds its instance, or doesn't if it can't be:
// a missing connection was logged when it was bound, and a mirror is
// logged here the first time.  Its matrices are where the connections put
// it from where it was bound, each placed as a rigid mesh would be.
//
//////////////////////////////////////////////////////////////////////////
bool CRasterFrame::ExtractPosed(CInstance* pcInstance, CInstanceMesh* pcInstanceMesh, CRasterMesh* pcRasterMesh, int32 iScale)
{
	SRasterFramePosed*	psPosed;
	SRasterInstance*	psInstance;
	SRasterBone*		psBone;
	SFloat4x4*			psMatrix;
	size				uiNumMatrices;
	size				i;

	uiNumMatrices = pcRasterMesh->muiNumMatrices;
	if (!pcInstanceMesh->GetPalette(&masPalette) || (masPalette.NumElements() < uiNumMatrices))
	{
		return false;
	}

	psPosed = GetPosed(pcInstanceMesh->GetIndex());
	masBones.ReInit();
	for (i = 0; i < uiNumMatrices; i++)
	{
		psMatrix = masPalette.Get(i);
		if (psMatrix->Determinant() < 0.0f)
		{
			if (!psPosed->bMirrorReported)
			{
				pcInstanceMesh->LogMirrored(pcInstance, i);
				psPosed->bMirrorReported = true;
			}
			return false;
		}
		psBone = masBones.Add();
		RasterAxes(psBone->asAxes, psBone->asLightAxes, &psBone->sOffset, psMatrix, iScale);
	}

	if (!psPosed->pcPosed->Pose(pcRasterMesh, masBones.GetData(), masBones.NumElements(), mbPoseRotations && pcRasterMesh->HasBumps()))
	{
		return false;
	}
	psInstance = masInstances.Add();
	psInstance->Init(pcRasterMesh);
	psInstance->pcPosed = psPosed->pcPosed;
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CRasterFrame::Extract(CRasteriser* pcRasteriser, int32 iWidth, int32 iHeight)
{
	Ptr<CRasterRenderer>	pRenderer;
	int32					iScale;

	if (msShading.HasEdges())
	{
		mpRenderScene->WantEdges();
		pcRasteriser->SetEdgePixels(RENDER_EDGE_PIXELS);
	}
	mpRenderScene->Update();
	pRenderer = mpRenderScene->GetRenderer();
	iScale = pRenderer->GetScale();

	//The renderer says how bumps light.
	if (pRenderer->GetBumps() == REB_None)
	{
		pcRasteriser->SetBumps(RBU_None);
	}
	else if (pRenderer->GetBumps() == REB_AllLights)
	{
		pcRasteriser->SetBumps(RBU_AllLights);
	}
	else
	{
		pcRasteriser->SetBumps(RBU_FarLights);
	}
	mbPoseRotations = pRenderer->GetBumps() != REB_None;

	ExtractInstances(iScale);
	ExtractCamera(iWidth, iScale);
	ExtractParticles(iWidth, iScale);
	ExtractLines(iWidth, iHeight, iScale);
	ExtractLights(pcRasteriser->GetLights(), iScale);
}


//////////////////////////////////////////////////////////////////////////
//
// False if there wasn't the memory to draw all of it.
//
//////////////////////////////////////////////////////////////////////////
bool CRasterFrame::Draw(CRasteriser* pcRasteriser, CRasterTarget* pcTarget)
{
	bool	bVirtual;
	bool	bDrawn;

	Extract(pcRasteriser, pcTarget->miWidth, pcTarget->miHeight);
	bVirtual = PrepareVirtual(pcRasteriser);
	bDrawn = pcRasteriser->Draw(masInstances.GetData(), masInstances.NumElements(), &mcCamera, pcTarget);
	if (bVirtual)
	{
		LoadWanted(pcRasteriser);
	}

	//After the pages wanted are known, which drawing again forgets.
	if (masTop.NumElements() > 0)
	{
		pcTarget->ClearDepths();
		bDrawn = pcRasteriser->Draw(masTop.GetData(), masTop.NumElements(), &mcCamera, pcTarget) && bDrawn;
	}
	return bDrawn;
}


//////////////////////////////////////////////////////////////////////////
//
// The page cache's size, slots (pages) a side, made again when it's next
// drawn from; and the most pages loaded after a frame.
//
//////////////////////////////////////////////////////////////////////////
void CRasterFrame::SetVirtualCache(int32 iSlots, int32 iPagesAFrame)
{
	if (mbVirtual)
	{
		mcVirtual.Kill();
		mbVirtual = false;
	}
	miVirtualSlots = iSlots;
	miPagesAFrame = iPagesAFrame;
}


//////////////////////////////////////////////////////////////////////////
//
// NULL until a scene with a virtual texture is drawn.
//
//////////////////////////////////////////////////////////////////////////
CRasterVirtual* CRasterFrame::GetVirtual(void)
{
	return mbVirtual ? &mcVirtual : NULL;
}


size CRasterFrame::NumPagesLoaded(void) const
{
	return muiPagesLoaded;
}


//////////////////////////////////////////////////////////////////////////
//
// With a virtual texture laid out, the cache (made the size of it the
// first time, and again if it's grown), with the last level's page in it,
// is what the rasteriser draws virtual meshes from.  False, the rasteriser
// drawing none, if the scene hasn't one or there isn't the memory for the
// cache.
//
//////////////////////////////////////////////////////////////////////////
bool CRasterFrame::PrepareVirtual(CRasteriser* pcRasteriser)
{
	Ptr<CVirtualTexture>	pTexture;

	pTexture = mpRenderScene->GetScene()->mpVirtualTexture;
	if (pTexture.IsNull() || (pTexture->miPages <= 0))
	{
		pcRasteriser->SetVirtual(NULL);
		return false;
	}
	if (mbVirtual && (mcVirtual.miPages != pTexture->miPages))
	{
		mcVirtual.Kill();
		mbVirtual = false;
	}
	if (!mbVirtual)
	{
		if (!mcVirtual.Init(pTexture->miPages, miVirtualSlots))
		{
			pcRasteriser->SetVirtual(NULL);
			return false;
		}
		mbVirtual = true;
	}
	if (!mcVirtual.HasPage(mcVirtual.miLevels - 1, 0, 0))
	{
		LoadPage(&pTexture, mcVirtual.miLevels - 1, 0, 0);
	}
	if (pcRasteriser->GetVirtual() != &mcVirtual)
	{
		pcRasteriser->SetVirtual(&mcVirtual);
	}
	mcVirtual.BeginFrame();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A page into the cache: read from the database if it was stored, baked
// if not, decoded, and let go.
//
//////////////////////////////////////////////////////////////////////////
void CRasterFrame::LoadPage(CVirtualTexture* pcTexture, int32 iLevel, int32 iX, int32 iY)
{
	Ptr<CVirtualPage>	pPage;

	if (mpcEncoder == NULL)
	{
		mpcEncoder = NewMalloc<CBC7Encoder>();
		mpcEncoder->Init();
	}
	pPage = pcTexture->GetPage(iLevel, iX, iY, mpcEncoder);
	AddPage(&pPage);
	pPage = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The pages the frame wanted and the cache hasn't, the coarsest first, at
// most miPagesAFrame, and none once the cache has no slot it can let go
// (every page there used this frame).  With jobs baking in the background
// (the texture's SetJobs) a page never baked is asked for instead of baked
// here, so the frame doesn't wait, and the pages baked since the last frame
// are put in the cache if there's room (a stored one is read again when
// it's next wanted, one not stored baked again).
//
//////////////////////////////////////////////////////////////////////////
void CRasterFrame::LoadWanted(CRasteriser* pcRasteriser)
{
	Ptr<CVirtualTexture>	pTexture;
	Ptr<CVirtualPage>		pPage;
	CArray<CVirtualPage>	apBaked;
	CArrayInt				aiWanted;
	size					i;
	int32					iLevel;
	int32					iX;
	int32					iY;
	int32					iLoaded;

	pTexture = mpRenderScene->GetScene()->mpVirtualTexture;
	if (pTexture->mpcJobs != NULL)
	{
		apBaked.Init();
		pTexture->Collect(&apBaked);
		for (i = 0; i < apBaked.NumElements(); i++)
		{
			AddPage(&apBaked.Get(i));
		}
		apBaked.Kill();
	}

	aiWanted.Init();
	pcRasteriser->WantedPages(&aiWanted);
	iLoaded = 0;
	for (i = 0; (i + 2 < aiWanted.NumElements()) && (iLoaded < miPagesAFrame); i += 3)
	{
		iLevel = aiWanted.GetValue(i);
		iX = aiWanted.GetValue(i + 1);
		iY = aiWanted.GetValue(i + 2);
		if (!mcVirtual.CanAdd(iLevel, iX, iY))
		{
			break;
		}
		if (pTexture->mpcJobs == NULL)
		{
			LoadPage(&pTexture, iLevel, iX, iY);
			iLoaded++;
			continue;
		}
		pPage = pTexture->GetStoredPage(iLevel, iX, iY);
		if (pPage.IsNotNull())
		{
			AddPage(&pPage);
			iLoaded++;
		}
		else if (pTexture->NumRequests() < RASTER_FRAME_MOST_REQUESTS)
		{
			pTexture->Request(iLevel, iX, iY);
		}
		pPage = NULL;
	}
	aiWanted.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A page's texels into the cache, if it has room.
//
//////////////////////////////////////////////////////////////////////////
void CRasterFrame::AddPage(CVirtualPage* pcPage)
{
	uint32*	puiColours;
	uint32*	puiNormals;

	if (!mcVirtual.CanAdd(pcPage->miLevel, pcPage->miX, pcPage->miY))
	{
		return;
	}
	puiColours = (uint32*)gcSystemAllocator.Malloc((lsize)RASTER_VIRTUAL_PAGE * RASTER_VIRTUAL_PAGE * sizeof(uint32));
	puiNormals = (uint32*)gcSystemAllocator.Malloc((lsize)RASTER_VIRTUAL_PAGE * RASTER_VIRTUAL_PAGE * sizeof(uint32));
	pcPage->GetTexels(puiColours, puiNormals);
	mcVirtual.AddPage(pcPage->miLevel, pcPage->miX, pcPage->miY, puiColours, puiNormals);
	gcSystemAllocator.Free(puiNormals);
	gcSystemAllocator.Free(puiColours);
	muiPagesLoaded++;
}


//////////////////////////////////////////////////////////////////////////
//
// A rigid mesh is placed by its one connection, and a skinned one posed by
// its connections.
//
//////////////////////////////////////////////////////////////////////////
void CRasterFrame::ExtractInstances(int32 iScale)
{
	Ptr<CScene>				pScene;
	Ptr<CInstance>			pInstance;
	Ptr<CInstanceMesh>		pInstanceMesh;
	Ptr<CConnection>		pConnection;
	Ptr<CRasterRenderMesh>	pRenderMesh;
	Ptr<CRasterMesh>		pRasterMesh;
	size					i;
	size					j;

	masInstances.ReInit();
	mapMeshes.RemoveAll();
	mcHeld.ReInit();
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
			if (pRenderMesh.IsNull())
			{
				continue;
			}
			pRasterMesh = pRenderMesh->GetRasterMesh();
			if (pRasterMesh->NumTriangles() == 0)
			{
				continue;
			}
			if (pRasterMesh->IsSkinned())
			{
				if (ExtractPosed(&pInstance, &pInstanceMesh, &pRasterMesh, iScale))
				{
					Hold(pRasterMesh);
					Shade(masInstances.Tail(), &pInstanceMesh);
				}
			}
			else if (!pInstanceMesh->mpEditor->mpMesh->mcSkin.InUse())
			{
				pConnection = pInstanceMesh->mapConnections.Get(0);
				Hold(pRasterMesh);
				RasterPlace(masInstances.Add(), &pRasterMesh, &pConnection->msWorldMatrix, iScale);
				Shade(masInstances.Tail(), &pInstanceMesh);
			}
		}
	}
	ReleaseUnusedPosed();
}


//An instance's mesh is drawn as the frame's shading says.
void CRasterFrame::Shade(SRasterInstance* psInstance, CInstanceMesh* pcInstanceMesh)
{
	psInstance->bUnlit = msShading.eShading != RSH_Shaded;
	psInstance->bFaces = msShading.HasFaces();
	psInstance->bEdges = msShading.HasEdges();
	if (psInstance->bEdges)
	{
		psInstance->uiEdgeColour = msShading.EdgeColour(pcInstanceMesh);
	}
}


//pRasterMesh stays while the frame is drawn.
void CRasterFrame::Hold(Ptr<CRasterMesh>& pRasterMesh)
{
	CRasterMesh*	pcRasterMesh;

	pcRasterMesh = &pRasterMesh;
	if (mcHeld.Add(&pcRasterMesh))
	{
		mapMeshes.Add(pRasterMesh);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Each set of particles as squares facing the camera (MakeParticleQuads),
// made again each frame as the camera moves, unlit and placed where they
// are in the world.  Their material's opacity says how they're blended.
//
//////////////////////////////////////////////////////////////////////////
void CRasterFrame::ExtractParticles(int32 iWidth, int32 iScale)
{
	Ptr<CScene>				pScene;
	Ptr<CSceneParticles>	pParticles;
	Ptr<CMaterial>			pMaterial;
	Ptr<CMesh>				pMesh;
	Ptr<CCookedMesh>		pCooked;
	Ptr<CRasterMesh>		pRasterMesh;
	Ptr<CRasterRenderer>	pRenderer;
	SRasterInstance*		psInstance;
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

	pRenderer = mpRenderScene->GetRenderer();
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

		pMesh = OLMalloc<CMesh>(Lifetime());
		MakeParticleQuads(&pMesh, &pParticles, &sRight, &sUp, pMaterial, &sEye, &sForward, fMinPerDepth);
		pCooked = OTMalloc<CCookedMesh>();
		pCooked->Cook(&pMesh);
		pRasterMesh = OTMalloc<CRasterMesh>();
		BuildRasterMesh(&pRasterMesh, &pCooked, iScale, &pRenderer);
		mapMeshes.Add(pRasterMesh);
		psInstance = masInstances.Add();
		RasterPlace(psInstance, &pRasterMesh, &sIdentity, iScale);
		psInstance->bUnlit = true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whoever draws the frame's lines, theirs to change between frames, NULL
// for none.
//
//////////////////////////////////////////////////////////////////////////
void CRasterFrame::SetLines(Ptr<CArrayRenderLines> pLines)
{
	mpLines = pLines;
}


void CRasterFrame::SetShading(SRenderShading* psShading) { msShading = *psShading; }


//////////////////////////////////////////////////////////////////////////
//
// Each set of lines' ribbons in view, unlit and placed where they are in
// the world, made again each frame.  Those not on top are drawn with the
// scene, whose depths hide them.
//
//////////////////////////////////////////////////////////////////////////
void CRasterFrame::ExtractLines(int32 iWidth, int32 iHeight, int32 iScale)
{
	Ptr<CRenderLines>	pLines;
	Ptr<CRasterMesh>	pRasterMesh;
	SRasterInstance*	psInstance;
	SRenderLinesView	sView;
	SFloat4x4			sIdentity;
	size				i;

	masTop.ReInit();
	if (mpLines.IsNull() || !sView.Init(&mpCamera, iWidth, iHeight))
	{
		return;
	}

	sIdentity.Identity();
	while (mapLineMeshes.NumElements() < mpLines->NumElements())
	{
		mapLineMeshes.Add(OTMalloc<CRasterMesh>());
	}
	while (mapLineMeshes.NumElements() > mpLines->NumElements())
	{
		mapLineMeshes.RemoveAt(mapLineMeshes.NumElements() - 1);
	}
	for (i = 0; i < mpLines->NumElements(); i++)
	{
		pLines = mpLines->Get(i);
		if (!pLines->IsShown() || (pLines->MakeRibbons(&masLineCorners, &mauiLineColours, &sView) == 0))
		{
			continue;
		}
		pRasterMesh = mapLineMeshes.Get(i);
		MakeLineMesh(&pRasterMesh, iScale);
		psInstance = pLines->IsOnTop() ? masTop.Add() : masInstances.Add();
		RasterPlace(psInstance, &pRasterMesh, &sIdentity, iScale);
		psInstance->bUnlit = true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The ribbons whose corners and colours have just been found, straight
// into the mesh: there are too many of them in a frame to cook.
//
//////////////////////////////////////////////////////////////////////////
void CRasterFrame::MakeLineMesh(CRasterMesh* pcRasterMesh, int32 iScale)
{
	SRasterVertex*		psVertex;
	SRasterTriangle*	psTriangle;
	SFloat32Vec3*		psCorner;
	size				uiNumCorners;
	size				i;
	int					k;

	uiNumCorners = masLineCorners.NumElements();
	pcRasterMesh->masVertices.Resize(uiNumCorners);
	pcRasterMesh->masOpaque.Resize(uiNumCorners / 2);
	for (i = 0; i < uiNumCorners; i++)
	{
		psCorner = masLineCorners.Get(i);
		psVertex = pcRasterMesh->masVertices.Get(i);
		memset(psVertex, 0, sizeof(SRasterVertex));
		psVertex->sPosition.Init(RasterUnits(psCorner->x, iScale), RasterUnits(psCorner->y, iScale), RasterUnits(psCorner->z, iScale));
	}
	for (i = 0; i < uiNumCorners / 2; i++)
	{
		psTriangle = pcRasterMesh->masOpaque.Get(i);
		for (k = 0; k < 3; k++)
		{
			psTriangle->aiVertex[k] = (int32)((i / 2) * 4) + gaaiRibbonFaces[i % 2][k];
		}
		psTriangle->uiColour = CookedVertexColour(mauiLineColours.GetValue((i / 2) * 4));
	}
	pcRasterMesh->UpdateBounds();
}


//////////////////////////////////////////////////////////////////////////
//
// The controls moved the camera since it last matched the scene camera, so
// that's written back, or the scene camera moved, so the camera follows it.
//
//////////////////////////////////////////////////////////////////////////
void CRasterFrame::ExtractCamera(int32 iWidth, int32 iScale)
{
	Ptr<CConnection>	pConnection;
	float64				fFocalLength;
	float64				fNear;

	if (mpCamera.IsNull() || mpCamera->mpConnection.IsNull())
	{
		return;
	}
	pConnection = mpCamera->mpConnection;

	if (mbCameraSet && (mcCamera.NumChanges() != muiCameraChanges))
	{
		WriteCamera(iScale);
	}
	else if (!mbCameraSet || !Float4x4Equals(&pConnection->msWorldMatrix, &msCameraWorld))
	{
		SetCameraFromScene(&pConnection->msWorldMatrix, iScale);
	}

	mcCamera.SetProjection((mpCamera->meCameraType == CAT_Orthonormal) ? RP_Orthographic : RP_Perspective);
	mcCamera.SetOrthographicScale(mpCamera->IsFlat() ? ((float64)iWidth / ((float64)mpCamera->mfWidth * iScale)) : 0.0);

	//The scene camera's near plane, at the renderer's scale; a camera with none keeps the rasteriser's.
	if (mpCamera->mfNear > 0.0f)
	{
		fNear = floor(((float64)mpCamera->mfNear * iScale) + 0.5);
		mcCamera.SetNearDistance((fNear < (float64)(1 << 30)) ? (int32)fNear : (1 << 30));
	}
	else
	{
		mcCamera.SetNearDistance(RASTER_NEAR_DISTANCE);
	}
	if ((mpCamera->mfFOV > 0.0f) && (mpCamera->mfFOV < 3.14159f))
	{
		fFocalLength = (iWidth * 0.5) / tan(mpCamera->mfFOV * 0.5);
		mcCamera.SetFocalLength((int32)floor(fFocalLength + 0.5));
	}
	muiCameraChanges = mcCamera.NumChanges();
}


//////////////////////////////////////////////////////////////////////////
//
// The camera looks along its -z with y up, as the screen does, so its axes
// are what turns the scene onto the screen.  The eye is where it is.
//
//////////////////////////////////////////////////////////////////////////
void CRasterFrame::SetCameraFromScene(SFloat4x4* psWorld, int32 iScale)
{
	SFloat4x4		sAxes;
	SFloat4x4		sRotation;
	SFloat32Vec3	sEye;
	SInt32Vec3		sPivot;
	int32			iDistance;
	int				k;

	RasterRotation(&sAxes, psWorld);
	sRotation.Identity();
	for (k = 0; k < 3; k++)
	{
		RasterRow(&sRotation, k)[0] = RasterRow(&sAxes, 0)[k];
		RasterRow(&sRotation, k)[1] = RasterRow(&sAxes, 1)[k];
		RasterRow(&sRotation, k)[2] = RasterRow(&sAxes, 2)[k];
	}

	sEye.Init(psWorld->pos.x * iScale, psWorld->pos.y * iScale, psWorld->pos.z * iScale);
	iDistance = mbCameraSet ? mcCamera.GetDistance() : FindPivotDistance(&sEye);
	sPivot.Init(RasterUnits(psWorld->pos.x - sAxes.z.x * iDistance / iScale, iScale),
				RasterUnits(psWorld->pos.y - sAxes.z.y * iDistance / iScale, iScale),
				RasterUnits(psWorld->pos.z - sAxes.z.z * iDistance / iScale, iScale));
	mcCamera.SetView(&sRotation, &sPivot, iDistance);

	msCameraWorld = *psWorld;
	mbCameraSet = true;
}


//////////////////////////////////////////////////////////////////////////
//
// The eye is the pivot less the pan, and as far as the camera's distance
// back along the screen's z.
//
//////////////////////////////////////////////////////////////////////////
void CRasterFrame::WriteCamera(int32 iScale)
{
	Ptr<CConnection>	pConnection;
	SFloat4x4*			psRotation;
	SFloat4x4			sWorld;
	SFloat4x4			sInverse;
	SInt32Vec3*			psPivot;
	SInt32Vec2*			psPan;
	float64				afEye[3];
	int32				iDistance;
	int					k;

	psRotation = mcCamera.GetRotation();
	psPivot = mcCamera.GetPivot();
	psPan = mcCamera.GetPan();
	iDistance = mcCamera.GetDistance();

	sWorld.Identity();
	for (k = 0; k < 3; k++)
	{
		RasterRow(&sWorld, 0)[k] = RasterRow(psRotation, k)[0];
		RasterRow(&sWorld, 1)[k] = RasterRow(psRotation, k)[1];
		RasterRow(&sWorld, 2)[k] = RasterRow(psRotation, k)[2];
		afEye[k] = (&psPivot->x)[k] - (float64)psPan->x * RasterRow(&sWorld, 0)[k] - (float64)psPan->y * RasterRow(&sWorld, 1)[k] + (float64)iDistance * RasterRow(&sWorld, 2)[k];
	}
	sWorld.pos.Init((float32)(afEye[0] / iScale), (float32)(afEye[1] / iScale), (float32)(afEye[2] / iScale), 1.0f);

	pConnection = mpCamera->mpConnection;
	pConnection->msWorldMatrix = sWorld;
	if (pConnection->mpParent.IsNotNull() && Float4x4Inverse(&sInverse, NULL, &pConnection->mpParent->msWorldMatrix))
	{
		Float4x4Multiply(&pConnection->msLocalMatrix, &sWorld, &sInverse);
	}
	else
	{
		pConnection->msLocalMatrix = sWorld;
	}
	pConnection->mbParity = false;
	msCameraWorld = sWorld;
}


//////////////////////////////////////////////////////////////////////////
//
// From the eye to the middle of the box everything drawn is in.
//
//////////////////////////////////////////////////////////////////////////
int32 CRasterFrame::FindPivotDistance(SFloat32Vec3* psEye)
{
	SRasterInstance*	psInstance;
	float64				afMin[3];
	float64				afMax[3];
	float64				afCorner[3];
	float64				fMoved;
	float64				fDistance;
	SInt32Vec3*			psMin;
	SInt32Vec3*			psMax;
	size				i;
	int					iCorner;
	int					k;

	if (masInstances.NumElements() == 0)
	{
		return RASTER_FRAME_DISTANCE;
	}

	for (k = 0; k < 3; k++)
	{
		afMin[k] = 1e300;
		afMax[k] = -1e300;
	}
	for (i = 0; i < masInstances.NumElements(); i++)
	{
		psInstance = masInstances.Get(i);
		psMin = &psInstance->pcMesh->msMin;
		psMax = &psInstance->pcMesh->msMax;
		for (iCorner = 0; iCorner < 8; iCorner++)
		{
			afCorner[0] = (iCorner & 1) ? psMax->x : psMin->x;
			afCorner[1] = (iCorner & 2) ? psMax->y : psMin->y;
			afCorner[2] = (iCorner & 4) ? psMax->z : psMin->z;
			for (k = 0; k < 3; k++)
			{
				fMoved = (afCorner[0] * psInstance->asAxes[k].x + afCorner[1] * psInstance->asAxes[k].y + afCorner[2] * psInstance->asAxes[k].z) / (1 << RASTER_AXIS_BITS) + (&psInstance->sOffset.x)[k];
				afMin[k] = (fMoved < afMin[k]) ? fMoved : afMin[k];
				afMax[k] = (fMoved > afMax[k]) ? fMoved : afMax[k];
			}
		}
	}

	fDistance = 0.0;
	for (k = 0; k < 3; k++)
	{
		fMoved = (afMin[k] + afMax[k]) * 0.5 - (&psEye->x)[k];
		fDistance += fMoved * fMoved;
	}
	fDistance = sqrt(fDistance);
	if (fDistance < RASTER_FRAME_MIN_DISTANCE)
	{
		return RASTER_FRAME_MIN_DISTANCE;
	}
	return (fDistance < 2147483647.0) ? (int32)fDistance : 2147483647;
}


//////////////////////////////////////////////////////////////////////////
//
// How much of each of red, green and blue a light gives, of RASTER_MAX_SHADE:
// its intensity times that channel of its colour.
//
//////////////////////////////////////////////////////////////////////////
static void RasterFrameLightAmount(SRasterShade* psAmount, CLight* pcLight)
{
	float64	fIntensity;

	fIntensity = RASTER_MAX_SHADE * (float64)pcLight->mfIntensity;
	psAmount->Init((int32)floor(fIntensity * pcLight->msColour.mfRed + 0.5),
				   (int32)floor(fIntensity * pcLight->msColour.mfGreen + 0.5),
				   (int32)floor(fIntensity * pcLight->msColour.mfBlue + 0.5));
}


//////////////////////////////////////////////////////////////////////////
//
// The scene's lights in their colours.  Ambient lights add up.
//
//////////////////////////////////////////////////////////////////////////
void CRasterFrame::ExtractLights(CRasterLights* pcLights, int32 iScale)
{
	Ptr<CScene>			pScene;
	Ptr<CLight>			pLight;
	SFloat4x4*			psWorld;
	SRasterUnitVec3		sTowards;
	SInt32Vec3			sPosition;
	float64				fLength;
	SRasterShade		sAmount;
	SRasterShade		sAmbient;
	ERasterLightDecay	eDecay;
	size				i;

	pScene = mpRenderScene->GetScene();
	if (pScene->mapLights.NumElements() == 0)
	{
		pcLights->Default();
		return;
	}

	pcLights->Clear();
	sAmbient.Init(0);
	for (i = 0; i < pScene->mapLights.NumElements(); i++)
	{
		pLight = pScene->mapLights.Get(i);
		RasterFrameLightAmount(&sAmount, &pLight);
		if (sAmount.Largest() <= 0)
		{
			continue;
		}
		if (pLight->meType == LT_Ambient)
		{
			sAmbient.r += sAmount.r;
			sAmbient.g += sAmount.g;
			sAmbient.b += sAmount.b;
			continue;
		}
		if (pLight->mpConnection.IsNull())
		{
			continue;
		}

		psWorld = &pLight->mpConnection->msWorldMatrix;
		if (pLight->meType == LT_Directional)
		{
			fLength = sqrt((float64)psWorld->z.x * psWorld->z.x + (float64)psWorld->z.y * psWorld->z.y + (float64)psWorld->z.z * psWorld->z.z);
			if (fLength > 0.0)
			{
				sTowards.Init(SRasterUnit::FromFloat((float32)(psWorld->z.x / fLength)), SRasterUnit::FromFloat((float32)(psWorld->z.y / fLength)), SRasterUnit::FromFloat((float32)(psWorld->z.z / fLength)));
				pcLights->AddDirectional(&sTowards, &sAmount, false);
			}
		}
		else
		{
			sPosition.Init(RasterUnits(psWorld->pos.x, iScale), RasterUnits(psWorld->pos.y, iScale), RasterUnits(psWorld->pos.z, iScale));
			eDecay = (pLight->meDecay == LDT_Linear) ? RLD_Linear : ((pLight->meDecay == LDT_Square) ? RLD_Square : RLD_None);
			fLength = sqrt((float64)psWorld->z.x * psWorld->z.x + (float64)psWorld->z.y * psWorld->z.y + (float64)psWorld->z.z * psWorld->z.z);
			if (pLight->HasCone() && (fLength > 0.0))
			{
				//A spot shines along its -z.
				sTowards.Init(SRasterUnit::FromFloat((float32)(-psWorld->z.x / fLength)), SRasterUnit::FromFloat((float32)(-psWorld->z.y / fLength)), SRasterUnit::FromFloat((float32)(-psWorld->z.z / fLength)));
				pcLights->AddSpot(&sPosition, &sAmount, eDecay, RasterUnits(pLight->mfDecayStart, iScale), RasterUnits(pLight->mfRange, iScale), &sTowards, pLight->mfConeInner, pLight->mfConeOuter);
			}
			else
			{
				pcLights->AddPoint(&sPosition, &sAmount, eDecay, RasterUnits(pLight->mfDecayStart, iScale), RasterUnits(pLight->mfRange, iScale));
			}
		}
	}
	pcLights->SetAmbient(&sAmbient);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CRasterCamera* CRasterFrame::GetCamera(void)
{
	return &mcCamera;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CRenderScene> CRasterFrame::GetRenderScene(void) const
{
	return mpRenderScene;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SRasterInstance* CRasterFrame::GetInstances(void) const
{
	return masInstances.GetData();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CRasterFrame::NumInstances(void) const
{
	return masInstances.NumElements();
}

