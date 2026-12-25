/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SceneViewLib

Codaphela SceneViewLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SceneViewLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SceneViewLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/FileUtil.h"
#include "SceneCanvasDraw.h"
#include "ViewedScene.h"


#define VIEWED_LONGEST_STEP		0.1f		//Seconds the animations move on by at most, after a pause say.
#define VIEWED_RASTER_UNITS		(1 << 20)	//The raster renderer's units the scene's radius is.


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CViewedScene::Init(void)
{
	PreInit();

	maViews.Init();
	mszName.Init();
	mpPick = NULL;
	mpPicked = NULL;

	mcVulkanFactory.Init();
	mpVulkanDevice = NULL;
	mcRasterFactory.Init(1);
	mcRasteriser.Init();
	mcRasteriser.SetFilter(RF_Bilinear);
	mbVulkan = true;
	mbUseVulkan = true;
	mcMeshesWanted.Init();
	mbMeshesWanted = false;

	msCentre.Init(0, 0, 0);
	mfRadius = 1.0f;
	mbBoundsStale = false;

	mapPlayers.Init();
	mbPlaying = true;
	miLastPose = 0;
	muiPose = 0;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
//noinspection RepeatedPattern: a Class function declares its own class's fields, of whatever types they are.
void CViewedScene::Class(void)
{
	Transient();  //What windows show: never saved.
	M_Embedded(maViews);
	M_Pointer(mpScene);
	U_String(mszName);
	M_Pointer(mpPick);
	M_Pointer(mpPicked);
	U_Unknown(CVulkanRenderFactory, mcVulkanFactory);
	Nes(M_Pointer(mpVulkanDevice));  //The device is freed after the renderers made on it.
	M_Pointer(mpVulkanRenderer);
	M_Pointer(mpVulkanScene);
	U_Unknown(CRasterRenderFactory, mcRasterFactory);
	U_Unknown(CRasteriser, mcRasteriser);
	M_Pointer(mpRasterScene);
	U_Bool(mbVulkan);
	U_Bool(mbUseVulkan);
	U_Unknown(CComponentEvent<CViewedScene>, mcMeshesWanted);
	U_Bool(mbMeshesWanted);
	//noinspection RepeatedExpression: the fields described, as each class describes its own.
	U_3Float32(msCentre);
	U_Float32(mfRadius);
	U_Bool(mbBoundsStale);
	M_Embedded(mapPlayers);
	U_Bool(mbPlaying);
	U_Int64(miLastPose);
	U_UInt32(muiPose);
}


//////////////////////////////////////////////////////////////////////////
//
// The meshes, which the render scenes hold, go before their device.
//
//////////////////////////////////////////////////////////////////////////
void CViewedScene::Free(void)
{
	mpRasterScene = NULL;
	mpVulkanScene = NULL;
	mpVulkanRenderer = NULL;
	mcRasteriser.Kill();
	mcRasterFactory.Kill();
	mcVulkanFactory.Kill();
	mcMeshesWanted.Kill();
	mszName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// pcView is told when the scene is another, or has changed, for as long as
// it lasts.
//
//////////////////////////////////////////////////////////////////////////
void CViewedScene::AddView(CSceneCanvasDraw* pcView)
{
	maViews.Compact();
	maViews.Add(pcView);
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
size CViewedScene::NumViews(void)
{
	maViews.Compact();
	return maViews.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// NULL if that one has gone.  It isn't held, as it may still be being made.
//
//////////////////////////////////////////////////////////////////////////
CSceneCanvasDraw* CViewedScene::GetView(size uiIndex)
{
	return (CSceneCanvasDraw*)maViews.GetWeak(uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
// Every view is drawn again; bChanged is whether the scene has changed.
//
//////////////////////////////////////////////////////////////////////////
void CViewedScene::Redraw(bool bChanged)
{
	CSceneCanvasDraw*	pcView;
	size				i;

	for (i = 0; i < maViews.NumElements(); i++)
	{
		pcView = GetView(i);
		if (pcView)
		{
			pcView->SceneRedraw(bChanged);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Before a scene is set or read: false has it drawn by the rasteriser
// whether or not there's a device for Vulkan, which is then never looked
// for.
//
//////////////////////////////////////////////////////////////////////////
void CViewedScene::UseVulkan(bool bUse)
{
	mbUseVulkan = bUse;
}


//////////////////////////////////////////////////////////////////////////
//
// Before a scene is set or read: the device the window's canvases are on,
// which Vulkan draws the scene on rather than on a device of its own.
// NULL for its own.
//
//////////////////////////////////////////////////////////////////////////
void CViewedScene::SetVulkanDevice(Ptr<CVulkanDevice> pDevice)
{
	mpVulkanDevice = pDevice;
}


//////////////////////////////////////////////////////////////////////////
//
// Reads the scene, starts its animations and sets the views.  False if it
// can't be read, which leaves what was drawn.
//
//////////////////////////////////////////////////////////////////////////
bool CViewedScene::ReadScene(const char* szFilename)
{
	CFileUtil	cFileUtil;
	Ptr<CScene>	pScene;
	CChars		szName;

	pScene = OLMalloc<CScene>(Lifetime());
	if (!pScene->ReadFile(szFilename))
	{
		return false;
	}
	szName.Init();
	cFileUtil.GetFileName(&szName, szFilename);
	SetScene(pScene, szName.Text());
	szName.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A scene made rather than read: each view starts as a read one's does,
// from its first camera or framed on it.
//
//////////////////////////////////////////////////////////////////////////
void CViewedScene::SetScene(Ptr<CScene> pScene, const char* szName)
{
	CSceneCanvasDraw*	pcView;
	size				i;

	mpScene = pScene;
	mszName.Set(szName);
	mpPick = OTMalloc<CScenePick>(mpScene);
	mpPicked = NULL;

	MakePlayers();
	Pose(0.0f);
	miLastPose = 0;
	MeasureBounds();

	mpRasterScene = NULL;
	mbVulkan = false;
	if (mbUseVulkan)
	{
		MakeVulkanScene(mpVulkanRenderer.IsNotNull() ? mpVulkanRenderer->GetVulkanDevice() : mpVulkanDevice);
	}

	for (i = 0; i < maViews.NumElements(); i++)
	{
		pcView = GetView(i);
		if (pcView)
		{
			pcView->SceneStarted();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The Vulkan renderer and what it draws, on pDevice (a window's) or, if
// NULL, on a device of its own.
//
//////////////////////////////////////////////////////////////////////////
void CViewedScene::MakeVulkanScene(Ptr<CVulkanDevice> pDevice)
{
	mpVulkanScene = NULL;
	if (pDevice.IsNull())
	{
		mpVulkanRenderer = mcVulkanFactory.CreateRenderer();
	}
	else
	{
		mpVulkanRenderer = OTMalloc<CVulkanRenderer>(pDevice);
	}
	mbVulkan = mpVulkanRenderer->IsReady();
	if (mbVulkan)
	{
		mpVulkanScene = OTMalloc<CRenderScene>(mpScene, &mcVulkanFactory, mpVulkanRenderer);
		mbMeshesWanted = true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The Vulkan renderer is moved to a canvas's device, if it isn't on it.
// False if it isn't drawn with Vulkan, or can't be on that device.
//
//////////////////////////////////////////////////////////////////////////
bool CViewedScene::UseDevice(Ptr<CVulkanDevice> pDevice)
{
	if (!mbVulkan)
	{
		return false;
	}
	if (&pDevice != &mpVulkanRenderer->GetVulkanDevice())
	{
		MakeVulkanScene(pDevice);
		if (!mbVulkan)
		{
			//Not on that device, so not on any: the rasteriser draws it.
			mpVulkanRenderer = NULL;
		}
	}
	return mbVulkan;
}


//////////////////////////////////////////////////////////////////////////
//
// What the renderer it's drawn with has made of the scene.  The
// rasteriser's is made the first time it's to draw, its scale making the
// scene's radius VIEWED_RASTER_UNITS of its units.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CRenderScene> CViewedScene::GetRenderScene(void)
{
	int32	iScale;

	if (!mbVulkan && mpRasterScene.IsNull())
	{
		iScale = (int32)(VIEWED_RASTER_UNITS / mfRadius);
		mcRasterFactory.Init((iScale > 0) ? iScale : 1);
		mpRasterScene = OTMalloc<CRenderScene>(mpScene, &mcRasterFactory, mcRasterFactory.CreateRenderer());
		mbMeshesWanted = true;
	}
	return FindRenderScene();
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
CRasteriser* CViewedScene::GetRasteriser(void)
{
	return &mcRasteriser;
}


//////////////////////////////////////////////////////////////////////////
//
// NULL before the rasteriser has first drawn, or a scene is set.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CRenderScene> CViewedScene::FindRenderScene(void) const
{
	return mbVulkan ? mpVulkanScene : mpRasterScene;
}


//////////////////////////////////////////////////////////////////////////
//
// Before each frame: the renderer's first asks for the meshes made
// elsewhere.
//
//////////////////////////////////////////////////////////////////////////
void CViewedScene::GiveMeshes(void)
{
	if (mbMeshesWanted)
	{
		mbMeshesWanted = false;
		mcMeshesWanted.Call(this);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What the statuses call the scene (NULL keeps the name it has), and that
// it changed: its meshes' editors' counters say what to make again, and
// every view is drawn again.
//
//////////////////////////////////////////////////////////////////////////
void CViewedScene::SceneChanged(const char* szName)
{
	if (szName != NULL)
	{
		mszName.Set(szName);
	}
	mbBoundsStale = true;
	Redraw(true);
}


//////////////////////////////////////////////////////////////////////////
//
// pCooked is the editor's output as the editor is now, cooked elsewhere
// (on the thread that made the output, say): whichever renderer draws the
// scene makes the editor's next mesh of it, without the editor being
// asked for its output or that being cooked as a view is drawn (see
// CRenderScene::SetCooked).  Before the rasteriser has first drawn there
// is nothing to give it to, and it is cooked then as it would be.
//
//////////////////////////////////////////////////////////////////////////
void CViewedScene::SetCooked(Ptr<CMeshEditor> pEditor, Ptr<CCookedMesh> pCooked)
{
	Ptr<CRenderScene>	pRenderScene;

	pRenderScene = FindRenderScene();
	if (pRenderScene.IsNotNull())
	{
		pRenderScene->SetCooked(pEditor, pCooked);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// pEditor's instances are picked, and their bounds found, by pMade, and
// it isn't asked for its output for either (CScenePick::SetMade); NULL
// for it to be asked.  There must be a scene.
//
//////////////////////////////////////////////////////////////////////////
void CViewedScene::SetMade(Ptr<CMeshEditor> pEditor, Ptr<CScenePickMade> pMade)
{
	mpPick->SetMade(pEditor, pMade);
}


//////////////////////////////////////////////////////////////////////////
//
// The mesh drawn for pEditor is kept though the editor has changed, until
// it's given the editor's next (SetCooked; CRenderScene::KeepMesh).
// Before the rasteriser has first drawn there is nothing to keep.
//
//////////////////////////////////////////////////////////////////////////
void CViewedScene::KeepMesh(Ptr<CMeshEditor> pEditor)
{
	Ptr<CRenderScene>	pRenderScene;

	pRenderScene = FindRenderScene();
	if (pRenderScene.IsNotNull())
	{
		pRenderScene->KeepMesh(pEditor);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Every view is drawn by the other renderer.  It can't be switched with no
// device for Vulkan.
//
//////////////////////////////////////////////////////////////////////////
void CViewedScene::SwitchRenderer(void)
{
	CSceneCanvasDraw*	pcView;
	size				i;

	if (mpVulkanRenderer.IsNull() || !mpVulkanRenderer->IsReady())
	{
		return;
	}
	mbVulkan = !mbVulkan;
	mbMeshesWanted = true;
	for (i = 0; i < maViews.NumElements(); i++)
	{
		pcView = GetView(i);
		if (pcView)
		{
			pcView->RendererSwitched();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CViewedScene::SwitchPlaying(void)
{
	mbPlaying = !mbPlaying;
	Redraw(false);
}


CComponentEvent<CViewedScene>* CViewedScene::GetMeshesWantedEvent(void) { return &mcMeshesWanted; }
Ptr<CScene> CViewedScene::GetScene(void) const { return mpScene; }
const char* CViewedScene::GetSceneName(void) const { return mszName.Text(); }
bool CViewedScene::IsVulkan(void) const { return mbVulkan; }
bool CViewedScene::IsPlaying(void) const { return mbPlaying; }
bool CViewedScene::HasAnimations(void) { return mapPlayers.NumElements() > 0; }
Ptr<CInstanceMesh> CViewedScene::GetPicked(void) const { return mpPicked; }
uint32 CViewedScene::GetPose(void) const { return muiPose; }
SFloat32Vec3 CViewedScene::GetCentre(void) const { return msCentre; }
float32 CViewedScene::GetRadius(void) const { return mfRadius; }


//////////////////////////////////////////////////////////////////////////
//
// What it's drawn with, for a status.  There must be a scene.
//
//////////////////////////////////////////////////////////////////////////
void CViewedScene::AppendRenderer(CChars* pszDest)
{
	if (mbVulkan)
	{
		pszDest->Append("Vulkan on ");
		pszDest->Append(mpVulkanRenderer->GetDeviceName());
	}
	else if (mpVulkanRenderer.IsNotNull() && mpVulkanRenderer->IsReady())
	{
		pszDest->Append("the raster renderer");
	}
	else
	{
		pszDest->Append("the raster renderer, as there's no device with Vulkan 1.3");
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The device Vulkan draws the scene on: NULL if it isn't drawn by Vulkan.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CVulkanDevice> CViewedScene::GetVulkanDevice(void)
{
	if (!mbVulkan || mpVulkanRenderer.IsNull())
	{
		return NULL;
	}
	return mpVulkanRenderer->GetVulkanDevice();
}


//////////////////////////////////////////////////////////////////////////
//
// A skeleton's animation is played on each instance of the skeleton, and
// the scene's own on the scene.
//
//////////////////////////////////////////////////////////////////////////
void CViewedScene::MakePlayers(void)
{
	Ptr<CSceneAnimation>	pAnimation;
	Ptr<CInstance>			pInstance;
	size					i;
	size					j;

	mapPlayers.RemoveAll();
	for (i = 0; i < mpScene->mapAnimations.NumElements(); i++)
	{
		pAnimation = mpScene->mapAnimations.Get(i);
		if (pAnimation->mpSkeleton.IsNull())
		{
			mapPlayers.Add(OLMalloc<CAnimationPlayer>(Lifetime(), pAnimation, true));
		}
		else
		{
			for (j = 0; j < mpScene->mapInstances.NumElements(); j++)
			{
				pInstance = mpScene->mapInstances.Get(j);
				if (pInstance->mpSkeleton == pAnimation->mpSkeleton)
				{
					mapPlayers.Add(OLMalloc<CAnimationPlayer>(Lifetime(), pAnimation, pInstance, true));
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The animations moved on by fSeconds, and the scene's connections placed.
//
//////////////////////////////////////////////////////////////////////////
void CViewedScene::Pose(float32 fSeconds)
{
	Ptr<CAnimationPlayer>	pPlayer;
	size					i;

	muiPose++;
	for (i = 0; i < mapPlayers.NumElements(); i++)
	{
		pPlayer = mapPlayers.Get(i);
		pPlayer->Advance(fSeconds);
		pPlayer->Apply();
	}
	mpScene->UpdateConnections();
}


//////////////////////////////////////////////////////////////////////////
//
// Before a view is drawn, at iNow: puiPose is the pose it last drew.  If
// that's still the one there is, the animations are moved on by the time
// since they last were, or none for the first; if another view has moved
// them on since, theirs is the pose it shows.
//
//////////////////////////////////////////////////////////////////////////
void CViewedScene::Advance(int64 iNow, uint32* puiPose)
{
	float32	fSeconds;

	if (*puiPose != muiPose)
	{
		*puiPose = muiPose;
		mpScene->UpdateConnections();
		return;
	}

	fSeconds = 0;
	if ((miLastPose != 0) && mbPlaying)
	{
		fSeconds = (float32)(iNow - miLastPose) / 1000.0f;
		if (fSeconds > VIEWED_LONGEST_STEP)
		{
			fSeconds = VIEWED_LONGEST_STEP;
		}
	}
	miLastPose = iNow;
	Pose(fSeconds);
	*puiPose = muiPose;
}


//////////////////////////////////////////////////////////////////////////
//
// The bounds found again if the scene changed (SceneChanged), when the
// meshes' editors hold their outputs (as SceneChanged's caller has given
// them), so nothing is made again.
//
//////////////////////////////////////////////////////////////////////////
void CViewedScene::FindBounds(void)
{
	if (mbBoundsStale)
	{
		MeasureBounds();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The middle of where the scene's meshes are posed, and how far they go
// from it.
//
//////////////////////////////////////////////////////////////////////////
void CViewedScene::MeasureBounds(void)
{
	Ptr<CInstance>	pInstance;
	SFloat32Bounds	sWorld;
	SFloat32Vec3	sOut;
	float32			fRadius;
	size			i;
	size			j;

	sWorld.Init();
	for (i = 0; i < mpScene->mapInstances.NumElements(); i++)
	{
		pInstance = mpScene->mapInstances.Get(i);
		for (j = 0; j < pInstance->mapMeshes.NumElements(); j++)
		{
			mpPick->AddBounds(&pInstance->mapMeshes.Get(j), &sWorld);
		}
	}
	mbBoundsStale = false;
	msCentre.Init(0, 0, 0);
	mfRadius = 1.0f;
	if (sWorld.IsEmpty())
	{
		return;
	}

	sWorld.GetCenter(&msCentre);
	sOut = sWorld.sMaximum - msCentre;
	fRadius = sqrtf(sOut.x * sOut.x + sOut.y * sOut.y + sOut.z * sOut.z);
	mfRadius = (fRadius > 0) ? fRadius : 1.0f;
}


//////////////////////////////////////////////////////////////////////////
//
// The instance mesh the ray meets first, as the scene is posed now, kept
// for the statuses; NULL for none, or for no ray.  psHit, if it isn't NULL,
// is given what was met when something was.  What fPass passes over is
// picked through.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CInstanceMesh> CViewedScene::Pick(SFloat32Ray* psRay, SScenePickHit* psHit, ScenePickPassFunc fPass, void* pvPass)
{
	SScenePickHit	sHit;

	mpPicked = NULL;
	if ((psRay != NULL) && mpScene.IsNotNull() && mpPick->Pick(psRay, FLOAT32_BOUNDS_LARGEST, &sHit, fPass, pvPass))
	{
		mpPicked = sHit.pcInstanceMesh;
		if (psHit != NULL)
		{
			*psHit = sHit;
		}
	}
	return mpPicked;
}

