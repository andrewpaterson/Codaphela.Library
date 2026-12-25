/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela StandardLib

Codaphela StandardLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela StandardLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela StandardLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "Objects.h"
#include "BaseObject.h"
#include "ObjectHeader.h"
#include "ObjectsLock.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* CBaseObject::PrintIdentifier(CChars* psz)
{
	AppendObjectIdentifier(psz, ClassName(), GetIndex(), GetName());
	return psz->Text();
}


//////////////////////////////////////////////////////////////////////////
//
// What points at this, and at each object embedded in it.
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::PrintFroms(CChars* psz)
{
	OBJECTS_READ();

	CChars				sz;
	size				i;
	size				iNumEmbedded;
	CEmbeddedObject*	pcEmbedded;
	size				j;
	size				iNumHeapFroms;
	CEmbeddedObject*	pcFromObject;
	size				iLength;
	CChars				szLine;
	size				uiNumWeakFroms;

	sz.Init();

	sz.Append("-- ");
	PrintObject(&sz);
	sz.Append(" --\n");
	iLength = sz.Length()-1;

	szLine.Init('-', iLength);
	szLine.AppendNewLine();

	sz.Insert(0, &szLine);
	sz.Append("Total Heap Froms [");
	sz.Append(NumHeapFroms());
	sz.Append("], ");

	sz.Append("Stack Froms [");
	sz.Append(NumStackFroms());
	sz.Append("]\n");

	iNumEmbedded = NumEmbedded();
	for (i = 0; i < iNumEmbedded; i++)
	{
		pcEmbedded = GetEmbeddedObject(i);
		iNumHeapFroms = pcEmbedded->CEmbeddedObject::NumHeapFroms();
		sz.Append("Embedded ");
		sz.Append(i);
		sz.Append(" Heap Froms [");
		sz.Append(iNumHeapFroms);
		sz.Append("], ");
		sz.Append("Stack Froms [");
		sz.Append(pcEmbedded->CEmbeddedObject::NumStackFroms());
		sz.Append("]");
		uiNumWeakFroms = GetObjectsOrDefault()->GetWeakFroms()->NumWeakFroms(pcEmbedded);
		if (uiNumWeakFroms > 0)
		{
			sz.Append(", Weak Froms [");
			sz.Append(uiNumWeakFroms);
			sz.Append("]");
		}
		sz.AppendNewLine();

		for (j = 0; j < iNumHeapFroms; j++)
		{
			pcFromObject = pcEmbedded->GetHeapFrom(j);
			sz.Append(" ");
			pcFromObject->PrintObject(&sz);
			sz.AppendNewLine();
		}
		pcEmbedded->PrintWeakFroms(&sz);
	}

	sz.Append(&szLine);
	szLine.Kill();

	psz->Append(&sz);
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::DumpFroms(void)
{
	CChars	sz;

	sz.Init();
	PrintFroms(&sz);
	sz.DumpKill();
}


//////////////////////////////////////////////////////////////////////////
//
// What this, and each object embedded in it, points at.
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::PrintPointerTos(CChars* psz)
{
	OBJECTS_READ();

	CChars								sz;
	size								i;
	size								iNumEmbedded;
	CEmbeddedObject*					pcEmbedded;
	size								j;
	size								iNumTos;
	CEmbeddedObject**					ppcToObject;
	size								iLength;
	CChars								szLine;
	CArrayEmbeddedObjectPtr				acTos;
	CBaseObject*						pcToObject;
	size								iTotalTos;

	sz.Init();

	sz.Append("-- ");
	PrintObject(&sz);
	sz.Append(" --\n");
	iLength = sz.Length()-1;

	szLine.Init('-', iLength);
	szLine.AppendNewLine();

	iTotalTos = 0;
	iNumEmbedded = NumEmbedded();
	for (i = 0; i < iNumEmbedded; i++)
	{
		pcEmbedded = GetEmbeddedObject(i);
		iTotalTos += pcEmbedded->NumPointerTos();
	}

	sz.Insert(0, &szLine);
	sz.Append("Total Tos [");
	sz.Append(iTotalTos);
	sz.Append("]\n");

	for (i = 0; i < iNumEmbedded; i++)
	{
		pcEmbedded = GetEmbeddedObject(i);
		acTos.Init();
		pcEmbedded->BaseGetPointerTos(&acTos);
		iNumTos = acTos.NumElements();
		sz.Append("Embedded ");
		sz.Append(i);
		sz.Append(" Tos [");
		sz.Append(iNumTos);
		sz.Append("]\n");

		for (j = 0; j < iNumTos; j++)
		{
			ppcToObject = acTos.Get(j);  //A pointed to never comes back NULL.
			sz.Append(" ");

			if ((*ppcToObject)->IsBaseObject())
			{
				pcToObject = (CBaseObject*)*ppcToObject;
				pcToObject->PrintObject(&sz);
			}
			else
			{
				sz.Append("HollowEmbeddedObject");
			}
			sz.AppendNewLine();
		}

		acTos.Kill();
	}

	sz.Append(&szLine);
	szLine.Kill();

	psz->Append(&sz);
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::DumpPointerTos(void)
{
	CChars	sz;

	sz.Init();
	PrintPointerTos(&sz);
	sz.DumpKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::Print(CChars* psz)
{
	PrintState(psz);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::PrintState(CChars* psz)
{
	int		iDistToRoot;

	iDistToRoot = GetDistToRoot();
	PrintIdentifier(psz);
	psz->Append(" R");
	if (iDistToRoot >= 0)
	{
		psz->Append(iDistToRoot);
	}
	else if (iDistToRoot == UNATTACHED_DIST_TO_ROOT)
	{
		psz->Append("u");
	}
	else if (iDistToRoot == CLEARED_DIST_TO_ROOT)
	{
		psz->Append("c");
	}
	else
	{
		psz->Append("x");
	}
	psz->Append(" S");
	if (!IsAllocatedInObjects())
	{
		psz->Append("0");
	}
	else
	{
		psz->Append("u");
	}

	psz->Append(" (");
	PrintFlagsShorthand(psz);
	psz->Append(")");
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::PrintFlagsShorthand(CChars* psz)
{
	CChars	sz;
	size	uiEnd;
	size	ui;
	char	c;
	bool	bPrintNext;

	sz.Init();
	PrintFlags(&sz);

	bPrintNext = true;
	uiEnd = sz.Length();
	for (ui = 0; ui < uiEnd; ui++)
	{
		c = sz.GetChar(ui);
		if (c == ',')
		{
			psz->Append(c);
		}
		if (c == ' ')
		{
			psz->Append(c);
			bPrintNext = true;
		}
		else if (c == '_')
		{
			bPrintNext = true;
		}
		else
		{
			if (bPrintNext)
			{
				psz->Append(c);
				bPrintNext = false;
			}
		}
	}

	sz.Kill();
}


struct SObjectFlagName
{
	uint16		uiFlag;
	const char*	szName;
};


static const SObjectFlagName	gasObjectFlagNames[] =
{
	{ OBJECT_FLAGS_INVALIDATED, "INVALIDATED" },
	{ OBJECT_FLAGS_CALLED_CONSTRUCTOR, "CALLED_CONSTRUCTOR" },
	{ OBJECT_FLAGS_DIRTY, "DIRTY" },
	{ OBJECT_FLAGS_FREED, "FREED" },
	{ OBJECT_FLAGS_DUMPED, "DUMPED" },
	{ OBJECT_FLAGS_STORED, "STORED" },
	{ OBJECT_FLAGS_TESTED_FOR_SANITY, "TESTED_FOR_SANITY" },
	{ OBJECT_FLAGS_CALLED_ALLOCATE, "CALLED_ALLOCATE" },
	{ OBJECT_FLAGS_CALLED_INIT, "CALLED_INIT" },
	{ OBJECT_FLAGS_CALLED_KILL, "CALLED_KILL" },
	{ OBJECT_FLAGS_CALLED_CLASS, "CALLED_CLASS" },
	{ OBJECT_FLAGS_TRANSIENT, "TRANSIENT" },
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::PrintFlags(CChars* psz)
{
	uint16	uiFlags;
	size	i;

	uiFlags = GetFlags();
	for (i = 0; i < sizeof(gasObjectFlagNames) / sizeof(gasObjectFlagNames[0]); i++)
	{
		if (uiFlags & gasObjectFlagNames[i].uiFlag)
		{
			psz->Append(gasObjectFlagNames[i].szName);
			psz->Append(", ");
		}
	}

	if (psz->EndsWith(", "))
	{
		psz->RemoveFromEnd(2);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::DumpFlags(void)
{
	CChars	sz;

	sz.Init();
	PrintFlags(&sz);
	sz.AppendNewLine();
	sz.DumpKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBaseObject::Dump(void)
{
}

