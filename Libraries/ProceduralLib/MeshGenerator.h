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
#ifndef __MESH_GENERATOR_H__
#define __MESH_GENERATOR_H__
#include "BaseLib/Numbers.h"
#include "SupportLib/MeshSourceModifier.h"
#include "SupportLib/Shape.h"
#include "SupportLib/SolidTexture.h"
#include "MeshSheet.h"
#include "Surroundings.h"


#define MESH_GENERATOR_SETTINGS		64			//The most settings a generator may have.
#define MESH_GENERATOR_LAST_SEED	999999.0	//A seed is a whole number from 0 to this.
#define GENERATOR_RADIANS			(N_PI / 180.0f)	//Degrees to radians, for a setting that's an angle.


//A value for one of a generator's settings.
struct SGeneratorValue
{
	int32	iSetting;
	float64	fValue;
};


//Straight after a generator's table (declared with no length): it has a row for each of its settings, and no more than there's room for.
#define GENERATOR_TABLE(asParameters, iNumSettings) \
	static_assert(sizeof(asParameters) / sizeof(SMeshModifierParameter) == (iNumSettings), "There's a row for each setting."); \
	static_assert((iNumSettings) <= MESH_GENERATOR_SETTINGS, "MESH_GENERATOR_SETTINGS is the most a generator may have.")


#define GENERATOR_VALUES(asValues)	asValues, (int32)(sizeof(asValues) / sizeof(SGeneratorValue))  //A table of them and how many.


//Something made from a table of settings and a seed: a rock, a tree.  A source modifier, so a mesh editor's stack makes it and a
//panel shows its settings as it does any modifier's (SMeshModifierParameter).  A generator gives its table (GetParameters), and what it
//makes of them: Generate adds the mesh, and MakeShape is the solid it's a mesh of, NULL for a mesh that is no one solid's.
//
//The settings are numbers in the table's order, starting at its defaults, each kept to its range, so what's made is never more
//work than the range allows.  A holder keeps them as numbers too: a setting added at the table's end is its default for one kept
//before, which has to make what was made then.  The settings and the seed say everything there is about what's made: the
//same bytes each time, on any thread.  What's random is had from the seed and what it's for (GeneratorRandom), not from a
//sequence, so making one more of something leaves the rest as they were.
//
//Coarse (SetCoarse) it makes a rougher thing in less time, for while a setting is dragged.  SetStop gives it what stops it early:
//another thread sets it (AtomicStore), and a generator looks at it as it works and gives up once it isn't zero.  What's made
//then is none, or partial, and is thrown away by whoever stopped it.  Neither is a setting.
//
//A mesh may be of several materials.  The generator says how many slots it has, and their names, and gives each face its slot
//(GiveSlot); what material is in a slot is the holder's to say.
//
//Faces of a slot that share an image are of a sheet (CMeshSheet): theirs is the slot after the last for the first sheet, and so on, and
//GetSheetSlot says which slot's material the sheet is of, and IsSheetTwoSided whether its faces are to be drawn from behind too, as a leaf's
//are, whatever that material says.  The generator has given them UVs in the sheet's image, in layer 0.  A slot's
//other faces are for the holder to unwrap.
//
//One that grows may be given the meshes about it, in its own space (SetSurroundings), if it has a use for them (UsesSurroundings).  They
//aren't settings either: the same ones in the same places make the same thing.
//
//It may have presets, a list to start from: a tree's species.  UsePreset gives it one's settings and keeps no note of which, so they can be
//changed as any others.  Those that say which one of its kind this is, and where it stands, aren't a preset's (KeepsSetting): its seed, a tree's
//age.  A preset has a material for each slot it uses too, for a holder to use or not (MakePresetMaterial): NULL for the petals
//of a tree with no blossom.
//
//PlaceTexture is what a slot's texture is read through on the mesh, for grain that follows it.  A sheet's is read as it is.
//Design page: Docs/libraries/procedurallib/generators.md
class CMeshGenerator : public CMeshSourceModifier
{
CONSTRUCTABLE(CMeshGenerator);
protected:
	float64				mafSettings[MESH_GENERATOR_SETTINGS];  //In the table's order, 0 past the last.
	bool				mbCoarse;  //Not saved.
	int32*				mpiStop;  //Not zero to stop early; NULL for never.  Not saved.
	Ptr<CSurroundings>	mpSurroundings;  //NULL for none.  Not saved.

public:
	void				Init(void);
	void				Class(void) override;
	bool				Load(CObjectReader* pcFile) override;

	int					ExpectedFaceChunkSize(void) override;
	int					ExpectedCornerChunkSize(void) override;

	virtual Ptr<CShape>	MakeShape(ELifetime eLifetime);
	virtual int32		NumSlots(void);
	virtual const char*	GetSlotName(int32 iSlot);
	virtual int32		NumSheets(void);
	virtual int32		GetSheetSlot(int32 iSheet);
	virtual bool		IsSheetTwoSided(int32 iSheet);
	virtual Ptr<CMeshSheet>		MakeSheet(ELifetime eLifetime, int32 iSheet);
	virtual Ptr<CSolidTexture>	PlaceTexture(ELifetime eLifetime, int32 iSlot, Ptr<CSolidTexture> pTexture);

	Ptr<CMesh>			Modify(ELifetime eLifetime, Ptr<CMesh> pMesh) override;

	virtual const char*	GetPresetsName(void);  //What they are ("Species"), NULL for none.
	virtual int32		NumPresets(void);
	virtual const char*	GetPresetName(int32 iPreset);
	virtual Ptr<CSolidTexture>	MakePresetMaterial(ELifetime eLifetime, int32 iPreset, int32 iSlot);
	void				UsePreset(int32 iPreset);

	virtual bool		UsesSurroundings(void);
	virtual void		SetSurroundings(Ptr<CSurroundings> pSurroundings);  //What it makes from then on is by these.  Give them again if more's been put in them.

	void				SetCoarse(bool bCoarse);
	bool				IsCoarse(void) const;
	void				SetStop(int32* piStop);
	bool				IsStopped(void) const;

	static void			GiveSlot(CMeshEditor* pcMeshEditor, int iFirstFace, int32 iSlot);

protected:
	virtual bool		KeepsSetting(int32 iSetting);
	virtual void		GivePreset(int32 iPreset);  //The rest are at their defaults.
	void				GiveValues(const SGeneratorValue* pasValues, int32 iNumValues);
	float64				ReadParameter(int32 iIndex) override;
	void				WriteParameter(int32 iIndex, float64 fValue) override;
	float32				Setting(int32 iSetting) const;
	int32				WholeSetting(int32 iSetting) const;
	void				GenerateShape(CMeshEditor* pcMeshEditor, Ptr<CShape> pShape, float32 fSmallest, float32 fLargest);
};


//A number from 0 up to, but never, 1, always the same for a seed, what it's for, which of them it is and which part of that.
float32	GeneratorRandom(uint32 uiSeed, int32 iFor, int32 iWhich = 0, int32 iPart = 0);

//One evenly spread from fFrom to fTo.
float32	GeneratorRandomBetween(float32 fFrom, float32 fTo, uint32 uiSeed, int32 iFor, int32 iWhich = 0, int32 iPart = 0);


#endif // __MESH_GENERATOR_H__

