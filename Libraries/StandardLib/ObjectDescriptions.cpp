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
#include "BaseLib/ConstructorCall.h"
#include "BaseLib/PointerFunctions.h"
#include "BaseLib/StringHelper.h"
#include "BaseObject.h"
#include "Class.h"
#include "EmbeddedObjectField.h"
#include "PointerField.h"
#include "PrimitiveField.h"
#include "UnmanagedField.h"
#include "ObjectFileGeneral.h"
#include "ObjectDescriptions.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SObjectFieldDescription::Init(const char* szFieldName, const char* szClassName, EPrimitiveType eFieldType, uint32 uiFieldElementSize, uint32 uiFieldLength)
{
	szName.Init(szFieldName);
	szClass.Init(szClassName);
	eType = eFieldType;
	uiElementSize = uiFieldElementSize;
	uiLength = uiFieldLength;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void SObjectFieldDescription::Kill(void)
{
	szClass.Kill();
	szName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool SObjectFieldDescription::Write(CFileWriter* pcFile)
{
	ReturnOnFalse(szName.WriteString(pcFile));
	ReturnOnFalse(szClass.WriteString(pcFile));
	ReturnOnFalse(pcFile->WriteInt32((int32)eType));
	ReturnOnFalse(pcFile->WriteInt32(uiElementSize));
	return pcFile->WriteInt32(uiLength);
}


//////////////////////////////////////////////////////////////////////////
//
// The reverse of Write, into a description not yet initialised (ReadString
// initialises a string).  One that fails is left initialised, to be
// killed.
//
//////////////////////////////////////////////////////////////////////////
bool SObjectFieldDescription::Read(CFileReader* pcFile)
{
	int32	iType;

	eType = PT_Undefined;
	uiElementSize = 0;
	uiLength = 0;
	if (!szName.ReadString(pcFile))
	{
		szName.Init();
		szClass.Init();
		return false;
	}
	if (!szClass.ReadString(pcFile))
	{
		szClass.Init();
		return false;
	}
	ReturnOnFalse(pcFile->ReadInt32(&iType));
	eType = (EPrimitiveType)iType;
	ReturnOnFalse(pcFile->ReadInt32(&uiElementSize));
	return pcFile->ReadInt32(&uiLength);
}


//////////////////////////////////////////////////////////////////////////
//
// The same name and what it is: a field read as psOther was written.
//
//////////////////////////////////////////////////////////////////////////
bool SObjectFieldDescription::Equals(SObjectFieldDescription* psOther)
{
	return szName.Equals(psOther->szName) && szClass.Equals(psOther->szClass) && (eType == psOther->eType) &&
		(uiElementSize == psOther->uiElementSize) && (uiLength == psOther->uiLength);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static void KillFieldDescriptions(CArrayObjectFieldDescription* pacFields)
{
	size	i;

	for (i = 0; i < pacFields->NumElements(); i++)
	{
		pacFields->Get(i)->Kill();
	}
	pacFields->Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static bool WriteFieldDescriptions(CFileWriter* pcFile, CArrayObjectFieldDescription* pacFields)
{
	size	i;

	ReturnOnFalse(pcFile->WriteSize(pacFields->NumElements()));
	for (i = 0; i < pacFields->NumElements(); i++)
	{
		ReturnOnFalse(pacFields->Get(i)->Write(pcFile));
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Into an array initialised and empty.  What was read of a field that
// failed is in the array, to be killed with it.
//
//////////////////////////////////////////////////////////////////////////
static bool ReadFieldDescriptions(CFileReader* pcFile, CArrayObjectFieldDescription* pacFields)
{
	size	i;
	size	uiNumFields;

	ReturnOnFalse(pcFile->ReadSize(&uiNumFields));
	for (i = 0; i < uiNumFields; i++)
	{
		ReturnOnFalse(pacFields->Add()->Read(pcFile));
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A class with no fields, to be read.
//
//////////////////////////////////////////////////////////////////////////
void CObjectClassDescription::Init(const char* szName)
{
	mszName.Init(szName);
	macEmbedded.Init();
	macPointers.Init();
	macPrimitives.Init();
	macUnmanaged.Init();
}


//////////////////////////////////////////////////////////////////////////
//
// The fields of pcObject's class as its Class() declares them, which are
// what SaveManaged writes, in its order.  Weak pointers aren't saved, so
// aren't described.  An embedded object's class is its own: its field's
// is NULL, the field being made before the object it holds has a class.
//
//////////////////////////////////////////////////////////////////////////
void CObjectClassDescription::Init(CBaseObject* pcObject)
{
	CClass*				pcClass;
	CArrayVoidPtr*		papv;
	CField*				pcField;
	CUnmanagedField*	pcUnmanaged;
	size				i;

	pcClass = pcObject->GetClass();
	Init(pcClass->GetName());

	papv = pcClass->GetEmbeddedObjectFields();
	for (i = 0; i < papv->NumElements(); i++)
	{
		pcField = (CField*)papv->GetPtr(i);
		macEmbedded.Add()->Init(pcField->GetName(), pcObject->GetEmbeddedField(i)->GetClass()->GetName(), PT_Undefined, 0, 0);
	}
	papv = pcClass->GetPointerFields();
	for (i = 0; i < papv->NumElements(); i++)
	{
		pcField = (CField*)papv->GetPtr(i);
		macPointers.Add()->Init(pcField->GetName(), "", PT_Undefined, 0, 0);
	}
	papv = pcClass->GetPrimitiveFields();
	for (i = 0; i < papv->NumElements(); i++)
	{
		pcField = (CField*)papv->GetPtr(i);
		macPrimitives.Add()->Init(pcField->GetName(), pcField->GetClass()->GetName(), PT_Undefined, 0, 0);
	}
	papv = pcClass->GetUnmanagedFields();
	for (i = 0; i < papv->NumElements(); i++)
	{
		pcUnmanaged = (CUnmanagedField*)papv->GetPtr(i);
		macUnmanaged.Add()->Init(pcUnmanaged->GetName(), "", pcUnmanaged->GetType(), (uint32)pcUnmanaged->GetSizeOf(), (uint32)pcUnmanaged->GetLength());
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CObjectClassDescription::Kill(void)
{
	KillFieldDescriptions(&macUnmanaged);
	KillFieldDescriptions(&macPrimitives);
	KillFieldDescriptions(&macPointers);
	KillFieldDescriptions(&macEmbedded);
	mszName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CObjectClassDescription::Write(CFileWriter* pcFile)
{
	ReturnOnFalse(mszName.WriteString(pcFile));
	ReturnOnFalse(WriteFieldDescriptions(pcFile, &macEmbedded));
	ReturnOnFalse(WriteFieldDescriptions(pcFile, &macPointers));
	ReturnOnFalse(WriteFieldDescriptions(pcFile, &macPrimitives));
	return WriteFieldDescriptions(pcFile, &macUnmanaged);
}


//////////////////////////////////////////////////////////////////////////
//
// The reverse of Write, into a description not yet initialised: it is
// initialised, and killed with what it read if it fails.
//
//////////////////////////////////////////////////////////////////////////
bool CObjectClassDescription::Read(CFileReader* pcFile)
{
	CChars	szName;
	bool	bResult;

	if (!szName.ReadString(pcFile))
	{
		return false;
	}
	Init(szName.Text());
	szName.Kill();

	bResult = ReadFieldDescriptions(pcFile, &macEmbedded);
	bResult = bResult && ReadFieldDescriptions(pcFile, &macPointers);
	bResult = bResult && ReadFieldDescriptions(pcFile, &macPrimitives);
	bResult = bResult && ReadFieldDescriptions(pcFile, &macUnmanaged);
	if (!bResult)
	{
		Kill();
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CObjectDescriptions::Init(void)
{
	mapcClasses.Init();
	mcIndices.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CObjectDescriptions::Kill(void)
{
	Clear();
	mcIndices.Kill();
	mapcClasses.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CObjectDescriptions::Clear(void)
{
	size						i;
	CObjectClassDescription*	pcClass;

	for (i = 0; i < mapcClasses.NumElements(); i++)
	{
		pcClass = mapcClasses.GetPtr(i);
		SafeKill(pcClass);
	}
	mapcClasses.Kill();
	mapcClasses.Init();
	mcIndices.Kill();
	mcIndices.Init();
}


//////////////////////////////////////////////////////////////////////////
//
// The index of pcObject's class, described from its Class() the first
// time, with the classes of the objects embedded in it.
//
//////////////////////////////////////////////////////////////////////////
int32 CObjectDescriptions::Add(CBaseObject* pcObject)
{
	CClass*						pcClass;
	int32						iIndex;
	CObjectClassDescription*	pcDescription;
	size						i;

	pcClass = pcObject->GetClass();
	iIndex = mcIndices.Get(pcClass->GetName(), -1);
	if (iIndex >= 0)
	{
		return iIndex;
	}

	pcDescription = NewMalloc<CObjectClassDescription>();
	pcDescription->Init(pcObject);
	iIndex = (int32)mapcClasses.NumElements();
	mapcClasses.Add(pcDescription);
	mcIndices.Put(pcClass->GetName(), iIndex);

	for (i = 0; i < pcObject->NumEmbeddedFields(); i++)
	{
		Add(pcObject->GetEmbeddedField(i));
	}
	return iIndex;
}


//////////////////////////////////////////////////////////////////////////
//
// NULL past the last.
//
//////////////////////////////////////////////////////////////////////////
CObjectClassDescription* CObjectDescriptions::Get(int32 iIndex)
{
	if ((iIndex < 0) || ((size)iIndex >= mapcClasses.NumElements()))
	{
		return NULL;
	}
	return mapcClasses.GetPtr(iIndex);
}


//////////////////////////////////////////////////////////////////////////
//
// NULL if none is of that name.
//
//////////////////////////////////////////////////////////////////////////
CObjectClassDescription* CObjectDescriptions::Get(const char* szClassName)
{
	return Get(mcIndices.Get(szClassName, -1));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CObjectDescriptions::NumClasses(void)
{
	return mapcClasses.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CObjectDescriptions::Write(CFileWriter* pcFile)
{
	size	i;

	ReturnOnFalse(pcFile->WriteInt32(OBJECT_DESCRIPTIONS));
	ReturnOnFalse(pcFile->WriteSize(mapcClasses.NumElements()));
	for (i = 0; i < mapcClasses.NumElements(); i++)
	{
		ReturnOnFalse(mapcClasses.GetPtr(i)->Write(pcFile));
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The descriptions read replace any there were.  None are kept if they
// can't be read.
//
//////////////////////////////////////////////////////////////////////////
bool CObjectDescriptions::Read(CFileReader* pcFile)
{
	int32						iMagic;
	size						uiNumClasses;
	size						i;
	CObjectClassDescription*	pcDescription;

	Clear();
	if (!pcFile->ReadInt32(&iMagic) || (iMagic != OBJECT_DESCRIPTIONS) || !pcFile->ReadSize(&uiNumClasses))
	{
		return false;
	}
	for (i = 0; i < uiNumClasses; i++)
	{
		pcDescription = NewMalloc<CObjectClassDescription>();
		if (!pcDescription->Read(pcFile))
		{
			free(pcDescription);
			Clear();
			return false;
		}
		mapcClasses.Add(pcDescription);
		mcIndices.Put(pcDescription->mszName.Text(), (int32)i);
	}
	return true;
}

