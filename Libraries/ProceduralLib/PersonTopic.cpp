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
#include "PersonTopic.h"


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonTopic::Init(CPersonWorld* pcWorld)
{
	mpcWorld = pcWorld;
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void CPersonTopic::Kill(void)
{
	mpcWorld = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// For a topic that has something of its own to save.
//
//////////////////////////////////////////////////////////////////////////
bool CPersonTopic::Write(CFileWriter*) { return true; }
bool CPersonTopic::Read(CFileReader*) { return true; }


//////////////////////////////////////////////////////////////////////////
//
// Somebody's died or goes for good: what it has of them is undone.
//
//////////////////////////////////////////////////////////////////////////
void CPersonTopic::Forget(uint16) {}


//////////////////////////////////////////////////////////////////////////
//
// Their number's somebody else's from now on, so nothing that was left of whoever had it can stay.
//
//////////////////////////////////////////////////////////////////////////
void CPersonTopic::BeNew(uint16) {}
