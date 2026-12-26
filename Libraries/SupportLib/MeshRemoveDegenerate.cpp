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
#include "BaseLib/ArrayInt.h"
#include "MeshRemoveDegenerate.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshRemoveDegenerate::Init(void)
{
	PreInit();

	muiNumRemoved = 0;

	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CMeshRemoveDegenerate::Class(void)
{
	CMeshModifier::Class();
	U_Size(muiNumRemoved);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
Ptr<CMesh> CMeshRemoveDegenerate::Modify(ELifetime eLifetime, Ptr<CMesh> pMesh)
{
	CArrayInt	aiFaceCorners;
	Ptr<CMesh>	pOutput;
	int*		piCorners;
	int*		piFaceCorners;
	int			iNumFaces;
	int			iFace;
	int			i;

	muiNumRemoved = 0;
	iNumFaces = pMesh->NumFaces();
	for (iFace = 0; iFace < iNumFaces; iFace++)
	{
		if (IsDegenerate(&pMesh, iFace))
		{
			muiNumRemoved++;
		}
	}
	if (muiNumRemoved == 0)
	{
		return pMesh;
	}

	aiFaceCorners.Init();
	aiFaceCorners.Resize(iNumFaces * NUM_FACE_CORNERS);
	for (iFace = 0; iFace < iNumFaces; iFace++)
	{
		piCorners = pMesh->GetFaceCorners(iFace);
		piFaceCorners = aiFaceCorners.Get(iFace * NUM_FACE_CORNERS);
		for (i = 0; i < NUM_FACE_CORNERS; i++)
		{
			piFaceCorners[i] = piCorners[i];
		}
		if (IsDegenerate(&pMesh, iFace))
		{
			piFaceCorners[0] = -1;
		}
	}
	//A mesh's positions are one array, which a face being removed means isn't empty.
	pOutput = BuildFromFaces(eLifetime, &pMesh, pMesh->GetPosition(0), pMesh->NumCorners(), aiFaceCorners.GetData());
	aiFaceCorners.Kill();
	return pOutput;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CMeshRemoveDegenerate::NumRemoved(void) const
{
	return muiNumRemoved;
}


//////////////////////////////////////////////////////////////////////////
//
// Worked out in 64 bits from the positions, in which the differences of
// two positions are exact, so that only a face that really is a line has
// no area.
//
//////////////////////////////////////////////////////////////////////////
bool CMeshRemoveDegenerate::IsDegenerate(CMesh* pcMesh, int iFace)
{
	SFloat64Vec3	sCross;
	int*			piCorners;

	piCorners = pcMesh->GetFaceCorners(iFace);
	if ((piCorners[0] == piCorners[1]) || (piCorners[1] == piCorners[2]) || (piCorners[2] == piCorners[0]))
	{
		return true;
	}

	pcMesh->GetFaceCross(iFace, &sCross);
	return (sCross.x == 0.0) && (sCross.y == 0.0) && (sCross.z == 0.0);
}
