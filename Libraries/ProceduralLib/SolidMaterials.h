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
#ifndef __SOLID_MATERIALS_H__
#define __SOLID_MATERIALS_H__
#include "StandardLib/Pointer.h"
#include "SupportLib/Shape.h"
#include "SupportLib/SolidTexture.h"


//Materials: graphs of solid textures, each made by a function and given back as its top texture.  A material is ordinary
//objects, to be placed, changed, saved and loaded as any texture is; nothing here is a class.  Each is sized for things a
//unit or so across (Place its top to change that) and differs with its seed.


//A colour, for a table.
struct SSolidShade
{
	uint8	uiRed;
	uint8	uiGreen;
	uint8	uiBlue;
};


//What a bark is made of.
enum ESolidBark
{
	SBK_Plates,  //Plates with furrows between, or with none.
	SBK_Marks,  //Smooth, of the plates' colour, with marks of the furrows' across it, as a birch's: some of the plates, sharp at their edges.
	SBK_Flakes,  //Smooth, in patches where flakes have come off, as a plane's: from the furrows' colour where it's oldest to the plates' where it's freshest.
};


//What a bark is like but for its colours, so that several trees may have the same.  Its plates are as an oak's ridges when they're tall, and a
//birch's marks when they're flat.
struct SSolidBarkForm
{
	float32		afSize[3];  //A plate's: across, up the stem and into it.
	float32		fFurrow;  //How wide the furrows are,
	float32		fDepth;  //and how deep.
	float32		fWander;  //How far the plates' edges are bent.
	float32		fMarks;  //The share of the plates that are of the furrows' colour.
	ESolidBark	eKind = SBK_Plates;  //One in flakes has no furrows and no marks, and its flakes are as large as a plate is across.
};


//A bark: its colours, and what it is like.
struct SSolidBark
{
	SSolidShade				sPlate;
	SSolidShade				sFurrow;
	const SSolidBarkForm*	psForm;
};


//A leaf as CLeaf's sheet has it, 1 long up y with its middle at x 0.
struct SSolidLeaf
{
	SSolidShade	sBlade;
	SSolidShade	sVein;  //Down its middle.
	float32		fShine;
};


Ptr<CSolidTexture>	MakeSolidMarble(ELifetime eLifetime, uint32 uiSeed);  //Pale polished stone, bands along x bent into veins.
Ptr<CSolidTexture>	MakeSolidWood(ELifetime eLifetime, uint32 uiSeed);  //Rings round the y axis, wobbled: the grain runs up, along y.
Ptr<CSolidTexture>	MakeSolidStone(ELifetime eLifetime, uint32 uiSeed);  //Rough mottled rock in patches, cracked.
Ptr<CSolidTexture>	MakeSolidRust(ELifetime eLifetime, uint32 uiSeed);  //Bright steel with dull, raised rust spreading over it.
Ptr<CSolidTexture>	MakeSolidBricks(ELifetime eLifetime, uint32 uiSeed);  //A wall's bricks, 0.3 long (x), 0.1 high (y) and 0.15 deep (z), each its own red, proud of pale mortar.
Ptr<CSolidTexture>	MakeSolidTiles(ELifetime eLifetime, uint32 uiSeed);  //Glazed tiles a quarter of a unit square, cream and terracotta, in a grid with dark grout.
Ptr<CSolidTexture>	MakeSolidBark(ELifetime eLifetime, uint32 uiSeed);  //An oak's: brown plates standing up y, with dark furrows.
Ptr<CSolidTexture>	MakeSolidLeaf(ELifetime eLifetime, uint32 uiSeed);  //An oak's: green, with a paler vein where x is 0.
Ptr<CSolidTexture>	MakeSolidBark(ELifetime eLifetime, const SSolidBark* psBark, uint32 uiSeed);
Ptr<CSolidTexture>	MakeSolidLeaf(ELifetime eLifetime, const SSolidLeaf* psLeaf, uint32 uiSeed);

//pMaterial as a thing of pShape's shape would be after years outside: dirt gathered in the shape's hollows, the material worn
//pale along its edges, and moss in patches on what faces up (y).  pShape is in the space the result is placed in.
Ptr<CSolidTexture>	MakeSolidWeathered(ELifetime eLifetime, Ptr<CSolidTexture> pMaterial, Ptr<CShape> pShape, uint32 uiSeed);


#endif // __SOLID_MATERIALS_H__

