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
#include "BaseLib/ErrorTypes.h"
#include "StandardLib/ObjectReader.h"
#include "StandardLib/ObjectWriter.h"
#include "MeshColours.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshColours::Init(void)
{
	PreInit();

	CMeshDetail::Init();
	mcColours.Init();
	mcFaces.Init();

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshColours::Clear(void)
{
	mcColours.ReInit();
	mcFaces.ReInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshColours::Free(void)
{
	mcFaces.Kill();
	mcColours.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshColours::Class(void)
{
	CMeshDetail::Class();

	U_Unknown(CArrayInt, mcColours);
	U_Unknown(CArrayMeshFaceColours, mcFaces);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMeshColours::Load(CObjectReader* pcFile)
{
	ReturnOnFalse(CMeshDetail::Load(pcFile));

	ReturnOnFalse(mcFaces.ReadInts(pcFile));
	ReturnOnFalse(mcColours.Read(pcFile));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CMeshColours::Save(CObjectWriter* pcFile)
{
	ReturnOnFalse(CMeshDetail::Save(pcFile));

	ReturnOnFalse(mcFaces.WriteInts(pcFile));
	ReturnOnFalse(mcColours.Write(pcFile));
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshColours::AddFace(void)
{
	SMeshFaceColour*	psMeshFaceColour;

	if (mbInUse)
	{
		psMeshFaceColour = mcFaces.Add();
		psMeshFaceColour->aiCornerColours[0] = -1;
		psMeshFaceColour->aiCornerColours[1] = -1;
		psMeshFaceColour->aiCornerColours[2] = -1;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshColours::RemoveFaces(CArrayLargeInt* paiNewFace)
{
	RemoveMeshFaceElements(&mcFaces, paiNewFace);
}

