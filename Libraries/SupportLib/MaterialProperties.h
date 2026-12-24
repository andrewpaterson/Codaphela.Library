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

libpng is Copyright Glenn Randers-Pehrson
zlib is Copyright Jean-loup Gailly and Mark Adler

** ------------------------------------------------------------------------ **/
#ifndef __MATERIAL_PROPERTIES_H__
#define __MATERIAL_PROPERTIES_H__
#include "BaseLib/ChunkFile.h"
#include "ImageColour.h"


//How a material's triangles and sprites are drawn over what's behind them: solid, blended by their alpha (Translucent and
//Transparent), or added to it (Additive: a glow, sparks, stars).  Unknown is opaque unless the diffuse colour's alpha is
//below one.  Its values are in files: Additive was added last.
enum EMaterialOpacity
{
	MO_Opaque,
	MO_Translucent,
	MO_Transparent,
	MO_Unknown,
	MO_Additive,
};


//The space a material's bump image's normals are in (x, y and z as red, green and blue, -1 at 0 to 1 at 255).  Tangent:
//across the surface, x along its U, y down the image (the way V grows, green down as 3ds Max and DirectX make them), z out
//of it, as normal maps made by other programs are; a scene file's bump image is one unless the file says (BumpSpace).  Mesh: the mesh's own space, as
//CMeshBake makes them.  Its values are in files.
enum EBumpSpace
{
	BS_Tangent,
	BS_Mesh,
};


class CMaterialProperties
{
public:
	CImageColourARGB	mcDiffuseColour;
	CImageColourARGB	mcAmbientColour;
	CImageColourARGB	mcEmissiveColour;
	CImageColourARGB	mcSpecularColour;
	float32				mfShininessPower;
	float32				mfShininessBase;
	bool				mbLit;  //Read by nothing, and false by default.
	EBumpSpace			meBumpSpace;
	bool				mbUnlit;  //Drawn unlit, its colour its own whatever the lights, as particles are (a bake of normals as colours).
	EMaterialOpacity	meOpacity;
	bool				mbTwoSided;  //Drawn from behind as well, lit there by the opposite normal: a leaf, cloth, paper.

	void	Init(void);
	void	Kill(void);
	bool	Save(CFileWriter* pcFile);
	bool	Load(CFileReader* pcFile);
};


#endif // __MATERIAL_PROPERTIES_H__
