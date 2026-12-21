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
#include "BlockMap.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBlockMap::Init(void)
{
	PreInit();
	CBaseMap::Init();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBlockMap::Free(void)
{
	CBaseMap::Free();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBlockMap::Class(void)
{
	CBaseMap::Class();
	M_Class();
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing of its own: its fields are declared (Class), saved and loaded
// for it.
//
//////////////////////////////////////////////////////////////////////////
bool CBlockMap::Load(CObjectReader* pcFile)
{
	return CBaseMap::Load(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
// Nothing of its own: its fields are declared (Class), saved and loaded
// for it.
//
//////////////////////////////////////////////////////////////////////////
bool CBlockMap::Save(CObjectWriter* pcFile)
{
	return CBaseMap::Save(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CBlockMap* CBlockMap::GetBlockMap(void)
{
	return this;
}


