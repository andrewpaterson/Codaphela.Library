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
GNU General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela StandardLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#include "BaseLib/Logger.h"
#include "Classes.h"
#include "BaseObject.h"
#include "ObjectSchema.h"


//////////////////////////////////////////////////////////////////////////
//
// An empty schema: no name, version 0.0, this build's sizes and no class.
//
//////////////////////////////////////////////////////////////////////////
void CObjectSchema::Init(void)
{
	Init("", 0, 0);
}


//////////////////////////////////////////////////////////////////////////
//
// The schema of a new store of the schema szName, its classes at major
// version uiMajorVersion, written by a program at uiMinorVersion.
//
//////////////////////////////////////////////////////////////////////////
void CObjectSchema::Init(const char* szName, uint32 uiMajorVersion, uint32 uiMinorVersion)
{
	mszName.Init(szName);
	muiMajorVersion = uiMajorVersion;
	muiMinorVersion = uiMinorVersion;
	SetThisBuildsSizes();
	muiNextClassType = FIRST_PROGRAM_CLASS_TYPE;
	mbEvolving = false;
	muiEvolvingFrom = 0;
	muiEvolvingTo = 0;
	mapcClasses.Init();
	mauiClassTypes.Init();
	mcIndices.Init();
	mcIndicesByType.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CObjectSchema::Kill(void)
{
	Clear();
	mcIndicesByType.Kill();
	mcIndices.Kill();
	mauiClassTypes.Kill();
	mapcClasses.Kill();
	mszName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Frees every class, leaving none.
//
//////////////////////////////////////////////////////////////////////////
void CObjectSchema::Clear(void)
{
	FreeClassDescriptions(&mapcClasses);
	mauiClassTypes.Kill();
	mauiClassTypes.Init();
	mcIndices.Kill();
	mcIndices.Init();
	mcIndicesByType.Kill();
	mcIndicesByType.Init();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CObjectSchema::SetThisBuildsSizes(void)
{
	muiIntSize = (uint32)sizeof(int);
	muiSizeSize = (uint32)sizeof(size);
	muiPointerSize = (uint32)sizeof(void*);
}


//////////////////////////////////////////////////////////////////////////
//
// Writes the frozen layout, never checked against a schema: the magic and the
// layout's number, then the identity, the sizes, the next class number,
// the mark of an evolution under way and each class's number and
// description.  A change to it is a new OBJECT_SCHEMA_FORMAT, Read
// keeping the old ones' reading.
//
//////////////////////////////////////////////////////////////////////////
bool CObjectSchema::Write(CFileWriter* pcFile)
{
	size	i;

	ReturnOnFalse(pcFile->WriteInt32((int32)OBJECT_SCHEMA));
	ReturnOnFalse(pcFile->WriteInt32((int32)OBJECT_SCHEMA_FORMAT));
	ReturnOnFalse(mszName.WriteString(pcFile));
	ReturnOnFalse(pcFile->WriteInt32(muiMajorVersion));
	ReturnOnFalse(pcFile->WriteInt32(muiMinorVersion));
	ReturnOnFalse(pcFile->WriteInt32(muiIntSize));
	ReturnOnFalse(pcFile->WriteInt32(muiSizeSize));
	ReturnOnFalse(pcFile->WriteInt32(muiPointerSize));
	ReturnOnFalse(pcFile->WriteInt32(muiNextClassType));
	ReturnOnFalse(pcFile->WriteBool(mbEvolving));
	ReturnOnFalse(pcFile->WriteInt32(muiEvolvingFrom));
	ReturnOnFalse(pcFile->WriteInt32(muiEvolvingTo));
	ReturnOnFalse(pcFile->WriteSize(mapcClasses.NumElements()));
	for (i = 0; i < mapcClasses.NumElements(); i++)
	{
		ReturnOnFalse(pcFile->WriteInt32(*mauiClassTypes.Get(i)));
		ReturnOnFalse(mapcClasses.GetPtr(i)->Write(pcFile));
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Reads what Write wrote into an initialised schema, replacing what it
// held; false, leaving it holding no class, if the data isn't a schema
// of a layout this build reads, or a class's number is held twice.
//
//////////////////////////////////////////////////////////////////////////
bool CObjectSchema::Read(CFileReader* pcFile)
{
	int32						iMagic;
	int32						iFormat;
	size						uiNumClasses;
	size						i;
	uint32						uiClassType;
	CObjectClassDescription*	pcDescription;
	bool						bResult;

	Clear();
	if (!pcFile->ReadInt32(&iMagic) || (iMagic != OBJECT_SCHEMA) || !pcFile->ReadInt32(&iFormat) || (iFormat != OBJECT_SCHEMA_FORMAT))
	{
		return false;
	}

	mszName.Kill();
	if (!mszName.ReadString(pcFile))
	{
		mszName.Init();
		return false;
	}
	bResult = pcFile->ReadInt32(&muiMajorVersion);
	bResult = bResult && pcFile->ReadInt32(&muiMinorVersion);
	bResult = bResult && pcFile->ReadInt32(&muiIntSize);
	bResult = bResult && pcFile->ReadInt32(&muiSizeSize);
	bResult = bResult && pcFile->ReadInt32(&muiPointerSize);
	bResult = bResult && pcFile->ReadInt32(&muiNextClassType);
	bResult = bResult && pcFile->ReadBool(&mbEvolving);
	bResult = bResult && pcFile->ReadInt32(&muiEvolvingFrom);
	bResult = bResult && pcFile->ReadInt32(&muiEvolvingTo);
	bResult = bResult && pcFile->ReadSize(&uiNumClasses);
	if (!bResult)
	{
		return false;
	}

	for (i = 0; i < uiNumClasses; i++)
	{
		if (!pcFile->ReadInt32(&uiClassType))
		{
			Clear();
			return false;
		}
		pcDescription = NewMalloc<CObjectClassDescription>();
		if (!pcDescription->Read(pcFile))
		{
			free(pcDescription);
			Clear();
			return false;
		}
		if (!AddClass(uiClassType, pcDescription))
		{
			SafeKill(pcDescription);
			Clear();
			return false;
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
const char* CObjectSchema::GetName(void)
{
	return mszName.Text();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CObjectSchema::GetMajorVersion(void)
{
	return muiMajorVersion;
}


//////////////////////////////////////////////////////////////////////////
//
// The minor version of the program that last wrote to the store.
//
//////////////////////////////////////////////////////////////////////////
uint32 CObjectSchema::GetMinorVersion(void)
{
	return muiMinorVersion;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CObjectSchema::SetIdentity(const char* szName, uint32 uiMajorVersion, uint32 uiMinorVersion)
{
	mszName.Set(szName);
	muiMajorVersion = uiMajorVersion;
	muiMinorVersion = uiMinorVersion;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CObjectSchema::SetMinorVersion(uint32 uiMinorVersion)
{
	muiMinorVersion = uiMinorVersion;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the store was written by a build of this build's sizes.
//
//////////////////////////////////////////////////////////////////////////
bool CObjectSchema::HasThisBuildsSizes(void)
{
	return (muiIntSize == (uint32)sizeof(int)) && (muiSizeSize == (uint32)sizeof(size)) && (muiPointerSize == (uint32)sizeof(void*));
}


//////////////////////////////////////////////////////////////////////////
//
// The sizes recorded, as "int [4], size [8], pointer [8]".
//
//////////////////////////////////////////////////////////////////////////
//noinspection NearDuplicate: a run of Appends, which other messages are too.
void CObjectSchema::AppendSizes(CChars* psz)
{
	psz->Append("int [");
	psz->Append(muiIntSize);
	psz->Append("], size [");
	psz->Append(muiSizeSize);
	psz->Append("], pointer [");
	psz->Append(muiPointerSize);
	psz->Append("]");
}


//////////////////////////////////////////////////////////////////////////
//
// This build's sizes, as AppendSizes gives a schema's.
//
//////////////////////////////////////////////////////////////////////////
void CObjectSchema::AppendThisBuildsSizes(CChars* psz)
{
	CObjectSchema	cThisBuild;

	cThisBuild.Init();
	cThisBuild.AppendSizes(psz);
	cThisBuild.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an evolution of the store was started and hasn't finished: no
// program opens it.
//
//////////////////////////////////////////////////////////////////////////
bool CObjectSchema::IsEvolving(void)
{
	return mbEvolving;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CObjectSchema::GetEvolvingFrom(void)
{
	return muiEvolvingFrom;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CObjectSchema::GetEvolvingTo(void)
{
	return muiEvolvingTo;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CObjectSchema::MarkEvolving(uint32 uiFromMajorVersion, uint32 uiToMajorVersion)
{
	mbEvolving = true;
	muiEvolvingFrom = uiFromMajorVersion;
	muiEvolvingTo = uiToMajorVersion;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CObjectSchema::ClearEvolving(void)
{
	mbEvolving = false;
	muiEvolvingFrom = 0;
	muiEvolvingTo = 0;
}


//////////////////////////////////////////////////////////////////////////
//
// The number the store gives the class szClassName, or
// SCHEMA_NO_CLASS_TYPE if it holds no class of that name.
//
//////////////////////////////////////////////////////////////////////////
uint32 CObjectSchema::GetClassType(const char* szClassName)
{
	int32*	piIndex;

	piIndex = mcIndices.Get(szClassName);
	if (piIndex == NULL)
	{
		return SCHEMA_NO_CLASS_TYPE;
	}
	return *mauiClassTypes.Get((size)*piIndex);
}


//////////////////////////////////////////////////////////////////////////
//
// The number for a program's class new to the store, the next one
// taken.
//
//////////////////////////////////////////////////////////////////////////
uint32 CObjectSchema::TakeNextClassType(void)
{
	uint32	uiClassType;

	uiClassType = muiNextClassType;
	muiNextClassType++;
	return uiClassType;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CObjectSchema::GetNextClassType(void)
{
	return muiNextClassType;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
size CObjectSchema::NumClasses(void)
{
	return mapcClasses.NumElements();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CObjectClassDescription* CObjectSchema::GetClass(size uiIndex)
{
	return mapcClasses.SafeGetPtr(uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CObjectClassDescription* CObjectSchema::GetClass(const char* szClassName)
{
	int32*	piIndex;

	piIndex = mcIndices.Get(szClassName);
	if (piIndex == NULL)
	{
		return NULL;
	}
	return mapcClasses.GetPtr((size)*piIndex);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
uint32 CObjectSchema::GetClassTypeAt(size uiIndex)
{
	uint32*	puiClassType;

	puiClassType = mauiClassTypes.SafeGet(uiIndex);
	if (puiClassType == NULL)
	{
		return SCHEMA_NO_CLASS_TYPE;
	}
	return *puiClassType;
}


//////////////////////////////////////////////////////////////////////////
//
// The name of the class the store numbers uiClassType, NULL if it holds
// none of that number.
//
//////////////////////////////////////////////////////////////////////////
const char* CObjectSchema::GetClassName(uint32 uiClassType)
{
	int32*	piIndex;

	piIndex = mcIndicesByType.Get((int)uiClassType);
	if (piIndex == NULL)
	{
		return NULL;
	}
	return mapcClasses.GetPtr((size)*piIndex)->mszName.Text();
}


//////////////////////////////////////////////////////////////////////////
//
// The name a record of the schema has as its class's (BCT_ObjectSchema),
// though no CClass has it.
//
//////////////////////////////////////////////////////////////////////////
const char* CObjectSchema::StaticClassName(void)
{
	return "CObjectSchema";
}


//////////////////////////////////////////////////////////////////////////
//
// Adds the class pcDescription describes under the number uiClassType,
// the schema then owning pcDescription; false, leaving it the caller's,
// if the schema holds the name or the number already, or the number is
// none.  A program's class at or above the next number moves the next
// number past it.
//
//////////////////////////////////////////////////////////////////////////
bool CObjectSchema::AddClass(uint32 uiClassType, CObjectClassDescription* pcDescription)
{
	int32	iIndex;

	if ((uiClassType == SCHEMA_NO_CLASS_TYPE) || (mcIndices.Get(pcDescription->mszName.Text()) != NULL))
	{
		return false;
	}
	if (mcIndicesByType.Get((int)uiClassType) != NULL)
	{
		return false;
	}

	iIndex = (int32)mapcClasses.NumElements();
	mapcClasses.Add(pcDescription);
	mauiClassTypes.Add(&uiClassType);
	mcIndices.Put(pcDescription->mszName.Text(), &iIndex);
	mcIndicesByType.Put((int)uiClassType, &iIndex);
	if (uiClassType >= muiNextClassType)
	{
		muiNextClassType = uiClassType + 1;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// pcObject's class and the classes of the objects embedded in it, each
// one new to the schema added under the number the class has; *pbAdded
// set if one was.  A transient or deprecated class isn't: saving its
// object fails.
//
//////////////////////////////////////////////////////////////////////////
bool CObjectSchema::AddObjectClasses(CBaseObject* pcObject, bool* pbAdded)
{
	CClass*						pcClass;
	CObjectClassDescription*	pcDescription;
	size						i;

	pcClass = pcObject->GetClass();
	if ((pcClass == NULL) || pcClass->IsTransient() || pcClass->IsDeprecated() || (GetClassType(pcClass->GetName()) != SCHEMA_NO_CLASS_TYPE))
	{
		return true;
	}

	pcDescription = NewMalloc<CObjectClassDescription>();
	pcDescription->Init(pcObject);
	if (!AddClass((uint32)pcClass->GetType(), pcDescription))
	{
		SafeKill(pcDescription);
		return gcLogger.Error2(__METHOD__, " Cannot add class [", pcClass->GetName(), "] to the schema under number [", IntToString((int32)pcClass->GetType()), "]: [", GetClassName((uint32)pcClass->GetType()), "] has it.", NULL);
	}
	*pbAdded = true;

	for (i = 0; i < pcObject->NumEmbeddedFields(); i++)
	{
		ReturnOnFalse(AddObjectClasses(pcObject->GetEmbeddedField(i), pbAdded));
	}
	return true;
}

