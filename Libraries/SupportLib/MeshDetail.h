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
#ifndef __MESH_DETAIL_H__
#define __MESH_DETAIL_H__
#include "BaseLib/ArrayInt.h"
#include "StandardLib/Object.h"


#define MESH_DETAIL_POSITION		0x01
#define MESH_DETAIL_NORMAL			0x02
#define MESH_DETAIL_UVCOORDS		0x04
#define MESH_DETAIL_MATERIALS		0x08
#define MESH_DETAIL_COLOURS			0x10
#define MESH_DETAIL_SKIN			0x20
#define MESH_DETAIL_CONNECTIVITY	0x40


class CObjectReader;
class CObjectWriter;
class CMeshDetail : public CObject
{
CONSTRUCTABLE(CMeshDetail);
DESTRUCTABLE(CMeshDetail);
public:
	bool	mbInUse;

public:
	void	Init(bool bInUse = false);
	bool	InUse(void);
	void	Class(void) override;
	void	Free(void) override;
};


//After faces are removed from a mesh, paiNewFace has each old face's new index, or -1 for a face removed.  An array with an
//element for each face (a detail's per face array) is closed up to the faces kept, in their order.  An array of another
//length belongs to a detail that isn't in use and is left as it is.
template<class A>
void RemoveMeshFaceElements(A* pcArray, CArrayLargeInt* paiNewFace)
{
	lsize	i;
	lsize	uiNumFaces;
	lsize	uiKept;

	uiNumFaces = paiNewFace->NumElements();
	if ((lsize)pcArray->NumElements() != uiNumFaces)
	{
		return;
	}

	uiKept = 0;
	for (i = 0; i < uiNumFaces; i++)
	{
		if (paiNewFace->GetValue(i) >= 0)
		{
			if (uiKept != i)
			{
				*pcArray->Get(uiKept) = *pcArray->Get(i);
			}
			uiKept++;
		}
	}
	pcArray->RemoveRange(uiKept, uiNumFaces);
}


#endif // __MESH_DETAIL_H__

