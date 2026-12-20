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
#ifndef __MESH_SMOOTH_FACES_H__
#define __MESH_SMOOTH_FACES_H__
#include "BaseLib/ArrayInt.h"
#include "MeshModifier.h"


class CMeshSmoothFaces : public CMeshModifier
{
CONSTRUCTABLE(CMeshSmoothFaces);
DESTRUCTABLE(CMeshSmoothFaces);
public:
	void	Init(void);
	void	Class(void) override;
	bool	Load(CFileReader* pcFile) override;
	bool	Save(CFileWriter* pcFile) override;

	void		GenerateNormals(CMesh* pcMesh);
	Ptr<CMesh>	Modify(ELifetime eLifetime, Ptr<CMesh> pMesh) override;
};


#endif // __MESH_SMOOTH_FACES_H__

