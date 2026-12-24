/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SceneLib

Codaphela SceneLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SceneLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SceneLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include <string.h>
#include "BaseLib/ArrayChars.h"
#include "BaseLib/Logger.h"
#include "BaseLib/LogString.h"
#include "StandardLib/Objects.h"
#include "ImageChannel.h"
#include "MeshUnwrap.h"
#include "SceneFileMesh.h"
#include "Scene.h"


//How much of reading a scene file (CSceneFileLoad::Read) is done as each of its lists is, of WORK_PROGRESS_WHOLE.
#define SCENE_READ_SKELETONS	1600
#define SCENE_READ_CONNECTIONS	3350
#define SCENE_READ_IMAGES		3750
#define SCENE_READ_MESHES		7350
#define SCENE_READ_ANIMATIONS	9600


#define SCENE_IMAGE_RGBA	"RGBA"
#define SCENE_IMAGE_RGB		"RGB"
#define SCENE_IMAGE_ALPHA	"A"


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static bool IsSceneFileImageChannel(CImage* pcImage, size uiIndex, size uiChannel)
{
	return pcImage->GetChannelAtIndex(uiIndex)->iChannel == uiChannel;
}


//////////////////////////////////////////////////////////////////////////
//
// The channels of an image a scene file can hold as it is, or NULL: it has
// to be bytes in that order.  A normal's x, y and z (a bake's bump image)
// are held as red, green and blue, as a normal map is in any image file,
// and read back as those: a material's bump image is normals either way.
//
//////////////////////////////////////////////////////////////////////////
static const char* GetSceneFileImageChannels(CImage* pcImage)
{
	if (pcImage->GetPrimitiveType() != PT_uint8)
	{
		return NULL;
	}
	if ((pcImage->NumChannels() >= 3) && IsSceneFileImageChannel(pcImage, 0, IMAGE_DIFFUSE_RED) && IsSceneFileImageChannel(pcImage, 1, IMAGE_DIFFUSE_GREEN) && IsSceneFileImageChannel(pcImage, 2, IMAGE_DIFFUSE_BLUE))
	{
		if (pcImage->NumChannels() == 3)
		{
			return SCENE_IMAGE_RGB;
		}
		if ((pcImage->NumChannels() == 4) && IsSceneFileImageChannel(pcImage, 3, IMAGE_OPACITY))
		{
			return SCENE_IMAGE_RGBA;
		}
		return NULL;
	}
	if ((pcImage->NumChannels() == 3) && IsSceneFileImageChannel(pcImage, 0, IMAGE_NORMAL_X) && IsSceneFileImageChannel(pcImage, 1, IMAGE_NORMAL_Y) && IsSceneFileImageChannel(pcImage, 2, IMAGE_NORMAL_Z))
	{
		return SCENE_IMAGE_RGB;
	}
	if ((pcImage->NumChannels() == 1) && IsSceneFileImageChannel(pcImage, 0, IMAGE_OPACITY))
	{
		return SCENE_IMAGE_ALPHA;
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Where in a list's progress its uiDone'th of uiTotal begins, each the
// same share.
//
//////////////////////////////////////////////////////////////////////////
static uint16 SceneFileShare(size uiDone, size uiTotal)
{
	return (uint16)((uint32)WORK_PROGRESS_WHOLE * uiDone / uiTotal);
}


//A scene file's lists, as a scene's objects hold them: what is read or written, in the order the file has it.  A
//file refers to each by its place in these.  This holds Ptrs, so it's an object.
class CSceneFileLists : public CObject
{
CONSTRUCTABLE(CSceneFileLists);
DESTRUCTABLE(CSceneFileLists);
public:
	CArray<CSkeleton>	mapSkeletons;
	CArray<CConnection>	mapConnections;
	CArray<CImage>		mapImages;
	CArrayChars			maszImageNames;
	CArrayMaterial		mapMaterials;
	CArray<CMeshEditor>	mapEditors;

	void	Init(void);
	void	Free(void) override;
	void	Class(void) override;
};


class CSceneFileLoad : public CSceneFileLists
{
CONSTRUCTABLE(CSceneFileLoad);
DESTRUCTABLE(CSceneFileLoad);
public:
	CSceneFileReader	mcReader;
	ELifetime			meLifetime;  //The scene's: what is read is made as the scene is.

	void	Init(ELifetime eLifetime, const char* szFilename);
	void	Free(void) override;
	void	Class(void) override;

	bool	Read(CScene* pcScene, CWorkProgress* pcProgress);

protected:
	bool				ReadSkeletons(CWorkProgress* pcProgress);
	bool				ReadConnections(CWorkProgress* pcProgress);
	bool				ReadImages(CWorkProgress* pcProgress);
	bool				ReadMaterials(void);
	bool				ReadMeshes(CWorkProgress* pcProgress);
	bool				ReadLights(CScene* pcScene);
	bool				ReadCameras(CScene* pcScene);
	bool				ReadAnimations(CScene* pcScene, CWorkProgress* pcProgress);
	bool				ReadInstances(CScene* pcScene, CWorkProgress* pcProgress);
	bool				ReadInstanceMesh(CInstance* pcInstance);
	bool				ReadParticles(CScene* pcScene);
	Ptr<CConnection>	GetAttached(void);
	Ptr<CSkeleton>		GetSkeleton(int32 iSkeleton, const char* szWhat);
	Ptr<CBone>			GetBone(Ptr<CSkeleton> pSkeleton, int32 iBone, const char* szWhat);
};


//What's written, in the order it's found in the scene.
class CSceneFileSave : public CSceneFileLists
{
CONSTRUCTABLE(CSceneFileSave);
DESTRUCTABLE(CSceneFileSave);
public:
	CSceneFileWriter	mcWriter;

	void	Init(const char* szFilename);
	void	Free(void) override;
	void	Class(void) override;

	bool	Write(CScene* pcScene);

protected:
	void	GatherMaterial(Ptr<CMaterial> pMaterial);
	void	GatherEditor(Ptr<CMeshEditor> pEditor);
	void	GatherConnection(Ptr<CConnection> pConnection);
	void	Gather(CScene* pcScene);
	void	WriteSkeletons(void);
	bool	WriteMeshes(void);
	bool	WriteImages(void);
	void	WriteMaterials(void);
	bool	WriteConnections(void);
	void	WriteLights(CScene* pcScene);
	void	WriteCameras(CScene* pcScene);
	bool	WriteAnimations(CScene* pcScene);
	void	WriteInstances(CScene* pcScene);
	void	WriteParticles(CScene* pcScene);
};


//////////////////////////////////////////////////////////////////////////
//
// The place of an object in a list, adding it if it isn't there.  What's
// in a file is few enough that looking through them is fine.
//
//////////////////////////////////////////////////////////////////////////
template<class M>
static int32 SceneFileIndex(CArray<M>* papList, Ptr<M> pObject, bool bAdd)
{
	size	i;
	size	uiNum;

	if (pObject.IsNull())
	{
		return SCENE_FILE_NONE;
	}

	uiNum = papList->NumElements();
	for (i = 0; i < uiNum; i++)
	{
		if (&papList->Get(i) == &pObject)
		{
			return (int32)i;
		}
	}
	if (!bAdd)
	{
		return SCENE_FILE_NONE;
	}
	papList->Add(pObject);
	return (int32)uiNum;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void SceneFileColourToARGB(CImageColourARGB* pcDest, float32* pafRGBA)
{
	pcDest->Init(pafRGBA[3], pafRGBA[0], pafRGBA[1], pafRGBA[2]);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void SceneFileColourFromARGB(float32* pafRGBA, CImageColourARGB* pcSource)
{
	pafRGBA[0] = pcSource->mfRed;
	pafRGBA[1] = pcSource->mfGreen;
	pafRGBA[2] = pcSource->mfBlue;
	pafRGBA[3] = pcSource->mfAlpha;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSceneFileLists::Init(void)
{
	PreInit();

	mapSkeletons.Init();
	mapConnections.Init();
	mapImages.Init();
	maszImageNames.Init();
	mapMaterials.Init();
	mapEditors.Init();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSceneFileLists::Free(void)
{
	maszImageNames.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSceneFileLists::Class(void)
{
	Transient();  //A scene file's lists while it is read or written: never saved.
	M_Embedded(mapSkeletons);
	M_Embedded(mapConnections);
	M_Embedded(mapImages);
	M_Embedded(mapMaterials);
	M_Embedded(mapEditors);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSceneFileLoad::Init(ELifetime eLifetime, const char* szFilename)
{
	PreInit();

	CSceneFileLists::Init();
	meLifetime = eLifetime;
	mcReader.Init(szFilename);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSceneFileLoad::Free(void)
{
	mcReader.Kill();
	CSceneFileLists::Free();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSceneFileLoad::Class(void)
{
	CSceneFileLists::Class();
	U_Enum(meLifetime);
}


//////////////////////////////////////////////////////////////////////////
//
// NULL, having failed, if iSkeleton isn't one of the file's.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSkeleton> CSceneFileLoad::GetSkeleton(int32 iSkeleton, const char* szWhat)
{
	if ((iSkeleton < 0) || ((size)iSkeleton >= mapSkeletons.NumElements()))
	{
		gcLogger.Error2(__METHOD__, " ", szWhat, " has skeleton [", IntToString(iSkeleton), "], but the file has ", SizeToString(mapSkeletons.NumElements()), ".", NULL);
		return NULL;
	}
	return mapSkeletons.Get((size)iSkeleton);
}


//////////////////////////////////////////////////////////////////////////
//
// NULL, having failed, if iBone isn't one of pSkeleton's.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CBone> CSceneFileLoad::GetBone(Ptr<CSkeleton> pSkeleton, int32 iBone, const char* szWhat)
{
	if (pSkeleton.IsNull())
	{
		return NULL;
	}
	if ((iBone < 0) || ((size)iBone >= pSkeleton->NumBones()))
	{
		gcLogger.Error2(__METHOD__, " ", szWhat, " has bone [", IntToString(iBone), "], but skeleton [", pSkeleton->mszName.Text(), "] has ", SizeToString(pSkeleton->NumBones()), ".", NULL);
		return NULL;
	}
	return pSkeleton->GetBone((size)iBone);
}


//////////////////////////////////////////////////////////////////////////
//
// A bone's parent comes before it, so it's already made.
//
//////////////////////////////////////////////////////////////////////////
bool CSceneFileLoad::ReadSkeletons(CWorkProgress* pcProgress)
{
	Ptr<CSkeleton>	pSkeleton;
	Ptr<CBone>		pParent;
	CChars			szName;
	SFloat4x4		sLocal;
	size			i;
	size			j;
	int32			iParent;
	CWorkProgress	cSkeleton;

	for (i = 0; i < mcReader.NumSkeletons(); i++)
	{
		cSkeleton.Init(pcProgress, SceneFileShare(i, mcReader.NumSkeletons()), SceneFileShare(i + 1, mcReader.NumSkeletons()));
		pSkeleton = OLMalloc<CSkeleton>(meLifetime);
		ReturnOnFalse(mcReader.BeginSkeleton(i));
		ReturnOnFalse(mcReader.ReadName(&pSkeleton->mszName));
		for (j = 0; j < mcReader.NumBones(); j++)
		{
			cSkeleton.Step(j, mcReader.NumBones());
			ReturnOnFalse(mcReader.BeginBone(j));
			szName.Init();
			mcReader.ReadName(&szName);
			sLocal.Identity();
			mcReader.ReadLocalMatrix((float32*)&sLocal);
			iParent = mcReader.GetParent();
			pParent = NULL;
			if (iParent != SCENE_FILE_NONE)
			{
				if ((iParent < 0) || ((size)iParent >= j))
				{
					gcLogger.Error2(__METHOD__, " Bone [", szName.Text(), "] of skeleton [", pSkeleton->mszName.Text(), "] has a parent that isn't a bone before it.", NULL);
					szName.Kill();
					return false;
				}
				pParent = pSkeleton->GetBone((size)iParent);
			}
			pSkeleton->AddBone(szName.Text(), pParent, &sLocal);
			szName.Kill();
			ReturnOnFalse(mcReader.End());
		}
		ReturnOnFalse(mcReader.End());
		mapSkeletons.Add(pSkeleton);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A connection's parent can come after it, so they're all made first.
// What's missing from a file keeps its default, as it does below.
//
//////////////////////////////////////////////////////////////////////////
bool CSceneFileLoad::ReadConnections(CWorkProgress* pcProgress)
{
	Ptr<CConnection>	pConnection;
	size				uiNum;
	size				i;
	int32				iParent;
	int32				iSkeleton;
	int32				iBone;

	uiNum = mcReader.NumConnections();
	for (i = 0; i < uiNum; i++)
	{
		mapConnections.Add(OLMalloc<CConnection>(meLifetime));
	}
	for (i = 0; i < uiNum; i++)
	{
		pcProgress->Step(i, uiNum);
		pConnection = mapConnections.Get(i);
		ReturnOnFalse(mcReader.BeginConnection(i));
		ReturnOnFalse(mcReader.ReadName(&pConnection->mszName));
		mcReader.ReadWorldMatrix((float32*)&pConnection->msWorldMatrix);
		mcReader.ReadLocalMatrix((float32*)&pConnection->msLocalMatrix);
		pConnection->mbParity = mcReader.GetParity();
		iParent = mcReader.GetParent();
		if (iParent != SCENE_FILE_NONE)
		{
			pConnection->mpParent = mapConnections.Get((size)iParent);
		}
		if (mcReader.GetSkeletonBone(&iSkeleton, &iBone))
		{
			pConnection->mpBone = GetBone(GetSkeleton(iSkeleton, pConnection->mszName.Text()), iBone, pConnection->mszName.Text());
			ReturnOnFalse(pConnection->mpBone.IsNotNull());
		}
		ReturnOnFalse(mcReader.End());
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSceneFileLoad::ReadImages(CWorkProgress* pcProgress)
{
	Ptr<CImage>	pImage;
	CChars		szName;
	CChars		szChannels;
	int32		iWidth;
	int32		iHeight;
	size		i;

	for (i = 0; i < mcReader.NumImages(); i++)
	{
		pcProgress->Step(i, mcReader.NumImages());
		ReturnOnFalse(mcReader.BeginImage(i));
		szName.Init();
		szChannels.Init();
		if (!mcReader.ReadName(&szName) || !mcReader.ReadImageSize(&iWidth, &iHeight) || !mcReader.ReadChannels(&szChannels))
		{
			szChannels.Kill();
			szName.Kill();
			return false;
		}

		if (szChannels.Equals(SCENE_IMAGE_RGBA))
		{
			pImage = OLMalloc<CImage>(meLifetime, (uint32)iWidth, (uint32)iHeight, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, IMAGE_OPACITY, CHANNEL_STOP);
		}
		else if (szChannels.Equals(SCENE_IMAGE_RGB))
		{
			pImage = OLMalloc<CImage>(meLifetime, (uint32)iWidth, (uint32)iHeight, PT_uint8, IMAGE_DIFFUSE_RED, IMAGE_DIFFUSE_GREEN, IMAGE_DIFFUSE_BLUE, CHANNEL_STOP);
		}
		else if (szChannels.Equals(SCENE_IMAGE_ALPHA))
		{
			pImage = OLMalloc<CImage>(meLifetime, (uint32)iWidth, (uint32)iHeight, PT_uint8, IMAGE_OPACITY, CHANNEL_STOP);
		}
		else
		{
			gcLogger.Error2(__METHOD__, " Image [", szName.Text(), "] has channels [", szChannels.Text(), "] that aren't known.", NULL);
			szChannels.Kill();
			szName.Kill();
			return false;
		}
		if (!mcReader.ReadPixels((uint8*)pImage->GetData()) || !mcReader.End())
		{
			szChannels.Kill();
			szName.Kill();
			return false;
		}

		mapImages.Add(pImage);
		maszImageNames.Add(szName.Text());
		szChannels.Kill();
		szName.Kill();
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSceneFileLoad::ReadMaterials(void)
{
	Ptr<CMaterial>		pMaterial;
	CMaterialImage*		pcImage;
	CMaterialProperties*	psProperties;
	float32				afColour[4];
	int32				aiSources[MI_NumImages];
	size				i;
	int32				j;
	int32				iImage;

	for (i = 0; i < mcReader.NumMaterials(); i++)
	{
		pMaterial = OLMalloc<CMaterial>(meLifetime);
		psProperties = &pMaterial->msProperties;
		ReturnOnFalse(mcReader.BeginMaterial(i));
		ReturnOnFalse(mcReader.ReadName(&pMaterial->mszName));
		if (mcReader.ReadMaterialColour(SFMC_Diffuse, afColour))
		{
			SceneFileColourToARGB(&psProperties->mcDiffuseColour, afColour);
		}
		if (mcReader.ReadMaterialColour(SFMC_Ambient, afColour))
		{
			SceneFileColourToARGB(&psProperties->mcAmbientColour, afColour);
		}
		if (mcReader.ReadMaterialColour(SFMC_Emissive, afColour))
		{
			SceneFileColourToARGB(&psProperties->mcEmissiveColour, afColour);
		}
		if (mcReader.ReadMaterialColour(SFMC_Specular, afColour))
		{
			SceneFileColourToARGB(&psProperties->mcSpecularColour, afColour);
		}
		mcReader.ReadShininess(&psProperties->mfShininessPower, &psProperties->mfShininessBase);
		psProperties->meOpacity = (EMaterialOpacity)mcReader.GetMaterialOpacity(MO_Unknown);
		psProperties->meBumpSpace = (EBumpSpace)mcReader.GetMaterialBumpSpace(BS_Tangent);
		psProperties->mbTwoSided = mcReader.IsMaterialTwoSided();
		if (mcReader.ReadMaterialUVSources(aiSources, MI_NumImages))
		{
			for (j = 0; j < MI_NumImages; j++)
			{
				pMaterial->GetImage((EMaterialImage)j)->meUVSource = (EUVSource)aiSources[j];
			}
		}
		for (j = 0; j < MI_NumImages; j++)
		{
			iImage = mcReader.GetMaterialTexture((ESceneFileTexture)j);
			if (iImage != SCENE_FILE_NONE)
			{
				pcImage = pMaterial->GetImage((EMaterialImage)j);
				pcImage->mpImage = mapImages.Get((size)iImage);
				pcImage->mszImageName.Append(maszImageNames.GetText((size)iImage));
			}
		}
		ReturnOnFalse(mcReader.End());
		mapMaterials.Add(pMaterial);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSceneFileLoad::ReadMeshes(CWorkProgress* pcProgress)
{
	Ptr<CMeshEditor>	pEditor;
	CWorkProgress		cMesh;
	size				i;

	for (i = 0; i < mcReader.NumMeshes(); i++)
	{
		cMesh.Init(pcProgress, SceneFileShare(i, mcReader.NumMeshes()), SceneFileShare(i + 1, mcReader.NumMeshes()));
		pEditor = OLMalloc<CMeshEditor>(meLifetime, OLMalloc<CMesh>(meLifetime));
		ReturnOnFalse(ReadSceneFileMesh(&mcReader, i, &pEditor, &mapMaterials, &mapSkeletons, &cMesh));
		mapEditors.Add(pEditor);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// What a light, camera or track is attached to, NULL if it isn't.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CConnection> CSceneFileLoad::GetAttached(void)
{
	int32	iConnection;

	iConnection = mcReader.GetAttached();
	if (iConnection == SCENE_FILE_NONE)
	{
		return NULL;
	}
	return mapConnections.Get((size)iConnection);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSceneFileLoad::ReadLights(CScene* pcScene)
{
	Ptr<CLight>	pLight;
	float32		afColour[4];
	float32		afCone[2];
	size		i;

	for (i = 0; i < mcReader.NumLights(); i++)
	{
		pLight = OLMalloc<CLight>(meLifetime);
		ReturnOnFalse(mcReader.BeginLight(i));
		ReturnOnFalse(mcReader.ReadName(&pLight->mszName));
		pLight->meType = (ELightType)mcReader.GetLightType();
		pLight->meDecay = (ELightDecayType)mcReader.GetLightDecay();
		pLight->mbCastShadows = mcReader.GetShadows();
		if (mcReader.ReadLightCone(afCone))
		{
			pLight->mfConeInner = afCone[0];
			pLight->mfConeOuter = afCone[1];
		}
		if (mcReader.ReadLightColour(afColour))
		{
			SceneFileColourToARGB(&pLight->msColour, afColour);
		}
		mcReader.ReadLightValues(&pLight->mfDecayStart, &pLight->mfRange, &pLight->mfIntensity);
		pLight->mpConnection = GetAttached();
		ReturnOnFalse(mcReader.End());
		pcScene->mapLights.Add(pLight);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSceneFileLoad::ReadCameras(CScene* pcScene)
{
	Ptr<CCamera>	pCamera;
	size			i;

	for (i = 0; i < mcReader.NumCameras(); i++)
	{
		pCamera = OLMalloc<CCamera>(meLifetime);
		ReturnOnFalse(mcReader.BeginCamera(i));
		ReturnOnFalse(mcReader.ReadName(&pCamera->mszName));
		pCamera->meCameraType = (mcReader.GetCameraType() == SFCT_Orthographic) ? CAT_Orthonormal : CAT_Perspective;
		mcReader.ReadLens(&pCamera->mfFOV, &pCamera->mfNear, &pCamera->mfFar);
		pCamera->mpConnection = GetAttached();
		ReturnOnFalse(mcReader.End());
		pcScene->mapCameras.Add(pCamera);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A skeleton's animation's tracks move its bones, and the scene's own's
// move connections.
//
//////////////////////////////////////////////////////////////////////////
bool CSceneFileLoad::ReadAnimations(CScene* pcScene, CWorkProgress* pcProgress)
{
	Ptr<CSceneAnimation>		pAnimation;
	Ptr<CConnectionAnimation>	pTrack;
	CArrayLargeTemplatePrimitive<float32>	afTimes;
	CArrayLargeTemplatePrimitive<float32>	af4x4s;
	CWorkProgress				cAnimation;
	size						i;
	size						j;
	size						k;

	for (i = 0; i < mcReader.NumAnimations(); i++)
	{
		cAnimation.Init(pcProgress, SceneFileShare(i, mcReader.NumAnimations()), SceneFileShare(i + 1, mcReader.NumAnimations()));
		pAnimation = OLMalloc<CSceneAnimation>(meLifetime);
		ReturnOnFalse(mcReader.BeginAnimation(i));
		ReturnOnFalse(mcReader.ReadName(&pAnimation->mszName));
		if (mcReader.GetAnimationSkeleton() != SCENE_FILE_NONE)
		{
			pAnimation->mpSkeleton = GetSkeleton(mcReader.GetAnimationSkeleton(), pAnimation->mszName.Text());
			ReturnOnFalse(pAnimation->mpSkeleton.IsNotNull());
		}
		for (j = 0; j < mcReader.NumTracks(); j++)
		{
			cAnimation.Step(j, mcReader.NumTracks());
			pTrack = OLMalloc<CConnectionAnimation>(meLifetime);
			ReturnOnFalse(mcReader.BeginTrack(j));
			if (pAnimation->IsSkeletal())
			{
				pTrack->mpBone = GetBone(pAnimation->mpSkeleton, mcReader.GetBone(), pAnimation->mszName.Text());
				ReturnOnFalse(pTrack->mpBone.IsNotNull());
			}
			else
			{
				pTrack->mpConnection = GetAttached();
			}

			afTimes.Init();
			af4x4s.Init();
			afTimes.Resize(mcReader.NumKeys());
			af4x4s.Resize(mcReader.NumKeys() * SCENE_FILE_FLOATS_IN_MATRIX);
			if (afTimes.NumElements() > 0)
			{
				ReturnOnFalse(mcReader.ReadKeyTimes(afTimes.GetData()));
				ReturnOnFalse(mcReader.ReadKeyMatrices(af4x4s.GetData()));
			}
			for (k = 0; k < afTimes.NumElements(); k++)
			{
				pTrack->AddKey((SFloat4x4*)(af4x4s.GetData() + k * SCENE_FILE_FLOATS_IN_MATRIX), afTimes.GetValue(k));
			}
			af4x4s.Kill();
			afTimes.Kill();

			ReturnOnFalse(mcReader.End());
			pAnimation->mapTracks.Add(pTrack);
		}
		ReturnOnFalse(mcReader.End());
		pcScene->mapAnimations.Add(pAnimation);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A mesh posed by its skin's bones is bound to the instance's connections
// for them.  Any other is given its connections by its slots.
//
//////////////////////////////////////////////////////////////////////////
bool CSceneFileLoad::ReadInstanceMesh(CInstance* pcInstance)
{
	Ptr<CInstanceMesh>		pInstanceMesh;
	CArraySceneFileIndex	aiSlots;
	CArraySceneFileIndex	aiMaterials;
	size					i;
	int32					iSlot;
	bool					bResult;

	pInstanceMesh = OLMalloc<CInstanceMesh>(meLifetime, mapEditors.Get((size)mcReader.GetInstanceMesh()));
	pInstanceMesh->BindBones(pcInstance);

	aiSlots.Init();
	aiMaterials.Init();
	aiSlots.Resize(mcReader.NumConnectionSlots());
	aiMaterials.Resize(mcReader.NumInstanceMaterials());
	if (aiSlots.NumElements() > 0)
	{
		ReturnOnFalse(mcReader.ReadConnectionSlots(aiSlots.GetData()));
	}
	if (aiMaterials.NumElements() > 0)
	{
		ReturnOnFalse(mcReader.ReadInstanceMaterials(aiMaterials.GetData()));
	}
	bResult = true;
	for (i = 0; bResult && !pInstanceMesh->IsSkinned() && (i < aiSlots.NumElements()); i++)
	{
		iSlot = aiSlots.GetValue(i);
		if ((iSlot < 0) || ((size)iSlot >= pcInstance->mapConnections.NumElements()))
		{
			bResult = gcLogger.Error2(__METHOD__, " Instance [", pcInstance->mszName.Text(), "] has a mesh using its connection ", IntToString(iSlot), ", but it has ", SizeToString(pcInstance->mapConnections.NumElements()), ".", NULL);
		}
		else
		{
			pInstanceMesh->mapConnections.Add(pcInstance->mapConnections.Get((size)iSlot));
		}
	}
	for (i = 0; bResult && (i < aiMaterials.NumElements()); i++)
	{
		pInstanceMesh->mapMaterials.Add((aiMaterials.GetValue(i) == SCENE_FILE_NONE) ? Ptr<CMaterial>() : mapMaterials.Get((size)aiMaterials.GetValue(i)));
	}
	aiMaterials.Kill();
	aiSlots.Kill();

	if (bResult)
	{
		pcInstance->mapMeshes.Add(pInstanceMesh);
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSceneFileLoad::ReadInstances(CScene* pcScene, CWorkProgress* pcProgress)
{
	Ptr<CInstance>			pInstance;
	CArraySceneFileIndex	aiConnections;
	size					i;
	size					j;

	for (i = 0; i < mcReader.NumInstances(); i++)
	{
		pcProgress->Step(i, mcReader.NumInstances());
		pInstance = OLMalloc<CInstance>(meLifetime);
		ReturnOnFalse(mcReader.BeginInstance(i));
		ReturnOnFalse(mcReader.ReadName(&pInstance->mszName));
		if (mcReader.GetInstanceSkeleton() != SCENE_FILE_NONE)
		{
			pInstance->mpSkeleton = GetSkeleton(mcReader.GetInstanceSkeleton(), pInstance->mszName.Text());
			ReturnOnFalse(pInstance->mpSkeleton.IsNotNull());
		}

		aiConnections.Init();
		aiConnections.Resize(mcReader.NumInstanceConnections());
		if (aiConnections.NumElements() > 0)
		{
			ReturnOnFalse(mcReader.ReadInstanceConnections(aiConnections.GetData()));
		}
		for (j = 0; j < aiConnections.NumElements(); j++)
		{
			pInstance->mapConnections.Add(mapConnections.Get((size)aiConnections.GetValue(j)));
		}
		aiConnections.Kill();

		for (j = 0; j < mcReader.NumInstanceMeshes(); j++)
		{
			ReturnOnFalse(mcReader.BeginInstanceMesh(j));
			ReturnOnFalse(ReadInstanceMesh(&pInstance));
			ReturnOnFalse(mcReader.End());
		}
		ReturnOnFalse(mcReader.End());
		pcScene->mapInstances.Add(pInstance);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Only a particle's position is needed.
//
//////////////////////////////////////////////////////////////////////////
bool CSceneFileLoad::ReadParticles(CScene* pcScene)
{
	Ptr<CSceneParticles>	pParticles;
	lsize					uiNum;
	size					i;
	int32					iMaterial;

	for (i = 0; i < mcReader.NumParticleSets(); i++)
	{
		pParticles = OLMalloc<CSceneParticles>(meLifetime);
		ReturnOnFalse(mcReader.BeginParticles(i));
		ReturnOnFalse(mcReader.ReadName(&pParticles->mszName));
		uiNum = mcReader.NumParticles();
		pParticles->mafPositions.Resize(uiNum * 3);
		ReturnOnFalse(mcReader.ReadParticlePositions(pParticles->mafPositions.GetData()));
		if (mcReader.NumParticleColours() > 0)
		{
			pParticles->mafColours.Resize(uiNum * 3);
			ReturnOnFalse(mcReader.ReadParticleColours(pParticles->mafColours.GetData()));
		}
		if (mcReader.NumParticleRadii() > 0)
		{
			pParticles->mafRadii.Resize(uiNum);
			ReturnOnFalse(mcReader.ReadParticleRadii(pParticles->mafRadii.GetData()));
		}
		if (mcReader.NumParticleIntensities() > 0)
		{
			pParticles->mafIntensities.Resize(uiNum);
			ReturnOnFalse(mcReader.ReadParticleIntensities(pParticles->mafIntensities.GetData()));
		}
		iMaterial = mcReader.GetParticleMaterial();
		if ((iMaterial >= 0) && ((size)iMaterial < mapMaterials.NumElements()))
		{
			pParticles->mpMaterial = mapMaterials.Get((size)iMaterial);
		}
		ReturnOnFalse(mcReader.End());
		pcScene->mapParticles.Add(pParticles);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Each list's share of the progress is what it takes of a skinned, walking
// figure's read (SCENE_READ_*): a scene with no animation, say, goes past
// its share at once.
//
//////////////////////////////////////////////////////////////////////////
bool CSceneFileLoad::Read(CScene* pcScene, CWorkProgress* pcProgress)
{
	CWorkProgress	cPart;

	ReturnOnFalse(mcReader.Open());
	pcScene->mfTexelsPerUnit = mcReader.GetTexelDensity();
	cPart.Init(pcProgress, 0, SCENE_READ_SKELETONS);
	ReturnOnFalse(ReadSkeletons(&cPart));
	cPart.Init(pcProgress, SCENE_READ_SKELETONS, SCENE_READ_CONNECTIONS);
	ReturnOnFalse(ReadConnections(&cPart));
	cPart.Init(pcProgress, SCENE_READ_CONNECTIONS, SCENE_READ_IMAGES);
	ReturnOnFalse(ReadImages(&cPart));
	ReturnOnFalse(ReadMaterials());
	cPart.Init(pcProgress, SCENE_READ_IMAGES, SCENE_READ_MESHES);
	ReturnOnFalse(ReadMeshes(&cPart));
	ReturnOnFalse(ReadLights(pcScene));
	ReturnOnFalse(ReadCameras(pcScene));
	cPart.Init(pcProgress, SCENE_READ_MESHES, SCENE_READ_ANIMATIONS);
	ReturnOnFalse(ReadAnimations(pcScene, &cPart));
	cPart.Init(pcProgress, SCENE_READ_ANIMATIONS, WORK_PROGRESS_WHOLE);
	ReturnOnFalse(ReadInstances(pcScene, &cPart));
	ReturnOnFalse(ReadParticles(pcScene));
	cPart.Step(1, 1);
	return !mcReader.Failed();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSceneFileSave::Init(const char* szFilename)
{
	PreInit();

	CSceneFileLists::Init();
	mcWriter.Init(szFilename);

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSceneFileSave::Free(void)
{
	mcWriter.Kill();
	CSceneFileLists::Free();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSceneFileSave::Class(void)
{
	CSceneFileLists::Class();
	M_Class();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSceneFileSave::GatherMaterial(Ptr<CMaterial> pMaterial)
{
	CMaterialImage*	pcImage;
	size			uiImages;
	int32			j;

	if (pMaterial.IsNull())
	{
		return;
	}

	SceneFileIndex<CMaterial>(&mapMaterials, pMaterial, true);
	for (j = 0; j < MI_NumImages; j++)
	{
		pcImage = pMaterial->GetImage((EMaterialImage)j);
		uiImages = mapImages.NumElements();
		SceneFileIndex<CImage>(&mapImages, pcImage->mpImage, true);
		if (mapImages.NumElements() != uiImages)
		{
			maszImageNames.Add(pcImage->mszImageName.Text());
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSceneFileSave::GatherEditor(Ptr<CMeshEditor> pEditor)
{
	CMeshMaterials*	pcMaterials;
	size			i;

	SceneFileIndex<CMeshEditor>(&mapEditors, pEditor, true);
	pcMaterials = &pEditor->mpMesh->mcMaterials;
	for (i = 0; i < pcMaterials->mapMaterials.NumElements(); i++)
	{
		GatherMaterial(pcMaterials->mapMaterials.Get(i));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Its parents come too, as a parent may have no one else that uses it.
//
//////////////////////////////////////////////////////////////////////////
void CSceneFileSave::GatherConnection(Ptr<CConnection> pConnection)
{
	Ptr<CConnection>	pParent;

	pParent = pConnection;
	while (pParent.IsNotNull())
	{
		SceneFileIndex<CConnection>(&mapConnections, pParent, true);
		pParent = pParent->mpParent;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A skeleton is reached through the instances and animations that have it.
// A skin's bones must be in one of those.
//
//////////////////////////////////////////////////////////////////////////
void CSceneFileSave::Gather(CScene* pcScene)
{
	Ptr<CInstance>			pInstance;
	Ptr<CInstanceMesh>		pInstanceMesh;
	Ptr<CSceneAnimation>	pAnimation;
	size					i;
	size					j;
	size					k;

	for (i = 0; i < pcScene->mapInstances.NumElements(); i++)
	{
		pInstance = pcScene->mapInstances.Get(i);
		SceneFileIndex<CSkeleton>(&mapSkeletons, pInstance->mpSkeleton, true);
		for (j = 0; j < pInstance->mapConnections.NumElements(); j++)
		{
			GatherConnection(pInstance->mapConnections.Get(j));
		}
		for (j = 0; j < pInstance->mapMeshes.NumElements(); j++)
		{
			pInstanceMesh = pInstance->mapMeshes.Get(j);
			GatherEditor(pInstanceMesh->mpEditor);
			for (k = 0; k < pInstanceMesh->mapMaterials.NumElements(); k++)
			{
				GatherMaterial(pInstanceMesh->mapMaterials.Get(k));
			}
		}
	}
	for (i = 0; i < pcScene->mapLights.NumElements(); i++)
	{
		GatherConnection(pcScene->mapLights.Get(i)->mpConnection);
	}
	for (i = 0; i < pcScene->mapParticles.NumElements(); i++)
	{
		GatherMaterial(pcScene->mapParticles.Get(i)->mpMaterial);
	}
	for (i = 0; i < pcScene->mapCameras.NumElements(); i++)
	{
		GatherConnection(pcScene->mapCameras.Get(i)->mpConnection);
	}
	for (i = 0; i < pcScene->mapAnimations.NumElements(); i++)
	{
		pAnimation = pcScene->mapAnimations.Get(i);
		SceneFileIndex<CSkeleton>(&mapSkeletons, pAnimation->mpSkeleton, true);
		for (j = 0; j < pAnimation->mapTracks.NumElements(); j++)
		{
			GatherConnection(pAnimation->mapTracks.Get(j)->mpConnection);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSceneFileSave::WriteSkeletons(void)
{
	Ptr<CSkeleton>	pSkeleton;
	Ptr<CBone>		pBone;
	size			i;
	size			j;

	for (i = 0; i < mapSkeletons.NumElements(); i++)
	{
		pSkeleton = mapSkeletons.Get(i);
		mcWriter.BeginSkeleton(pSkeleton->mszName.Text());
		for (j = 0; j < pSkeleton->NumBones(); j++)
		{
			pBone = pSkeleton->GetBone(j);
			mcWriter.WriteBone(pBone->mszName.Text(), pBone->mpParent.IsNull() ? SCENE_FILE_NONE : (int32)pBone->mpParent->muiIndex, (float32*)&pBone->msLocalMatrix);
		}
		mcWriter.EndSkeleton();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSceneFileSave::WriteMeshes(void)
{
	CArraySceneFileIndex	aiMaterials;
	Ptr<CMeshEditor>		pEditor;
	CMeshMaterials*			pcMaterials;
	size					i;
	size					j;
	bool					bResult;

	bResult = true;
	for (i = 0; (i < mapEditors.NumElements()) && bResult; i++)
	{
		pEditor = mapEditors.Get(i);
		pcMaterials = &pEditor->mpMesh->mcMaterials;
		aiMaterials.Init();
		for (j = 0; j < pcMaterials->mapMaterials.NumElements(); j++)
		{
			aiMaterials.Add(SceneFileIndex<CMaterial>(&mapMaterials, pcMaterials->mapMaterials.Get(j), false));
		}
		bResult = WriteSceneFileMesh(&mcWriter, &pEditor, &aiMaterials, &mapSkeletons);
		aiMaterials.Kill();
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// False for an image a file can't hold as it is.
//
//////////////////////////////////////////////////////////////////////////
bool CSceneFileSave::WriteImages(void)
{
	Ptr<CImage>	pImage;
	const char*	szChannels;
	size		i;

	for (i = 0; i < mapImages.NumElements(); i++)
	{
		pImage = mapImages.Get(i);
		szChannels = GetSceneFileImageChannels(&pImage);
		if (szChannels == NULL)
		{
			return gcLogger.Error2(__METHOD__, " Image [", maszImageNames.GetText(i), "] isn't bytes of RGBA, RGB, a normal's XYZ or A.", NULL);
		}
		mcWriter.BeginImage(maszImageNames.GetText(i));
		mcWriter.WritePixels((int32)pImage->GetWidth(), (int32)pImage->GetHeight(), szChannels, (uint8*)pImage->GetData());
		mcWriter.EndImage();
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSceneFileSave::WriteMaterials(void)
{
	Ptr<CMaterial>			pMaterial;
	CMaterialImage*			pcImage;
	CMaterialProperties*	psProperties;
	float32					afColour[4];
	int32					aiSources[MI_NumImages];
	size					i;
	int32					j;
	bool					bSources;

	for (i = 0; i < mapMaterials.NumElements(); i++)
	{
		pMaterial = mapMaterials.Get(i);
		psProperties = &pMaterial->msProperties;
		mcWriter.BeginMaterial(pMaterial->mszName.Text());
		SceneFileColourFromARGB(afColour, &psProperties->mcDiffuseColour);
		mcWriter.WriteMaterialColour(SFMC_Diffuse, afColour);
		SceneFileColourFromARGB(afColour, &psProperties->mcAmbientColour);
		mcWriter.WriteMaterialColour(SFMC_Ambient, afColour);
		SceneFileColourFromARGB(afColour, &psProperties->mcEmissiveColour);
		mcWriter.WriteMaterialColour(SFMC_Emissive, afColour);
		SceneFileColourFromARGB(afColour, &psProperties->mcSpecularColour);
		mcWriter.WriteMaterialColour(SFMC_Specular, afColour);
		mcWriter.WriteShininess(psProperties->mfShininessPower, psProperties->mfShininessBase);
		if (psProperties->meOpacity != MO_Unknown)
		{
			mcWriter.WriteMaterialOpacity(psProperties->meOpacity);
		}
		if (psProperties->meBumpSpace != BS_Tangent)
		{
			mcWriter.WriteMaterialBumpSpace(psProperties->meBumpSpace);
		}
		if (psProperties->mbTwoSided)
		{
			mcWriter.WriteMaterialTwoSided();
		}
		bSources = false;
		for (j = 0; j < MI_NumImages; j++)
		{
			aiSources[j] = (int32)pMaterial->GetImage((EMaterialImage)j)->meUVSource;
			bSources = bSources || (aiSources[j] != 0);
		}
		if (bSources)
		{
			mcWriter.WriteMaterialUVSources(aiSources, MI_NumImages);
		}
		for (j = 0; j < MI_NumImages; j++)
		{
			pcImage = pMaterial->GetImage((EMaterialImage)j);
			if (pcImage->mpImage.IsNotNull())
			{
				mcWriter.WriteMaterialTexture((ESceneFileTexture)j, SceneFileIndex<CImage>(&mapImages, pcImage->mpImage, false));
			}
		}
		mcWriter.EndMaterial();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// False for a connection playing a bone of a skeleton the scene hasn't.
//
//////////////////////////////////////////////////////////////////////////
bool CSceneFileSave::WriteConnections(void)
{
	Ptr<CConnection>	pConnection;
	size				i;
	int32				iSkeleton;
	int32				iBone;

	for (i = 0; i < mapConnections.NumElements(); i++)
	{
		pConnection = mapConnections.Get(i);
		if (pConnection->mpBone.IsNotNull() && !FindSceneFileBone(&mapSkeletons, pConnection->mpBone, &iSkeleton, &iBone))
		{
			return gcLogger.Error2(__METHOD__, " Connection [", pConnection->mszName.Text(), "] plays a bone of a skeleton no instance or animation has.", NULL);
		}
		mcWriter.BeginConnection(pConnection->mszName.Text());
		if (pConnection->mpParent.IsNotNull())
		{
			mcWriter.WriteParent(SceneFileIndex<CConnection>(&mapConnections, pConnection->mpParent, false));
		}
		mcWriter.WriteWorldMatrix((float32*)&pConnection->msWorldMatrix);
		mcWriter.WriteLocalMatrix((float32*)&pConnection->msLocalMatrix);
		mcWriter.WriteParity(pConnection->mbParity);
		if (pConnection->mpBone.IsNotNull())
		{
			mcWriter.WriteSkeletonBone(iSkeleton, iBone);
		}
		mcWriter.EndConnection();
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSceneFileSave::WriteLights(CScene* pcScene)
{
	Ptr<CLight>	pLight;
	float32		afColour[4];
	size		i;

	for (i = 0; i < pcScene->mapLights.NumElements(); i++)
	{
		pLight = pcScene->mapLights.Get(i);
		mcWriter.BeginLight(pLight->mszName.Text());
		mcWriter.WriteLightType((ESceneFileLightType)pLight->meType);
		SceneFileColourFromARGB(afColour, &pLight->msColour);
		mcWriter.WriteLightColour(afColour);
		mcWriter.WriteLightValues(pLight->mfDecayStart, pLight->mfRange, pLight->mfIntensity);
		mcWriter.WriteLightDecay((ESceneFileLightDecay)pLight->meDecay);
		mcWriter.WriteShadows(pLight->mbCastShadows);
		if (pLight->HasCone())
		{
			mcWriter.WriteLightCone(pLight->mfConeInner, pLight->mfConeOuter);
		}
		if (pLight->mpConnection.IsNotNull())
		{
			mcWriter.WriteAttached(SceneFileIndex<CConnection>(&mapConnections, pLight->mpConnection, false));
		}
		mcWriter.EndLight();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSceneFileSave::WriteCameras(CScene* pcScene)
{
	Ptr<CCamera>	pCamera;
	size			i;

	for (i = 0; i < pcScene->mapCameras.NumElements(); i++)
	{
		pCamera = pcScene->mapCameras.Get(i);
		mcWriter.BeginCamera(pCamera->mszName.Text());
		mcWriter.WriteCameraType((pCamera->meCameraType == CAT_Orthonormal) ? SFCT_Orthographic : SFCT_Perspective);
		mcWriter.WriteLens(pCamera->mfFOV, pCamera->mfNear, pCamera->mfFar);
		if (pCamera->mpConnection.IsNotNull())
		{
			mcWriter.WriteAttached(SceneFileIndex<CConnection>(&mapConnections, pCamera->mpConnection, false));
		}
		mcWriter.EndCamera();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A skeleton's animation's tracks are attached to its bones, and the
// scene's own's to connections.  False for a track whose bone isn't the
// animation's skeleton's.
//
//////////////////////////////////////////////////////////////////////////
bool CSceneFileSave::WriteAnimations(CScene* pcScene)
{
	Ptr<CSceneAnimation>				pAnimation;
	Ptr<CConnectionAnimation>			pTrack;
	SConnectionKey*						psKey;
	CArrayLargeTemplatePrimitive<float32>	afTimes;
	CArrayLargeTemplatePrimitive<float32>	af4x4s;
	size								i;
	size								j;
	size								k;
	int32								iAttached;

	for (i = 0; i < pcScene->mapAnimations.NumElements(); i++)
	{
		pAnimation = pcScene->mapAnimations.Get(i);
		for (j = 0; pAnimation->IsSkeletal() && (j < pAnimation->mapTracks.NumElements()); j++)
		{
			if (!pAnimation->mpSkeleton->Contains(pAnimation->mapTracks.Get(j)->mpBone))
			{
				return gcLogger.Error2(__METHOD__, " Animation [", pAnimation->mszName.Text(), "] has a track moving a bone that isn't its skeleton's.", NULL);
			}
		}
		mcWriter.BeginAnimation(pAnimation->mszName.Text(), SceneFileIndex<CSkeleton>(&mapSkeletons, pAnimation->mpSkeleton, false));
		for (j = 0; j < pAnimation->mapTracks.NumElements(); j++)
		{
			pTrack = pAnimation->mapTracks.Get(j);
			if (pAnimation->IsSkeletal())
			{
				iAttached = (int32)pTrack->mpBone->muiIndex;
			}
			else
			{
				iAttached = SceneFileIndex<CConnection>(&mapConnections, pTrack->mpConnection, false);
			}
			afTimes.Init();
			af4x4s.Init();
			for (k = 0; k < pTrack->NumKeys(); k++)
			{
				psKey = pTrack->GetKey(k);
				afTimes.Add(psKey->fTime);
				af4x4s.Add((float32*)&psKey->sMatrix, SCENE_FILE_FLOATS_IN_MATRIX);
			}
			mcWriter.WriteTrack(iAttached, afTimes.GetData(), af4x4s.GetData(), afTimes.NumElements());
			af4x4s.Kill();
			afTimes.Kill();
		}
		mcWriter.EndAnimation();
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSceneFileSave::WriteInstances(CScene* pcScene)
{
	Ptr<CInstance>			pInstance;
	Ptr<CInstanceMesh>		pInstanceMesh;
	CArraySceneFileIndex	aiConnections;
	CArraySceneFileIndex	aiSlots;
	CArraySceneFileIndex	aiMaterials;
	size					i;
	size					j;
	size					k;

	for (i = 0; i < pcScene->mapInstances.NumElements(); i++)
	{
		pInstance = pcScene->mapInstances.Get(i);
		mcWriter.BeginInstance(pInstance->mszName.Text());
		if (pInstance->mpSkeleton.IsNotNull())
		{
			mcWriter.WriteInstanceSkeleton(SceneFileIndex<CSkeleton>(&mapSkeletons, pInstance->mpSkeleton, false));
		}

		aiConnections.Init();
		for (j = 0; j < pInstance->mapConnections.NumElements(); j++)
		{
			aiConnections.Add(SceneFileIndex<CConnection>(&mapConnections, pInstance->mapConnections.Get(j), false));
		}
		mcWriter.WriteConnections(aiConnections.GetData(), aiConnections.NumElements());
		aiConnections.Kill();

		for (j = 0; j < pInstance->mapMeshes.NumElements(); j++)
		{
			pInstanceMesh = pInstance->mapMeshes.Get(j);
			aiSlots.Init();
			aiMaterials.Init();
			for (k = 0; !pInstanceMesh->IsSkinned() && (k < pInstanceMesh->mapConnections.NumElements()); k++)
			{
				aiSlots.Add(SceneFileIndex<CConnection>(&pInstance->mapConnections, pInstanceMesh->mapConnections.Get(k), false));
			}
			for (k = 0; k < pInstanceMesh->mapMaterials.NumElements(); k++)
			{
				aiMaterials.Add(SceneFileIndex<CMaterial>(&mapMaterials, pInstanceMesh->mapMaterials.Get(k), false));
			}
			mcWriter.WriteInstanceMesh(SceneFileIndex<CMeshEditor>(&mapEditors, pInstanceMesh->mpEditor, false), aiSlots.GetData(), aiSlots.NumElements(), aiMaterials.GetData(), aiMaterials.NumElements());
			aiMaterials.Kill();
			aiSlots.Kill();
		}
		mcWriter.EndInstance();
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSceneFileSave::WriteParticles(CScene* pcScene)
{
	Ptr<CSceneParticles>	pParticles;
	size					i;

	for (i = 0; i < pcScene->mapParticles.NumElements(); i++)
	{
		pParticles = pcScene->mapParticles.Get(i);
		mcWriter.WriteParticles(pParticles->mszName.Text(), pParticles->mafPositions.GetData(),
								(pParticles->mafColours.NumElements() > 0) ? pParticles->mafColours.GetData() : NULL,
								(pParticles->mafRadii.NumElements() > 0) ? pParticles->mafRadii.GetData() : NULL,
								(pParticles->mafIntensities.NumElements() > 0) ? pParticles->mafIntensities.GetData() : NULL,
								pParticles->NumParticles(),
								pParticles->mpMaterial.IsNotNull() ? SceneFileIndex<CMaterial>(&mapMaterials, pParticles->mpMaterial, false) : SCENE_FILE_NONE);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CSceneFileSave::Write(CScene* pcScene)
{
	Gather(pcScene);

	ReturnOnFalse(mcWriter.Open());
	if (pcScene->mfTexelsPerUnit != SCENE_TEXEL_DENSITY)
	{
		mcWriter.WriteTexelDensity(pcScene->mfTexelsPerUnit);
	}
	WriteSkeletons();
	ReturnOnFalse(WriteMeshes());
	ReturnOnFalse(WriteImages());
	WriteMaterials();
	ReturnOnFalse(WriteConnections());
	WriteLights(pcScene);
	WriteCameras(pcScene);
	ReturnOnFalse(WriteAnimations(pcScene));
	WriteInstances(pcScene);
	WriteParticles(pcScene);
	return mcWriter.Close();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CScene::Init(void)
{
	PreInit();

	mapInstances.Init();
	mapLights.Init();
	mapCameras.Init();
	mapAnimations.Init();
	mapParticles.Init();
	mfTexelsPerUnit = SCENE_TEXEL_DENSITY;
	mpVirtualTexture = NULL;
	muiUpdates = 0;
	mapSpares.Init();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CScene::Free(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CScene::Class(void)
{
	M_Embedded(mapInstances);
	M_Embedded(mapLights);
	M_Embedded(mapCameras);
	M_Embedded(mapAnimations);
	M_Embedded(mapParticles);
	U_Float32(mfTexelsPerUnit);
	M_Pointer(mpVirtualTexture);
	U_Size(muiUpdates);
	M_Embedded(mapSpares);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CScene::ReadFile(const char* szFilename, CWorkProgress* pcProgress)
{
	Ptr<CSceneFileLoad>	pLoad;

	pLoad = OTMalloc<CSceneFileLoad>(Lifetime(), szFilename);
	return pLoad->Read(this, pcProgress);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CScene::WriteFile(const char* szFilename)
{
	Ptr<CSceneFileSave>	pSave;

	pSave = OTMalloc<CSceneFileSave>(szFilename);
	return pSave->Write(this);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CScene::UpdateConnections(void)
{
	Ptr<CInstance>			pInstance;
	Ptr<CSceneAnimation>	pAnimation;
	Ptr<CConnection>		pConnection;
	size					i;
	size					j;

	muiUpdates++;
	for (i = 0; i < mapInstances.NumElements(); i++)
	{
		pInstance = mapInstances.Get(i);
		for (j = 0; j < pInstance->mapConnections.NumElements(); j++)
		{
			pInstance->mapConnections.Get(j)->UpdateWorldMatrix(muiUpdates);
		}
	}
	for (i = 0; i < mapLights.NumElements(); i++)
	{
		pConnection = mapLights.Get(i)->mpConnection;
		if (pConnection.IsNotNull())
		{
			pConnection->UpdateWorldMatrix(muiUpdates);
		}
	}
	for (i = 0; i < mapCameras.NumElements(); i++)
	{
		pConnection = mapCameras.Get(i)->mpConnection;
		if (pConnection.IsNotNull())
		{
			pConnection->UpdateWorldMatrix(muiUpdates);
		}
	}
	for (i = 0; i < mapAnimations.NumElements(); i++)
	{
		pAnimation = mapAnimations.Get(i);
		for (j = 0; j < pAnimation->mapTracks.NumElements(); j++)
		{
			pConnection = pAnimation->mapTracks.Get(j)->mpConnection;
			if (pConnection.IsNotNull())
			{
				pConnection->UpdateWorldMatrix(muiUpdates);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Every unwrap of the meshes its instances use (CMeshUnwrap, wherever it is
// in their editors' stacks) at the scene's texel density, so a scene in
// millimetres and one in metres are as sharp as each other.  Those that
// change make their output again.
//
//////////////////////////////////////////////////////////////////////////
void CScene::ApplyTexelDensity(void)
{
	Ptr<CInstance>		pInstance;
	Ptr<CMeshEditor>	pEditor;
	Ptr<CMeshModifier>	pModifier;
	CMeshUnwrap*		pcUnwrap;
	size				i;
	size				j;
	int					k;
	bool				bChanged;

	for (i = 0; i < mapInstances.NumElements(); i++)
	{
		pInstance = mapInstances.Get(i);
		for (j = 0; j < pInstance->mapMeshes.NumElements(); j++)
		{
			pEditor = pInstance->mapMeshes.Get(j)->mpEditor;
			if (pEditor.IsNull())
			{
				continue;
			}
			bChanged = false;
			for (k = 0; k < pEditor->mcModifiers.NumModifiers(); k++)
			{
				pModifier = pEditor->mcModifiers.GetModifier(k);
				if (StringCompare(pModifier->ClassName(), CMeshUnwrap::StaticClassName()) != 0)
				{
					continue;
				}
				pcUnwrap = (CMeshUnwrap*)&pModifier;
				if (pcUnwrap->mfTexelsPerUnit != mfTexelsPerUnit)
				{
					pcUnwrap->mfTexelsPerUnit = mfTexelsPerUnit;
					bChanged = true;
				}
			}
			if (bChanged)
			{
				pEditor->mcModifiers.Touch();
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An instance of pEditor's mesh at psWorld, shown: one of its spares if it
// has any, else a new one, named for the mesh.
//
//////////////////////////////////////////////////////////////////////////
Ptr<CInstance> CScene::AddInstance(Ptr<CMeshEditor> pEditor, SFloat4x4* psWorld)
{
	Ptr<CSceneSpares>	pSpares;
	Ptr<CInstance>		pInstance;
	Ptr<CConnection>	pConnection;
	size				uiLast;

	pSpares = FindSpares(pEditor);
	if (pSpares.IsNotNull() && (pSpares->mapInstances.NumElements() > 0))
	{
		uiLast = pSpares->mapInstances.NumElements() - 1;
		pInstance = pSpares->mapInstances.Get(uiLast);
		pSpares->mapInstances.RemoveAt(uiLast);
		pConnection = pInstance->mapConnections.Get(0);
	}
	else
	{
		pConnection = OLMalloc<CConnection>(Lifetime());
		pInstance = OLMalloc<CInstance>(Lifetime());
		pInstance->mszName.Set(pEditor->mszName.Text());
		pInstance->mapConnections.Add(pConnection);
		pInstance->AddMesh(pEditor)->mapConnections.Add(pConnection);
		mapInstances.Add(pInstance);
	}
	pConnection->msLocalMatrix = *psWorld;
	pConnection->msWorldMatrix = *psWorld;
	pInstance->Show();
	return pInstance;
}


//////////////////////////////////////////////////////////////////////////
//
// An instance as AddInstance makes them (one mesh, one connection with no
// parent, no skeleton) is hidden and kept as a spare of its mesh; any
// other leaves the scene.  One already hidden as a spare is left alone.
//
//////////////////////////////////////////////////////////////////////////
void CScene::RemoveInstance(Ptr<CInstance> pInstance)
{
	Ptr<CInstanceMesh>	pInstanceMesh;
	Ptr<CConnection>	pConnection;
	Ptr<CSceneSpares>	pSpares;

	if (pInstance.IsNull())
	{
		return;
	}
	if ((pInstance->mapMeshes.NumElements() == 1) && (pInstance->mapConnections.NumElements() == 1) && pInstance->mpSkeleton.IsNull())
	{
		pInstanceMesh = pInstance->mapMeshes.Get(0);
		pConnection = pInstance->mapConnections.Get(0);
		if (pInstanceMesh->mpEditor.IsNotNull() && pConnection->mpParent.IsNull() && (pInstanceMesh->mapConnections.NumElements() == 1) && (&pInstanceMesh->mapConnections.Get(0) == &pConnection))
		{
			if (!pInstance->IsShown())
			{
				return;
			}
			pInstance->Hide();
			pSpares = FindSpares(pInstanceMesh->mpEditor);
			if (pSpares.IsNull())
			{
				pSpares = OLMalloc<CSceneSpares>(Lifetime(), pInstanceMesh->mpEditor);
				mapSpares.Add(pSpares);
			}
			pSpares->mapInstances.Add(pInstance);
			return;
		}
	}
	mapInstances.Remove(pInstance);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CScene::NumSpares(Ptr<CMeshEditor> pEditor)
{
	Ptr<CSceneSpares>	pSpares;

	pSpares = FindSpares(pEditor);
	return pSpares.IsNull() ? 0 : pSpares->mapInstances.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
// Every mesh editor in the scene once, added to papDest unless it's there
// already: its instances' meshes' in their order, then those only spares
// have (RemoveInstance).
//
//////////////////////////////////////////////////////////////////////////
void CScene::GetMeshEditors(CArray<CMeshEditor>* papDest)
{
	Ptr<CInstance>		pInstance;
	Ptr<CMeshEditor>	pEditor;
	size				i;
	size				j;

	for (i = 0; i < mapInstances.NumElements(); i++)
	{
		pInstance = mapInstances.Get(i);
		for (j = 0; j < pInstance->mapMeshes.NumElements(); j++)
		{
			pEditor = pInstance->mapMeshes.Get(j)->mpEditor;
			if (pEditor.IsNotNull() && !papDest->Contains(pEditor))
			{
				papDest->Add(pEditor);
			}
		}
	}
	for (i = 0; i < mapSpares.NumElements(); i++)
	{
		pEditor = mapSpares.Get(i)->mpEditor;
		if (pEditor.IsNotNull() && !papDest->Contains(pEditor))
		{
			papDest->Add(pEditor);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CSceneSpares> CScene::FindSpares(Ptr<CMeshEditor> pEditor)
{
	Ptr<CSceneSpares>	pSpares;
	size				i;

	for (i = 0; i < mapSpares.NumElements(); i++)
	{
		pSpares = mapSpares.Get(i);
		if (&pSpares->mpEditor == &pEditor)
		{
			return pSpares;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSceneSpares::Init(Ptr<CMeshEditor> pEditor)
{
	PreInit();

	mpEditor = pEditor;
	mapInstances.Init();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSceneSpares::Free(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CSceneSpares::Class(void)
{
	M_Pointer(mpEditor);
	M_Embedded(mapInstances);
}
