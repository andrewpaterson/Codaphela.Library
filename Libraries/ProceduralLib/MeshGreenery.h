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
#ifndef __MESH_GREENERY_H__
#define __MESH_GREENERY_H__
#include "MeshGenerator.h"
#include "MeshFlowers.h"
#include "MeshLeaves.h"
#include "MeshWood.h"
#include "PlantSpecies.h"


//What a plant's generator is, and where in its table the settings are that CMeshGreenery reads.
struct SMeshGreenery
{
	EPlantGenerator	eGenerator;
	const char*		szPresets;
	const char*		szStem;  //Its stems' slot.
	int32			iSeed;
	int32			iSides;
	int32			iLight;  //What a species's need of light is given to.  -1 for none.
	int32			iLeaf;  //The first of MESH_LEAF_PARAMETERS.
	int32			iFlowers;  //How many, 0 for a plant without.
	int32			iFlower;  //The first of MESH_FLOWER_PARAMETERS.
};


//The sheets of a plant's textures, after its slots.
enum EMeshGreenerySheet
{
	MGH_Twigs,  //Every stem that's a tube.
	MGH_Leaves,
	MGH_Petals,
	MGH_Centres,

	MGH_NumSheets,
};


//Anything with stems, leaves and flowers: a plant that's grown (CMeshGrown) and one that isn't (CMeshPlant).  Its slots are EPlantSlot's, its sheets
//EMeshGreenerySheet's and its presets its generator's species.  It's made in one order, its stems (CMeshWood), its leaves (CMeshLeaves) and
//its flowers (CMeshFlowers).  Where they all are is its own.
//
//Coarse, it has fewer sides and fewer leaves.
//Design page: Docs/libraries/procedurallib/wood.md
class CMeshGreenery : public CMeshGenerator
{
CONSTRUCTABLE(CMeshGreenery);
public:
	void				Init(void);
	void				Class(void) override;

	void				Generate(CMeshEditor* pcMeshEditor) override;
	int32				NumSlots(void) override;
	const char*			GetSlotName(int32 iSlot) override;
	int32				NumSheets(void) override;
	int32				GetSheetSlot(int32 iSheet) override;
	bool				IsSheetTwoSided(int32 iSheet) override;
	Ptr<CMeshSheet>		MakeSheet(ELifetime eLifetime, int32 iSheet) override;

	const char*			GetPresetsName(void) override;
	int32				NumPresets(void) override;
	const char*			GetPresetName(int32 iPreset) override;
	Ptr<CSolidTexture>	MakePresetMaterial(ELifetime eLifetime, int32 iPreset, int32 iSlot) override;

protected:
	void				GivePreset(int32 iPreset) override;
	uint32				GetSeed(void);
	uint32				GetFlowerSeed(void);
	void				AddLeaves(CMeshPart* pcPart);
	void				AddFlowers(CMeshPart* pcPart);
	int32				GetMostFlowerFaces(void);
	float32				GetFlowersKept(int64 iAll);  //The share of iAll flowers that PlaceFlowers adds, for wood that's made before them.

	virtual const SMeshGreenery*	GetGreenery(void) =0;
	virtual bool		Prepare(void);  //Before any of it's made.  False if it was stopped.
	virtual float32		GetTwig(void) =0;  //The radius of its thinnest stem.
	virtual void		AddWood(CMeshWood* pcWood) =0;
	virtual void		PlaceLeaves(CMeshLeaves* pcLeaves, int32 iMostFaces) =0;
	virtual void		PlaceFlowers(CMeshFlowers* pcFlowers, int32 iMostFaces) =0;
};


#endif // __MESH_GREENERY_H__

