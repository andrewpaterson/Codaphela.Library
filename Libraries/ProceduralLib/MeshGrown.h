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
#ifndef __MESH_GROWN_H__
#define __MESH_GROWN_H__
#include "Growth.h"
#include "MeshGreenery.h"


#define MESH_GROWN_SETTINGS	32	//The most settings that aren't the leaves' or the flowers'.


//Beside a grown plant's table: that its leaves' and flowers' settings are where EMeshGrownSetting has them from its iLeaves on, up to its
//last petal's faces, and that the rest fit in what CMeshGrown keeps of them.
#define MESH_GROWN_TABLE(iLeaves, iFlowerFaces, iNumSettings) \
	static_assert((iFlowerFaces) == (iLeaves) + MGS_FlowerFaces, "The leaves' and flowers' settings are EMeshGrownSetting's, in order."); \
	static_assert((iNumSettings) - MGS_NumSettings <= MESH_GROWN_SETTINGS, "MESH_GROWN_SETTINGS is the most that aren't the leaves' or the flowers'.")


//Where in a grown plant's table the settings are that CMeshGrown reads.  All before iLeaves are of its growth, or its wood.  From iLeaves on
//are EMeshGrownSetting's, in order, and any after those are of its growth again.
struct SMeshGrown
{
	int32	iAge;
	int32	iJoint;
	int32	iLeaves;
};


//Its leaves' and flowers' settings, from the first.
enum EMeshGrownSetting
{
	MGS_Leaves,  //At each joint.
	MGS_LeafYears,
	MGS_LeafSize,  //In joints, as a flower's is.
	MGS_LeafAngle,
	MGS_LeafDroop,
	MGS_LeafWidth,  //The first of MESH_LEAF_PARAMETERS.
	MGS_LeafFaces = MGS_LeafWidth + MLS_Faces,
	MGS_Flowers,  //At each joint.
	MGS_FlowerSize,  //The first of MESH_FLOWER_PARAMETERS.
	MGS_FlowerFaces = MGS_FlowerSize + MFS_Faces,

	MGS_NumSettings,
};


//A plant that's grown (CGrowth): a tree, a climber.  Its leaves and its flowers are on its youngest stems.  What's its own is how it grows
//(GetGrowthSettings), what's planted, and what its wood is.
//
//What's grown is kept until a setting it's of changes, or it's given surroundings, so its texture's place, and another kind of leaf, don't grow it again.  Coarse, it's grown
//the same, and has fewer sides and fewer leaves.
//Design page: Docs/libraries/procedurallib/wood.md
class CMeshGrown : public CMeshGreenery
{
CONSTRUCTABLE(CMeshGrown);
protected:
	CGrowth		mcGrowth;
	CStems		mcStems;
	bool		mbGrown;  //For mafGrown.  Neither is saved, nor what's grown.
	float64		mafGrown[MESH_GROWN_SETTINGS];  //The settings that aren't the leaves' or the flowers'.

public:
	void				Init(void);
	void				Class(void) override;
	void				Free(void) override;
	bool				Load(CObjectReader* pcFile) override;

	bool				UsesSurroundings(void) override;
	void				SetSurroundings(Ptr<CSurroundings> pSurroundings) override;  //So it grows again.

	bool				Grow(void);  //If it isn't.  False if it was stopped.
	CGrowth*			GetGrowth(void);
	CStems*				GetStems(void);

protected:
	bool				Prepare(void) override;
	float32				GetTwig(void) override;
	void				AddWood(CMeshWood* pcWood) override;
	void				PlaceLeaves(CMeshLeaves* pcLeaves, int32 iMostFaces) override;
	void				PlaceFlowers(CMeshFlowers* pcFlowers, int32 iMostFaces) override;
	void				InitGrown(void);
	int32				GetWoodSettings(float64* pafDest);  //How many there are.
	virtual const SMeshGrown*	GetGrown(void) =0;
	virtual void		GetGrowthSettings(SGrowth* psGrowth) =0;
	virtual void		PlantAll(void) =0;
	virtual void		MakeStems(void);
};


#endif // __MESH_GROWN_H__

