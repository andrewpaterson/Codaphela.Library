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
#include "BaseLib/ArrayRecords.h"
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
void SObjectFieldDescription::Init(const char* szFieldName, const char* szClassName, EPrimitiveType eFieldType, uint32 uiFieldElementSize, uint32 uiFieldLength, const char* szDeclaringClassName)
{
	szName.Init(szFieldName);
	szClass.Init(szClassName);
	szDeclaringClass.Init(szDeclaringClassName);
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
	szDeclaringClass.Kill();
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
	ReturnOnFalse(szDeclaringClass.WriteString(pcFile));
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
		szDeclaringClass.Init();
		return false;
	}
	if (!szClass.ReadString(pcFile))
	{
		szClass.Init();
		szDeclaringClass.Init();
		return false;
	}
	if (!szDeclaringClass.ReadString(pcFile))
	{
		szDeclaringClass.Init();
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
	return szName.Equals(psOther->szName) && szClass.Equals(psOther->szClass) && szDeclaringClass.Equals(psOther->szDeclaringClass) && (eType == psOther->eType) &&
		(uiElementSize == psOther->uiElementSize) && (uiLength == psOther->uiLength);
}


//////////////////////////////////////////////////////////////////////////
//
// A class with no fields, to be read.
//
//////////////////////////////////////////////////////////////////////////
void CObjectClassDescription::Init(const char* szName)
{
	meMatch = OCM_Unchecked;
	muiSaveVersion = 0;
	mszName.Init(szName);
	maszBases.Init();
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
	CPointerField*		pcPointer;
	size				i;

	pcClass = pcObject->GetClass();
	Init(pcClass->GetName());
	muiSaveVersion = pcObject->SaveVersion();
	for (i = 0; i < pcClass->NumBases(); i++)
	{
		maszBases.Add(pcClass->GetBase(i));
	}

	papv = pcClass->GetEmbeddedObjectFields();
	for (i = 0; i < papv->NumElements(); i++)
	{
		pcField = (CField*)papv->GetPtr(i);
		macEmbedded.Add()->Init(pcField->GetName(), pcObject->GetEmbeddedField(i)->GetClass()->GetName(), PT_Undefined, 0, 0, pcField->GetDeclaringClass());
	}
	papv = pcClass->GetPointerFields();
	for (i = 0; i < papv->NumElements(); i++)
	{
		pcPointer = (CPointerField*)papv->GetPtr(i);
		macPointers.Add()->Init(pcPointer->GetName(), pcPointer->GetPointedClass(), PT_Undefined, 0, 0, pcPointer->GetDeclaringClass());
	}
	papv = pcClass->GetPrimitiveFields();
	for (i = 0; i < papv->NumElements(); i++)
	{
		pcField = (CField*)papv->GetPtr(i);
		macPrimitives.Add()->Init(pcField->GetName(), pcField->GetClass()->GetName(), PT_Undefined, 0, 0, pcField->GetDeclaringClass());
	}
	papv = pcClass->GetUnmanagedFields();
	for (i = 0; i < papv->NumElements(); i++)
	{
		pcUnmanaged = (CUnmanagedField*)papv->GetPtr(i);
		macUnmanaged.Add()->Init(pcUnmanaged->GetName(), "", pcUnmanaged->GetType(), (uint32)pcUnmanaged->GetSizeOf(), (uint32)pcUnmanaged->GetLength(), pcUnmanaged->GetDeclaringClass());
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CObjectClassDescription::Kill(void)
{
	KillRecords(&macUnmanaged);
	KillRecords(&macPrimitives);
	KillRecords(&macPointers);
	KillRecords(&macEmbedded);
	maszBases.Kill();
	mszName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A description's bases: how many, then each name.
//
//////////////////////////////////////////////////////////////////////////
static bool WriteBases(CFileWriter* pcFile, CArrayChars* paszBases)
{
	size	i;

	ReturnOnFalse(pcFile->WriteInt32((int32)paszBases->NumElements()));
	for (i = 0; i < paszBases->NumElements(); i++)
	{
		ReturnOnFalse(paszBases->Get(i)->WriteString(pcFile));
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The reverse of WriteBases, into an initialised array.
//
//////////////////////////////////////////////////////////////////////////
static bool ReadBases(CFileReader* pcFile, CArrayChars* paszBases)
{
	int32	iNumBases;
	int32	i;
	CChars	szBase;

	ReturnOnFalse(pcFile->ReadInt32(&iNumBases));
	if (iNumBases < 0)
	{
		return false;
	}
	for (i = 0; i < iNumBases; i++)
	{
		ReturnOnFalse(szBase.ReadString(pcFile));
		paszBases->Add(&szBase);
		szBase.Kill();
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The bases, a comma between each, added to *psz.
//
//////////////////////////////////////////////////////////////////////////
static void AppendBases(CChars* psz, CArrayChars* paszBases)
{
	size	i;

	for (i = 0; i < paszBases->NumElements(); i++)
	{
		if (i > 0)
		{
			psz->Append(", ");
		}
		psz->Append(paszBases->Get(i));
	}
}




//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CObjectClassDescription::Write(CFileWriter* pcFile)
{
	ReturnOnFalse(mszName.WriteString(pcFile));
	ReturnOnFalse(pcFile->WriteInt32(muiSaveVersion));
	ReturnOnFalse(WriteBases(pcFile, &maszBases));
	ReturnOnFalse(WriteRecords(pcFile, &macEmbedded));
	ReturnOnFalse(WriteRecords(pcFile, &macPointers));
	ReturnOnFalse(WriteRecords(pcFile, &macPrimitives));
	return WriteRecords(pcFile, &macUnmanaged);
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

	bResult = pcFile->ReadInt32(&muiSaveVersion);
	bResult = bResult && ReadBases(pcFile, &maszBases);
	bResult = bResult && ReadRecords(pcFile, &macEmbedded);
	bResult = bResult && ReadRecords(pcFile, &macPointers);
	bResult = bResult && ReadRecords(pcFile, &macPrimitives);
	bResult = bResult && ReadRecords(pcFile, &macUnmanaged);
	if (!bResult)
	{
		Kill();
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The first of one kind of field that isn't as pcNow has it, added to
// *pszDifference; false if they're all the same, in the same order.
//
//////////////////////////////////////////////////////////////////////////
static bool ObjectFieldsDiffer(CArrayObjectFieldDescription* pacWritten, CArrayObjectFieldDescription* pacNow, CChars* pszDifference)
{
	size						i;
	SObjectFieldDescription*	psWritten;
	SObjectFieldDescription*	psNow;

	for (i = 0; (i < pacWritten->NumElements()) || (i < pacNow->NumElements()); i++)
	{
		if (i >= pacNow->NumElements())
		{
			pszDifference->Append("the field [");
			pszDifference->Append(pacWritten->Get(i)->szName.Text());
			pszDifference->Append("] has been lost");
			return true;
		}
		psNow = pacNow->Get(i);
		if (i >= pacWritten->NumElements())
		{
			pszDifference->Append("the field [");
			pszDifference->Append(psNow->szName.Text());
			pszDifference->Append("] has been gained");
			return true;
		}
		psWritten = pacWritten->Get(i);
		if (!psWritten->Equals(psNow))
		{
			pszDifference->Append("the field [");
			pszDifference->Append(psWritten->szName.Text());
			if (psWritten->szName.Equals(psNow->szName))
			{
				pszDifference->Append("] has changed in kind");
			}
			else
			{
				pszDifference->Append("] has [");
				pszDifference->Append(psNow->szName.Text());
				pszDifference->Append("] in its place");
			}
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the class as it is now, pcNow, isn't as this describes it:
// its Save's version changed, or a field gained, lost, moved or changed
// in kind (an embedded object's class, a primitive's, an unmanaged
// field's type, size or length).  The first difference is added to
// *pszDifference.
//
//////////////////////////////////////////////////////////////////////////
bool CObjectClassDescription::Differs(CObjectClassDescription* pcNow, CChars* pszDifference)
{
	if (muiSaveVersion != pcNow->muiSaveVersion)
	{
		pszDifference->Append("its Save wrote version [");
		pszDifference->Append(muiSaveVersion);
		pszDifference->Append("] and writes version [");
		pszDifference->Append(pcNow->muiSaveVersion);
		pszDifference->Append("] now");
		return true;
	}
	if (!maszBases.Equals(&pcNow->maszBases))
	{
		pszDifference->Append("its bases were [");
		AppendBases(pszDifference, &maszBases);
		pszDifference->Append("] and are [");
		AppendBases(pszDifference, &pcNow->maszBases);
		pszDifference->Append("] now");
		return true;
	}
	return ObjectFieldsDiffer(&macEmbedded, &pcNow->macEmbedded, pszDifference) ||
		ObjectFieldsDiffer(&macPointers, &pcNow->macPointers, pszDifference) ||
		ObjectFieldsDiffer(&macPrimitives, &pcNow->macPrimitives, pszDifference) ||
		ObjectFieldsDiffer(&macUnmanaged, &pcNow->macUnmanaged, pszDifference);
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
	iIndex = IndexOf(pcClass->GetName());
	if (iIndex >= 0)
	{
		return iIndex;
	}

	pcDescription = NewMalloc<CObjectClassDescription>();
	pcDescription->Init(pcObject);
	iIndex = (int32)mapcClasses.NumElements();
	mapcClasses.Add(pcDescription);
	mcIndices.Put(pcClass->GetName(), &iIndex);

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
	return Get(IndexOf(szClassName));
}


//////////////////////////////////////////////////////////////////////////
//
// -1 if no class is of that name.
//
//////////////////////////////////////////////////////////////////////////
int32 CObjectDescriptions::IndexOf(const char* szClassName)
{
	int32*	piIndex;

	piIndex = mcIndices.Get(szClassName);
	return (piIndex != NULL) ? *piIndex : -1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CObjectDescriptions::IsMismatched(void)
{
	size	i;

	for (i = 0; i < mapcClasses.NumElements(); i++)
	{
		if (mapcClasses.GetPtr(i)->meMatch == OCM_Differs)
		{
			return true;
		}
	}
	return false;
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
	int32						iIndex;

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
		iIndex = (int32)i;
		mcIndices.Put(pcDescription->mszName.Text(), &iIndex);
	}
	return true;
}

