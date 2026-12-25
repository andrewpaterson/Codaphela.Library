/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SupportLib

Codaphela SupportLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SupportLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SupportLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __SCENE_FILE_WRITER_H__
#define __SCENE_FILE_WRITER_H__
#include "BaseLib/ArrayInt.h"
#include "BaseLib/ChunkFile.h"
#include "BaseLib/Chars.h"
#include "SceneFileGeneral.h"


enum ESceneFileBlock
{
	SFB_None,
	SFB_Skeleton,
	SFB_Mesh,
	SFB_Image,
	SFB_Material,
	SFB_Connection,
	SFB_Light,
	SFB_Camera,
	SFB_Animation,
	SFB_Instance,
	SFB_Particles,
};


//What has been written of the mesh being written, to check at EndMesh that it agrees with itself.
struct SSceneFileMeshCounts
{
	lsize	uiPositions;
	lsize	uiNormals;
	lsize	uiColours;
	lsize	uiPolygons;
	lsize	uiCorners;
	lsize	uiCornerNormals;
	lsize	uiCornerColours;
	lsize	uiMaterialSlots;
	lsize	uiPolygonSlots;
	lsize	uiSmoothGroups;
	lsize	uiSkinCounts;
	lsize	uiInverseMatrices;
	lsize	uiSkinBones;
	int32	iSkinSkeleton;
	int32	iMaxPosition;
	int32	iMaxNormal;
	int32	iMaxColour;
	int32	iMaxSlot;
	int32	iMaxSkinMatrix;
};


//Writes a scene file, with nothing but BaseLib.  What's written isn't kept: it's only counted, to check that what it refers to
//is there.  Things in a file refer to each other by their index among those of their kind, in the order they were begun.
//
//Everything in a Begin and End goes in any order, once, and may be left out.  If anything fails or is wrong, everything after
//it fails, and Close fails and leaves no file, so an exporter that only looks at Close's result still knows.
//
//A skeleton's bones are written parents first.  An animation is a skeleton's if BeginAnimation is given one, when each track is
//attached to one of its bones, and the scene's own if not, when each is attached to a connection.  A mesh with SkinBones is posed
//by its instance's connections for them, so its instance has its skeleton, and gives it no ConnectionSlots.
class CSceneFileWriter
{
protected:
	CChunkFile				mcFile;
	CChars					mszFilename;
	bool					mbOpen;
	bool					mbFailed;
	ESceneFileBlock			meBlock;
	SSceneFileMeshCounts	msMesh;
	size					muiNumMeshes;
	size					muiNumImages;
	size					muiNumMaterials;
	size					muiNumConnections;
	size					muiNumSkeletons;
	size					muiNumInstances;
	size					muiNumBones;				//In the skeleton being written.
	lsize					muiNumInstanceConnections;
	int32					miMaxMesh;
	int32					miMaxImage;
	int32					miMaxMaterial;
	int32					miMaxConnection;
	int32					miMaxSkeleton;
	int32					miAnimationSkeleton;		//Of the animation being written.
	int32					miInstanceSkeleton;			//Of the instance being written.
	CArrayInt				maiSkeletonBones;			//How many bones each skeleton has.
	CArrayInt				maiBoneReferences;			//A skeleton and the largest of its bones referred to, for each reference.
	CArrayInt				maiMeshSkeletons;			//Each mesh's SkinSkeleton.
	CArrayInt				maiInstanceSkeletons;		//Each instance's skeleton.
	CArrayInt				maiInstanceMeshes;			//The instance, mesh and number of slots of each instance mesh.

public:
	void	Init(const char* szFilename);
	void	Kill(void);

	bool	Open(void);
	bool	Close(void);

	bool	BeginMesh(const char* szName);
	bool	WritePositions(const float32* pafXYZ, lsize uiNumPositions);
	bool	WriteNormals(const float32* pafXYZ, lsize uiNumNormals);
	bool	WriteColours(const uint32* pauiColours, lsize uiNumColours);
	bool	WritePolygons(const int32* paiSizes, lsize uiNumPolygons, const int32* paiCornerPositions, lsize uiNumCorners);
	bool	WriteCornerNormals(const int32* paiNormals, lsize uiNumCorners);
	bool	WriteCornerColours(const int32* paiColours, lsize uiNumCorners);
	bool	WriteUVLayer(const float32* pafUVs, lsize uiNumUVs, const int32* paiCornerUVs, lsize uiNumCorners);
	bool	WriteMaterialSlots(const int32* paiMaterials, lsize uiNumSlots);
	bool	WritePolygonSlots(const int32* paiSlots, lsize uiNumPolygons);
	bool	WriteSmoothGroups(const uint32* pauiGroups, lsize uiNumPolygons);
	bool	WriteSkin(const int32* paiCounts, lsize uiNumPositions, const int32* paiMatrices, const float32* pafWeights, lsize uiNumWeights);
	bool	WriteInverseMatrices(const float32* paf4x4s, lsize uiNumMatrices);
	bool	WriteSkinBones(int32 iSkeleton, const int32* paiBones, lsize uiNumMatrices);
	bool	EndMesh(void);

	bool	BeginSkeleton(const char* szName);
	bool	WriteBone(const char* szName, int32 iParent, const float32* paf4x4);  //iParent is a bone already written, or SCENE_FILE_NONE.
	bool	EndSkeleton(void);

	bool	BeginImage(const char* szName);
	bool	WritePixels(int32 iWidth, int32 iHeight, const char* szChannels, const uint8* puiPixels);
	bool	EndImage(void);

	bool	BeginMaterial(const char* szName);
	bool	WriteMaterialColour(ESceneFileMaterialColour eColour, const float32* pafRGBA);
	bool	WriteShininess(float32 fPower, float32 fBase);
	bool	WriteMaterialOpacity(int32 iOpacity);
	bool	WriteMaterialBumpSpace(int32 iSpace);
	//noinspection UnusedResult: Close fails after anything has, so the scene's save needn't look at each, as the class says.
	bool	WriteMaterialTwoSided(void);
	bool	WriteMaterialUVSources(const int32* paiSources, int32 iNumImages);
	bool	WriteTexelDensity(float32 fTexelsPerUnit);
	bool	WriteMaterialTexture(ESceneFileTexture eTexture, int32 iImage);
	bool	EndMaterial(void);

	bool	BeginConnection(const char* szName);
	bool	WriteParent(int32 iConnection);
	bool	WriteWorldMatrix(const float32* paf4x4);
	bool	WriteLocalMatrix(const float32* paf4x4);
	bool	WriteParity(bool bParity);
	bool	WriteSkeletonBone(int32 iSkeleton, int32 iBone);
	bool	EndConnection(void);

	bool	BeginLight(const char* szName);
	bool	WriteLightType(ESceneFileLightType eType);
	bool	WriteLightColour(const float32* pafRGBA);
	bool	WriteLightValues(float32 fDecayStart, float32 fRange, float32 fIntensity);
	bool	WriteLightDecay(ESceneFileLightDecay eDecay);
	bool	WriteShadows(bool bShadows);
	bool	WriteLightCone(float32 fInner, float32 fOuter);
	bool	EndLight(void);

	bool	BeginCamera(const char* szName);
	bool	WriteCameraType(ESceneFileCameraType eType);
	bool	WriteLens(float32 fFieldOfView, float32 fNear, float32 fFar);
	bool	EndCamera(void);

	bool	WriteAttached(int32 iConnection);  //For a light or a camera.

	bool	BeginAnimation(const char* szName, int32 iSkeleton = SCENE_FILE_NONE);
	bool	WriteTrack(int32 iAttached, const float32* pafTimes, const float32* paf4x4s, lsize uiNumKeys);  //A bone in a skeleton's animation, and a connection in the scene's.  Times must go up.
	bool	EndAnimation(void);

	bool	BeginInstance(const char* szName);
	bool	WriteInstanceSkeleton(int32 iSkeleton);
	bool	WriteConnections(const int32* paiConnections, lsize uiNumConnections);  //Before the meshes, whose slots index them.
	bool	WriteInstanceMesh(int32 iMesh, const int32* paiConnectionSlots, lsize uiNumSlots, const int32* paiMaterials, lsize uiNumMaterials);  //paiMaterials can be NULL.
	bool	EndInstance(void);

	bool	WriteParticles(const char* szName, const float32* pafXYZ, const float32* pafRGB, const float32* pafRadii, const float32* pafIntensities, lsize uiNumParticles, int32 iMaterial = SCENE_FILE_NONE);  //All but pafXYZ can be NULL.

protected:
	bool	Fail(const char* szMessage);
	bool	InBlock(ESceneFileBlock eBlock);
	bool	Begin(ESceneFileBlock eBlock, const char* szChunk, const char* szName);
	bool	End(ESceneFileBlock eBlock, const char* szChunk);
	bool	WriteChunk(const char* szChunk, const void* pvData, size uiElementSize, lsize uiNumElements);
	bool	WriteInt32Chunk(const char* szChunk, int32 iValue);
	bool	CheckIndices(const int32* paiIndices, lsize uiNumIndices, int32* piMax);
	bool	CheckRequiredIndices(const int32* paiIndices, lsize uiNumIndices, int32* piMax);
	bool	CheckCounts(const int32* paiCounts, lsize uiNumCounts, int32 iLeast, const char* szTooFew, lsize uiTotal, const char* szWrongTotal);
	bool	CheckMesh(void);
	bool	AddBoneReference(int32 iSkeleton, const int32* paiBones, lsize uiNumBones);
	bool	CheckSkeletons(void);
};


#endif // __SCENE_FILE_WRITER_H__

