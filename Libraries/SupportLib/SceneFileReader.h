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
#ifndef __SCENE_FILE_READER_H__
#define __SCENE_FILE_READER_H__
#include "BaseLib/ChunkFile.h"
#include "BaseLib/Chars.h"
#include "SceneFileGeneral.h"


//Reads a scene file, with nothing but BaseLib.  It keeps nothing: the caller asks how many of something there are, makes room,
//and has them read into it.  Anything left out of a file is simply none: Num gives 0, a Read of a value it hasn't got returns
//false, and an int32 value that's an index gives SCENE_FILE_NONE.
//
//Begin goes into the thing at that index among those of its kind.  End leaves it.  Only what's in the thing you're in can be
//read, and the Reads that belong to a mesh's UV layer, a skeleton's bone, an animation's track or an instance's mesh need a Begin
//for those too.  A bone's Parent and Local are read with GetParent and ReadLocalMatrix, as a connection's are.
//
//If a chunk's size doesn't fit what it should hold the file is damaged: the Num gives 0, the Read fails, and Failed is true.
class CSceneFileReader
{
protected:
	CChunkFile	mcFile;
	CChars		mszFilename;
	bool		mbOpen;
	bool		mbFailed;

public:
	void	Init(const char* szFilename);
	void	Kill(void);

	bool	Open(void);
	bool	Close(void);
	bool	Failed(void);

	bool	End(void);
	bool	ReadName(CChars* pszName);

	size	NumMeshes(void);
	bool	BeginMesh(size uiMesh);
	lsize	NumPositions(void);
	bool	ReadPositions(float32* pafXYZ);
	lsize	NumNormals(void);
	bool	ReadNormals(float32* pafXYZ);
	lsize	NumColours(void);
	bool	ReadColours(uint32* pauiColours);
	lsize	NumPolygons(void);
	bool	ReadPolygonSizes(int32* paiSizes);
	lsize	NumCorners(void);
	bool	ReadCornerPositions(int32* paiPositions);
	lsize	NumCornerNormals(void);
	bool	ReadCornerNormals(int32* paiNormals);
	lsize	NumCornerColours(void);
	bool	ReadCornerColours(int32* paiColours);
	lsize	NumMaterialSlots(void);
	bool	ReadMaterialSlots(int32* paiMaterials);
	lsize	NumPolygonSlots(void);
	bool	ReadPolygonSlots(int32* paiSlots);
	lsize	NumSmoothGroups(void);
	bool	ReadSmoothGroups(uint32* pauiGroups);
	lsize	NumSkinCounts(void);
	bool	ReadSkinCounts(int32* paiCounts);
	lsize	NumSkinWeights(void);
	bool	ReadSkinMatrices(int32* paiMatrices);
	bool	ReadSkinWeights(float32* pafWeights);
	lsize	NumInverseMatrices(void);
	bool	ReadInverseMatrices(float32* paf4x4s);
	int32	GetSkinSkeleton(void);
	lsize	NumSkinBones(void);
	bool	ReadSkinBones(int32* paiBones);

	size	NumSkeletons(void);
	bool	BeginSkeleton(size uiSkeleton);
	size	NumBones(void);
	bool	BeginBone(size uiBone);

	size	NumUVLayers(void);
	bool	BeginUVLayer(size uiLayer);
	lsize	NumUVs(void);
	bool	ReadUVs(float32* pafUVs);
	lsize	NumCornerUVs(void);
	bool	ReadCornerUVs(int32* paiUVs);

	size	NumImages(void);
	bool	BeginImage(size uiImage);
	bool	ReadImageSize(int32* piWidth, int32* piHeight);
	bool	ReadChannels(CChars* pszChannels);
	lsize	NumPixelBytes(void);
	bool	ReadPixels(uint8* puiPixels);

	size	NumMaterials(void);
	bool	BeginMaterial(size uiMaterial);
	bool	ReadMaterialColour(ESceneFileMaterialColour eColour, float32* pafRGBA);
	bool	ReadShininess(float32* pfPower, float32* pfBase);
	int32	GetMaterialOpacity(int32 iUnknown);
	int32	GetMaterialBumpSpace(int32 iTangent);
	bool	IsMaterialTwoSided(void);
	bool	ReadMaterialUVSources(int32* paiSources, int32 iNumImages);  //False if it has none.
	float32	GetTexelDensity(void);  //SCENE_TEXEL_DENSITY if the file doesn't say.
	int32	GetMaterialTexture(ESceneFileTexture eTexture);

	size	NumConnections(void);
	bool	BeginConnection(size uiConnection);
	int32	GetParent(void);
	bool	ReadWorldMatrix(float32* paf4x4);
	bool	ReadLocalMatrix(float32* paf4x4);
	bool	GetParity(void);
	bool	GetSkeletonBone(int32* piSkeleton, int32* piBone);  //False if it doesn't play a bone.

	size					NumLights(void);
	bool					BeginLight(size uiLight);
	ESceneFileLightType		GetLightType(void);
	bool					ReadLightColour(float32* pafRGBA);
	bool					ReadLightValues(float32* pfDecayStart, float32* pfRange, float32* pfIntensity);
	ESceneFileLightDecay	GetLightDecay(void);
	bool					GetShadows(void);
	bool					ReadLightCone(float32* pafInnerOuter);  //False if it has none.

	size	NumCameras(void);
	bool	BeginCamera(size uiCamera);
	ESceneFileCameraType	GetCameraType(void);
	bool	ReadLens(float32* pfFieldOfView, float32* pfNear, float32* pfFar);

	int32	GetAttached(void);  //For a light, a camera or a track.

	size	NumAnimations(void);
	bool	BeginAnimation(size uiAnimation);
	int32	GetAnimationSkeleton(void);  //SCENE_FILE_NONE for the scene's own.
	size	NumTracks(void);
	bool	BeginTrack(size uiTrack);
	int32	GetBone(void);  //For a track of a skeleton's animation.
	lsize	NumKeys(void);
	bool	ReadKeyTimes(float32* pafTimes);
	bool	ReadKeyMatrices(float32* paf4x4s);

	size	NumInstances(void);
	bool	BeginInstance(size uiInstance);
	int32	GetInstanceSkeleton(void);
	lsize	NumInstanceConnections(void);
	bool	ReadInstanceConnections(int32* paiConnections);
	size	NumInstanceMeshes(void);
	bool	BeginInstanceMesh(size uiMesh);
	int32	GetInstanceMesh(void);
	lsize	NumConnectionSlots(void);
	bool	ReadConnectionSlots(int32* paiSlots);
	lsize	NumInstanceMaterials(void);
	bool	ReadInstanceMaterials(int32* paiMaterials);

	size	NumParticleSets(void);
	bool	BeginParticles(size uiSet);
	lsize	NumParticles(void);
	lsize	NumParticleColours(void);
	lsize	NumParticleRadii(void);
	lsize	NumParticleIntensities(void);
	bool	ReadParticlePositions(float32* pafXYZ);
	bool	ReadParticleColours(float32* pafRGB);
	bool	ReadParticleRadii(float32* pafRadii);
	bool	ReadParticleIntensities(float32* pafIntensities);
	int32	GetParticleMaterial(void);

protected:
	bool	Fail(const char* szMessage);
	size	NumChunks(const char* szChunk);
	bool	Begin(const char* szChunk, size uiIndex);
	lsize	NumElements(const char* szChunk, size uiElementSize);
	bool	ReadChunk(const char* szChunk, void* pvData, size uiElementSize);
	bool	ReadFixed(const char* szChunk, void* pvData, size uiSize);
	bool	ReadThreeFloats(const char* szChunk, float32* pfFirst, float32* pfSecond, float32* pfThird);
	int32	GetInt32(const char* szChunk, int32 iDefault);
	bool	ReadString(const char* szChunk, CChars* psz);
};


#endif // __SCENE_FILE_READER_H__

