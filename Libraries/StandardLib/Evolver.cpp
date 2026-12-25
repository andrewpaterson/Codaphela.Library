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
#include "BaseLib/ErrorTypes.h"
#include "BaseLib/Logger.h"
#include "BaseLib/MemoryFile.h"
#include "BaseLib/StringHelper.h"
#include "EmbeddedObjectField.h"
#include "ObjectFileGeneral.h"
#include "ObjectRemapFrom.h"
#include "ObjectWriter.h"
#include "HollowObject.h"
#include "Objects.h"
#include "PointerField.h"
#include "PrimitiveField.h"
#include "UnmanagedField.h"
#include "EvolverFile.h"
#include "Evolver.h"


//The bytes of records an evolution writes before it commits them as a batch, unless SetBatchSize says otherwise.
#define EVOLVER_BATCH_SIZE	((lsize)16 * 1024 * 1024)

//How many objects in memory, or repointed, before RepointToRemoved commits and empties memory.
#define EVOLVER_REPOINT_OBJECTS	1000


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int CompareEvolverInstance(const void* pv1, const void* pv2)
{
	OIndex	oi1;
	OIndex	oi2;

	oi1 = ((SEvolverInstance*)pv1)->oi;
	oi2 = ((SEvolverInstance*)pv2)->oi;
	if (oi1 < oi2)
	{
		return -1;
	}
	return (oi1 > oi2) ? 1 : 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
static int CompareEvolverMerge(const void* pv1, const void* pv2)
{
	OIndex	oi1;
	OIndex	oi2;

	oi1 = ((SEvolverMerge*)pv1)->oiMerged;
	oi2 = ((SEvolverMerge*)pv2)->oiMerged;
	if (oi1 < oi2)
	{
		return -1;
	}
	return (oi1 > oi2) ? 1 : 0;
}


//////////////////////////////////////////////////////////////////////////
//
// An evolver of the store pcObjects reads, of the schema szSchemaName,
// bringing it to major version uiMajorVersion; uiMinorVersion is the
// evolver program's, recorded in the store as a program's is.  Made
// before any object of the store is, so that its renames come before
// any class is registered.
//
//////////////////////////////////////////////////////////////////////////
void CEvolver::Init(CObjects* pcObjects, const char* szSchemaName, uint32 uiMajorVersion, uint32 uiMinorVersion)
{
	Init(pcObjects, NULL, szSchemaName, uiMajorVersion, uiMinorVersion);
}


//////////////////////////////////////////////////////////////////////////
//
// An evolver of the chunk file pcFile, the store of pcObjects (made over
// it as its data connection and sequence).  The run is a store's, but
// held in memory, and the evolved file put in the file's place when it
// ends; a run that stops leaves the file as it was.
//
//////////////////////////////////////////////////////////////////////////
void CEvolver::Init(CObjects* pcObjects, CEvolverFile* pcFile, const char* szSchemaName, uint32 uiMajorVersion, uint32 uiMinorVersion)
{
	mpcObjects = pcObjects;
	mpcFile = pcFile;
	mpcSchema = pcObjects->GetSchema();
	mszSchemaName.Init(szSchemaName);
	muiMajorVersion = uiMajorVersion;
	muiMinorVersion = uiMinorVersion;
	muiOldMajorVersion = 0;
	masRows.Init();
	masRenames.Init();
	masClasses.Init();
	mcClassIndices.Init();
	mapcNow.Init();
	masInstances.Init();
	masMerges.Init();
	mcDependents.Init(pcObjects, pcObjects->mpcDataConnection, &pcObjects->mcMemory);
	muiRuleRow = NO_EVOLVER_ROW;
	mbChecked = false;
	mszFailures.Init();
	mbRenamed = false;
	mbStopped = false;
	muiBatchSize = EVOLVER_BATCH_SIZE;
	muiBatchWritten = 0;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CEvolver::Kill(void)
{
	size			i;
	SEvolverRow*	psRow;
	SEvolverRename*	psRename;

	if (mpcObjects->mpcEvolver == this)
	{
		mpcObjects->mpcEvolver = NULL;
	}
	for (i = 0; i < masRows.NumElements(); i++)
	{
		psRow = masRows.Get(i);
		psRow->szClass.Kill();
	}
	masRows.Kill();
	for (i = 0; i < masRenames.NumElements(); i++)
	{
		psRename = masRenames.Get(i);
		psRename->szClass.Kill();
		psRename->szOld.Kill();
		psRename->szNew.Kill();
	}
	masRenames.Kill();
	masClasses.Kill();
	mcClassIndices.Kill();
	FreeClassDescriptions(&mapcNow);
	mapcNow.Kill();
	masInstances.Kill();
	masMerges.Kill();
	mcDependents.Kill();
	mszFailures.Kill();
	mszSchemaName.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// The class szOldName in the store is szNewName in the program: renamed
// everywhere the store's schema names it, before anything is compared.
// It keeps its number, so no record of it is rewritten for the rename.
//
//////////////////////////////////////////////////////////////////////////
void CEvolver::AddRename(const char* szOldName, const char* szNewName)
{
	SEvolverRename*	psRename;

	psRename = masRenames.Add();
	psRename->szClass.Init();
	psRename->szOld.Init(szOldName);
	psRename->szNew.Init(szNewName);
}


//////////////////////////////////////////////////////////////////////////
//
// The field szNewField that szClass declares was szOldField: the evolver
// copies it across as a field of the same name, if its type is the same.
// With the empty rule (EvolveEmpty), the stock rule of renamed fields.
//
//////////////////////////////////////////////////////////////////////////
void CEvolver::AddFieldRename(const char* szClass, const char* szOldField, const char* szNewField)
{
	SEvolverRename*	psRename;

	psRename = masRenames.Add();
	psRename->szClass.Init(szClass);
	psRename->szOld.Init(szOldField);
	psRename->szNew.Init(szNewField);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SEvolverRow* CEvolver::AddRow(EEvolverRowKind eKind, const char* szClass)
{
	SEvolverRow*	psRow;

	psRow = masRows.Add();
	psRow->eKind = eKind;
	psRow->szClass.Init(szClass);
	psRow->fFieldChange = NULL;
	psRow->fInstanceChange = NULL;
	psRow->fDatabaseChange = NULL;
	psRow->bEmbeddedMoved = false;
	return psRow;
}


//////////////////////////////////////////////////////////////////////////
//
// The FieldChange rule of szClass, which serves the classes derived from
// it whose own fields didn't change.  bEmbeddedMoved lets the class's
// embedded objects change place, its rules repointing what pointed into
// them.
//
//////////////////////////////////////////////////////////////////////////
void CEvolver::AddFieldChange(const char* szClass, EvolverFieldChange fRule, bool bEmbeddedMoved)
{
	SEvolverRow*	psRow;

	psRow = AddRow(ERK_FieldChange, szClass);
	psRow->fFieldChange = fRule;
	psRow->bEmbeddedMoved = bEmbeddedMoved;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CEvolver::AddInstanceChange(const char* szClass, EvolverInstanceChange fRule)
{
	SEvolverRow*	psRow;

	psRow = AddRow(ERK_InstanceChange, szClass);
	psRow->fInstanceChange = fRule;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CEvolver::AddDatabaseChangeBefore(EvolverDatabaseChange fRule)
{
	SEvolverRow*	psRow;

	psRow = AddRow(ERK_DatabaseBefore, "");
	psRow->fDatabaseChange = fRule;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CEvolver::AddDatabaseChangeAfter(EvolverDatabaseChange fRule)
{
	SEvolverRow*	psRow;

	psRow = AddRow(ERK_DatabaseAfter, "");
	psRow->fDatabaseChange = fRule;
}


//////////////////////////////////////////////////////////////////////////
//
// The stock rule for szClass, made transient: in its turn its records
// are deleted with no object loaded, the pointers to them become NULL,
// and its entry leaves the schema.
//
//////////////////////////////////////////////////////////////////////////
void CEvolver::AddDropTransient(const char* szClass)
{
	AddRow(ERK_DropTransient, szClass);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CEvolver::SetBatchSize(lsize uiBatchSize)
{
	muiBatchSize = uiBatchSize;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CObjects* CEvolver::GetObjects(void)
{
	return mpcObjects;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CInternalObjectDeserialiser* CEvolver::GetDependents(void)
{
	return &mcDependents;
}


//////////////////////////////////////////////////////////////////////////
//
// The object an old pointer identifies, or the one embedded in it that
// it points to: the object in memory, or a hollow standing for it.  NULL
// if the run deleted it and it lives on in none.
//
//////////////////////////////////////////////////////////////////////////
CEmbeddedObject* CEvolver::Resolve(CPointerHeader* pcHeader)
{
	CBaseObject*	pcObject;

	pcObject = mpcObjects->GetFromMemory(pcHeader->moi);
	if ((pcObject == NULL) && pcHeader->IsNamed())
	{
		pcObject = mpcObjects->GetFromMemory(pcHeader->GetName());
	}
	if (pcObject == NULL)
	{
		if (mcDependents.IsMissing(pcHeader))
		{
			return NULL;
		}
		pcObject = mpcObjects->AllocateInternalHollow(pcHeader->IsNamed() ? pcHeader->GetName() : "", pcHeader->moi, pcHeader->muiNumEmbedded);
		if (pcObject == NULL)
		{
			return NULL;
		}
	}
	return pcObject->GetEmbeddedObject(pcHeader->muiEmbeddedIndex);
}


//////////////////////////////////////////////////////////////////////////
//
// What fails is added to *pszFailures, each after the last.
//
//////////////////////////////////////////////////////////////////////////
void CEvolver::AppendFailure(CChars* pszFailures, const char* szFirst, const char* szName, const char* szLast)
{
	if (!pszFailures->Empty())
	{
		pszFailures->Append("; ");
	}
	pszFailures->Append(szFirst);
	if (szName != NULL)
	{
		pszFailures->Append(szName);
		pszFailures->Append(szLast);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Everything that can be known before anything is written: the store's
// schema renamed by the table, whose store it is, its major version and
// mark, its classes against the program's and the table's rows, then
// each instance of a changed class, or of a class a row names, listed.
// What is wrong is added to *pszFailures, all of it, and the store is
// left untouched: nothing has been written to it when this returns.
//
//////////////////////////////////////////////////////////////////////////
bool CEvolver::Check(CChars* pszFailures)
{
	if (!mbChecked)
	{
		CheckStore(&mszFailures);
		mbChecked = true;
	}
	if (!mszFailures.Empty())
	{
		AppendFailure(pszFailures, mszFailures.Text());
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Check's work, done once.
//
//////////////////////////////////////////////////////////////////////////
void CEvolver::CheckStore(CChars* pszFailures)
{
	if (!mpcObjects->mbSchemaStored || mpcObjects->mbSchemaUnreadable)
	{
		AppendFailure(pszFailures, mpcObjects->mbSchemaUnreadable ? "its schema can't be read" : "it holds no schema");
		return;
	}
	if (mpcObjects->mpcDataConnection->NumLayers() > 1)
	{
		CheckLayers(pszFailures);
		if (!pszFailures->Empty())
		{
			return;
		}
	}

	ApplyRenames();
	CheckIdentity(pszFailures);
	if (!mpcSchema->HasSizesOnDisk() || mpcSchema->IsEvolving())
	{
		return;
	}
	if (!DescribeClasses(pszFailures))
	{
		return;
	}
	if (!ListInstances(pszFailures))
	{
		return;
	}
	CheckClasses(pszFailures);
	CheckInstanceRowOrder(pszFailures);
	if (!pszFailures->Empty())
	{
		return;
	}
	KeepListedInstances();
}


//////////////////////////////////////////////////////////////////////////
//
// A layered stack is evolved a layer at a time, the bottom first: only
// its top layer's records are, the layers under it already evolved and
// read only.  The top must hold its own schema, which its records were
// written with, and each layer under it a schema of this evolver's name
// and major version.
//
//////////////////////////////////////////////////////////////////////////
void CEvolver::CheckLayers(CChars* pszFailures)
{
	size			i;
	CObjectSchema*	pcLayerSchema;
	CChars			sz;

	if (mpcObjects->mpcDataConnection->LayerOf(SCHEMA_O_INDEX) != 0)
	{
		AppendFailure(pszFailures, "its top layer holds no schema of its own, so its records can't be read as they were written");
		return;
	}
	for (i = 0; i < mpcObjects->mapcLayerSchemas.NumElements(); i++)
	{
		pcLayerSchema = mpcObjects->mapcLayerSchemas.GetPtr(i);
		sz.Init("layer [");
		sz.Append(SizeToString(i + 1));
		if (pcLayerSchema == NULL)
		{
			sz.Append("] under its top holds no schema");
			AppendFailure(pszFailures, sz.Text());
		}
		else if (!mszSchemaName.Equals(pcLayerSchema->GetName()) || (pcLayerSchema->GetMajorVersion() != muiMajorVersion) || pcLayerSchema->IsEvolving())
		{
			sz.Append("] under its top is of schema [");
			sz.Append(pcLayerSchema->GetName());
			sz.Append("] at major version [");
			sz.Append(pcLayerSchema->GetMajorVersion());
			sz.Append(pcLayerSchema->IsEvolving() ? "], being evolved" : "]");
			sz.Append(": a stack's layers are evolved the bottom first, each with the layers under it at [");
			sz.Append(muiMajorVersion);
			sz.Append("]");
			AppendFailure(pszFailures, sz.Text());
		}
		sz.Kill();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The table's class renames, each applied to every name in the store's
// schema, once.
//
//////////////////////////////////////////////////////////////////////////
void CEvolver::ApplyRenames(void)
{
	size			i;
	SEvolverRename*	psRename;

	if (mbRenamed)
	{
		return;
	}
	for (i = 0; i < masRenames.NumElements(); i++)
	{
		psRename = masRenames.Get(i);
		if (psRename->szClass.Empty())
		{
			mpcSchema->RenameClass(psRename->szOld.Text(), psRename->szNew.Text());
		}
	}
	mbRenamed = true;
}


//////////////////////////////////////////////////////////////////////////
//
// Whose store it is, the build that wrote it, its major version (the one
// before this evolver's) and whether an evolution of it started and
// didn't finish.
//
//////////////////////////////////////////////////////////////////////////
void CEvolver::CheckIdentity(CChars* pszFailures)
{
	CChars	sz;

	sz.Init();
	muiOldMajorVersion = mpcSchema->GetMajorVersion();
	if (mpcSchema->IsEvolving())
	{
		sz.Append("an evolution of it from major version [");
		sz.Append(mpcSchema->GetEvolvingFrom());
		sz.Append("] to [");
		sz.Append(mpcSchema->GetEvolvingTo());
		sz.Append("] was started and didn't finish: the backup taken before it is restored");
		AppendFailure(pszFailures, sz.Text());
		sz.Clear();
	}
	if (!mszSchemaName.Equals(mpcSchema->GetName()))
	{
		sz.Append("it is of schema [");
		sz.Append(mpcSchema->GetName());
		sz.Append("], and this evolver's is [");
		sz.Append(mszSchemaName);
		sz.Append("]");
		AppendFailure(pszFailures, sz.Text());
		sz.Clear();
	}
	if (!mpcSchema->HasSizesOnDisk())
	{
		sz.Append("it was written with sizes ");
		mpcSchema->AppendSizes(&sz);
		sz.Append(", before every build wrote ");
		CObjectSchema::AppendSizesOnDisk(&sz);
		AppendFailure(pszFailures, sz.Text());
		sz.Clear();
	}
	if (muiOldMajorVersion + 1 != muiMajorVersion)
	{
		sz.Append("its classes are at major version [");
		sz.Append(muiOldMajorVersion);
		if (muiOldMajorVersion >= muiMajorVersion)
		{
			sz.Append("], and this evolver brings a store from [");
			sz.Append(muiMajorVersion - 1);
			sz.Append("] to [");
			sz.Append(muiMajorVersion);
			sz.Append("]");
		}
		else
		{
			sz.Append("]: the evolver of major version [");
			sz.Append(muiOldMajorVersion + 1);
			sz.Append("] is run first, built from the code of that version");
		}
		AppendFailure(pszFailures, sz.Text());
	}
	sz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Each class of the store's schema as it is now, described from an
// object of it made as a load would make one, with the classes embedded
// in it; and the evolver's record of each class.  False if an object of
// a class can't be made.
//
//////////////////////////////////////////////////////////////////////////
bool CEvolver::DescribeClasses(CChars* pszFailures)
{
	size						i;
	size						uiIndex;
	CObjectClassDescription*	pcOld;
	CBaseObject*				pcObject;
	SEvolverClass*				psClass;
	bool						bFailed;

	bFailed = false;
	for (i = 0; i < mpcSchema->NumClasses(); i++)
	{
		pcOld = mpcSchema->GetClass(i);
		if ((GetNow(pcOld->mszName.Text()) == NULL) && mpcObjects->GetConstructors()->Contains(pcOld->mszName.Text()))
		{
			pcObject = mpcObjects->AllocateUninitialisedByClassName(pcOld->mszName.Text(), "", INVALID_O_INDEX);
			if (pcObject == NULL)
			{
				AppendFailure(pszFailures, "an object of class [", pcOld->mszName.Text(), "] can't be made");
				bFailed = true;
				continue;
			}
			DescribeObject(pcObject);
			pcObject->Deallocate();
			mpcObjects->mpcUnknownsAllocatingFrom->RemoveInKill(pcObject);
		}
	}

	for (i = 0; i < mpcSchema->NumClasses(); i++)
	{
		pcOld = mpcSchema->GetClass(i);
		uiIndex = masClasses.NumElements();
		psClass = masClasses.Add();
		psClass->pcOld = pcOld;
		psClass->pcNow = GetNow(pcOld->mszName.Text());
		psClass->bChanged = false;
		psClass->bSameLayout = true;
		psClass->bListed = false;
		psClass->uiRow = NO_EVOLVER_ROW;
		psClass->uiRecords = 0;
		psClass->eState = ECS_Unchanged;
		mcClassIndices.Put(pcOld->mszName.Text(), &uiIndex);
	}
	return !bFailed;
}


//////////////////////////////////////////////////////////////////////////
//
// pcObject's class and those of the objects embedded in it, as they are
// now, each described once.
//
//////////////////////////////////////////////////////////////////////////
void CEvolver::DescribeObject(CBaseObject* pcObject)
{
	CObjectClassDescription*	pcNow;
	size						i;

	if (GetNow(pcObject->ClassName()) == NULL)
	{
		pcNow = NewMalloc<CObjectClassDescription>();
		pcNow->Init(pcObject);
		mapcNow.Add(pcNow);
	}
	for (i = 0; i < pcObject->NumEmbeddedFields(); i++)
	{
		DescribeObject(pcObject->GetEmbeddedField(i));
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CObjectClassDescription* CEvolver::GetNow(const char* szClassName)
{
	size						i;
	CObjectClassDescription*	pcNow;

	for (i = 0; i < mapcNow.NumElements(); i++)
	{
		pcNow = mapcNow.GetPtr(i);
		if ((pcNow != NULL) && pcNow->mszName.Equals(szClassName))
		{
			return pcNow;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The index of the store's class szClassName in masClasses,
// NO_EVOLVER_ROW if the store hasn't it.
//
//////////////////////////////////////////////////////////////////////////
size CEvolver::GetClassIndex(const char* szClassName)
{
	size*	puiIndex;

	//noinspection RepeatedExpression: a map's look-up with this class's own default; the others are other maps'.
	puiIndex = mcClassIndices.Get(szClassName);
	return (puiIndex != NULL) ? *puiIndex : NO_EVOLVER_ROW;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
SEvolverClass* CEvolver::GetClass(const char* szClassName)
{
	size	uiIndex;

	uiIndex = GetClassIndex(szClassName);
	return (uiIndex != NO_EVOLVER_ROW) ? masClasses.Get(uiIndex) : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The first row of the kind for the class, NO_EVOLVER_ROW if none.
//
//////////////////////////////////////////////////////////////////////////
size CEvolver::FindRow(EEvolverRowKind eKind, const char* szClass)
{
	size			i;
	SEvolverRow*	psRow;

	for (i = 0; i < masRows.NumElements(); i++)
	{
		psRow = masRows.Get(i);
		if ((psRow->eKind == eKind) && psRow->szClass.Equals(szClass))
		{
			return i;
		}
	}
	return NO_EVOLVER_ROW;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CEvolver::IsNamedByRow(const char* szClass)
{
	size	i;

	for (i = 0; i < masRows.NumElements(); i++)
	{
		if (masRows.Get(i)->szClass.Equals(szClass))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The shape of the class's embedded objects at every depth, which
// gives each its position (CBaseObject::GetEmbeddedIndex): by the old
// schema's descriptions, or as the classes are now.
//
//////////////////////////////////////////////////////////////////////////
void CEvolver::AppendLayout(CObjectSchema* pcSchema, CObjectClassDescription* pcDescription, bool bOld, CChars* psz)
{
	size						i;
	CObjectClassDescription*	pcEmbedded;
	const char*					szEmbedded;

	psz->Append('(');
	for (i = 0; i < pcDescription->macEmbedded.NumElements(); i++)
	{
		szEmbedded = pcDescription->macEmbedded.Get(i)->szClass.Text();
		pcEmbedded = bOld ? pcSchema->GetClass(szEmbedded) : GetNow(szEmbedded);
		if (pcEmbedded != NULL)
		{
			AppendLayout(pcSchema, pcEmbedded, bOld, psz);
		}
		else
		{
			psz->Append("?");
		}
	}
	psz->Append(')');
}


//////////////////////////////////////////////////////////////////////////
//
// Each class of the store against the program's and the table: which
// are changed, the row that serves each, and what can't be evolved.
//
//////////////////////////////////////////////////////////////////////////
void CEvolver::CheckClasses(CChars* pszFailures)
{
	size			i;
	size			j;
	size			uiRow;
	size			uiBase;
	SEvolverClass*	psClass;
	SEvolverClass*	psEmbedded;
	SEvolverRow*	psRow;
	CClass*			pcClass;
	CChars			szDifference;
	CChars			szOld;
	CChars			szNow;
	const char*		szName;
	bool			bMore;

	//The classes the program hasn't, and those whose description changed.
	for (i = 0; i < masClasses.NumElements(); i++)
	{
		psClass = masClasses.Get(i);
		szName = psClass->pcOld->mszName.Text();
		if (psClass->pcNow == NULL)
		{
			AppendFailure(pszFailures, "it holds class [", szName, "], which this program hasn't");
			continue;
		}
		szDifference.Init();
		psClass->bChanged = psClass->pcOld->Differs(psClass->pcNow, &szDifference);
		szDifference.Kill();
		if ((FindRow(ERK_FieldChange, szName) != NO_EVOLVER_ROW) || (FindRow(ERK_DropTransient, szName) != NO_EVOLVER_ROW))
		{
			//A class with a FieldChange rule of its own whose description didn't change has changed in meaning.
			psClass->bChanged = true;
		}
	}

	//A class that embeds a changed class, at any depth, is changed too.
	do
	{
		bMore = false;
		for (i = 0; i < masClasses.NumElements(); i++)
		{
			psClass = masClasses.Get(i);
			if (psClass->bChanged || (psClass->pcNow == NULL))
			{
				continue;
			}
			for (j = 0; j < psClass->pcNow->macEmbedded.NumElements(); j++)
			{
				psEmbedded = GetClass(psClass->pcNow->macEmbedded.Get(j)->szClass.Text());
				if ((psEmbedded != NULL) && psEmbedded->bChanged)
				{
					psClass->bChanged = true;
					bMore = true;
					break;
				}
			}
		}
	}
	while (bMore);

	//The row serving each changed class, deprecated and transient classes, and embedded objects that changed place.
	for (i = 0; i < masClasses.NumElements(); i++)
	{
		psClass = masClasses.Get(i);
		if (psClass->pcNow == NULL)
		{
			continue;
		}
		szName = psClass->pcNow->mszName.Text();
		pcClass = mpcObjects->GetClasses()->Get(szName);
		uiRow = FindRow(ERK_DropTransient, szName);
		if ((pcClass != NULL) && pcClass->IsTransient())
		{
			if ((uiRow == NO_EVOLVER_ROW) && (psClass->uiRecords > 0))
			{
				AppendFailure(pszFailures, "class [", szName, "] is transient now: its row is the stock rule that drops its records (AddDropTransient)");
				continue;
			}
		}
		else if (uiRow != NO_EVOLVER_ROW)
		{
			AppendFailure(pszFailures, "class [", szName, "] has the stock rule that drops a transient class's records, and isn't transient");
			continue;
		}
		if (uiRow == NO_EVOLVER_ROW)
		{
			uiRow = FindRow(ERK_FieldChange, szName);
		}

		if (psClass->bChanged && (uiRow == NO_EVOLVER_ROW))
		{
			for (j = 0; j < psClass->pcNow->maszBases.NumElements(); j++)
			{
				uiBase = FindRow(ERK_FieldChange, psClass->pcNow->maszBases.Get(j)->Text());
				if (uiBase != NO_EVOLVER_ROW)
				{
					if (psClass->pcNow->OwnFieldsDiffer(psClass->pcOld))
					{
						AppendFailure(pszFailures, "class [", szName, "]'s own fields changed and it has no rule of its own: its base's rule serves only the classes derived from it whose own fields didn't");
					}
					uiRow = uiBase;
					break;
				}
			}
			if ((uiRow == NO_EVOLVER_ROW) && (psClass->uiRecords > 0))
			{
				//A class only ever embedded is evolved by the rules of the classes that embed it, changed with it.
				AppendFailure(pszFailures, "class [", szName, "] changed and has no rule");
			}
		}
		psClass->uiRow = psClass->bChanged ? uiRow : NO_EVOLVER_ROW;

		if ((pcClass != NULL) && pcClass->IsDeprecated() && !IsNamedByRow(szName) && !HasInstanceRow(psClass) && (psClass->uiRecords > 0))
		{
			AppendFailure(pszFailures, "class [", szName, "] is deprecated and has no row: a rule deals with its instances before its entry leaves the schema");
		}

		if (psClass->bChanged && (psClass->uiRecords > 0))
		{
			szOld.Init();
			szNow.Init();
			AppendLayout(mpcSchema, psClass->pcOld, true, &szOld);
			AppendLayout(mpcSchema, psClass->pcNow, false, &szNow);
			psClass->bSameLayout = szOld.Equals(szNow);
			szOld.Kill();
			szNow.Kill();
			psRow = (psClass->uiRow != NO_EVOLVER_ROW) ? masRows.Get(psClass->uiRow) : NULL;
			if (!psClass->bSameLayout && (psRow != NULL))
			{
				if (psRow->eKind == ERK_DropTransient)
				{
					AppendFailure(pszFailures, "class [", szName, "]'s embedded objects aren't where they were, so the records of it can't be dropped by their holders");
				}
				else if (!psRow->bEmbeddedMoved)
				{
					AppendFailure(pszFailures, "class [", szName, "]'s embedded objects aren't where they were, and its row doesn't say its rules repoint what pointed into them");
				}
			}
		}
		psClass->bListed = psClass->bChanged || IsNamedByRow(szName) || HasInstanceRow(psClass);
		psClass->eState = psClass->bChanged ? ECS_Pending : ECS_Unchanged;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Every record of the store (of a stack's top layer), by the class
// number its header holds, and how many of each class: a pass over the
// store.  False if a record can't be read.
//
//////////////////////////////////////////////////////////////////////////
bool CEvolver::ListInstances(CChars* pszFailures)
{
	CDataConnection*		pcConnection;
	SIndexTreeFileIterator	sIter;
	OIndex					oi;
	CRecordMemory			cRecord;
	void*					pvRecord;
	lsize					uiSize;
	CMemoryFile				cFile;
	CObjectReader			cReader;
	CObjectHeader			cHeader;
	lsize					uiLength;
	int32					iMagic;
	size					uiClass;
	SEvolverInstance		sInstance;
	bool					bRead;

	pcConnection = mpcObjects->mpcDataConnection;
	oi = pcConnection->StartIndexIteration(&sIter, NULL, NULL, 0);
	while (oi != INVALID_O_INDEX)
	{
		//A stack's top layer's records only: those under it are evolved already.
		if ((oi < FIRST_RESERVED_O_INDEX) && (pcConnection->LayerOf(oi) == 0))
		{
			pvRecord = CInternalObjectDeserialiser::GetRecord(pcConnection, oi, &cRecord, &uiSize);
			if (pvRecord == NULL)
			{
				AppendFailure(pszFailures, "record [", IndexToString(oi), "] can't be read");
				return false;
			}
			//noinspection RepeatedExpression: a memory file opened over a record, two calls; a helper would only rename them.
			cFile.Init(pvRecord, uiSize);
			cFile.Open(EFM_Read);
			cReader.Init(&cFile, NULL);
			cReader.SetSchema(mpcSchema);
			bRead = cReader.ReadSize(&uiLength) && cReader.ReadInt32(&iMagic) && (iMagic == OBJECT_DATA) && cReader.ReadObjectHeader(&cHeader);
			uiClass = bRead ? GetClassIndex(cHeader.mszClassName.Text()) : NO_EVOLVER_ROW;
			if (bRead)
			{
				cHeader.Kill();
			}
			cFile.Close();
			cReader.Kill();
			cFile.Kill();
			cRecord.Kill();
			if (uiClass == NO_EVOLVER_ROW)
			{
				AppendFailure(pszFailures, "record [", IndexToString(oi), "] doesn't start as an object of a class the store's schema holds");
				return false;
			}
			masClasses.Get(uiClass)->uiRecords++;
			sInstance.oi = oi;
			sInstance.uiClass = uiClass;
			sInstance.bDone = false;
			masInstances.InsertIntoSorted(CompareEvolverInstance, &sInstance, true);
		}
		oi = pcConnection->IndexIterate(&sIter, NULL, NULL, 0);
	}
	if (pcConnection->HasIterationFailed())
	{
		AppendFailure(pszFailures, "the store's records can't all be listed");
		return false;
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Only the instances of classes changed or named by a row kept, once
// the classes are checked.
//
//////////////////////////////////////////////////////////////////////////
void CEvolver::KeepListedInstances(void)
{
	size				i;
	size				uiKept;
	SEvolverInstance*	psInstance;

	uiKept = 0;
	for (i = 0; i < masInstances.NumElements(); i++)
	{
		psInstance = masInstances.Get(i);
		if (masClasses.Get(psInstance->uiClass)->bListed)
		{
			if (uiKept != i)
			{
				*masInstances.Get(uiKept) = *psInstance;
			}
			uiKept++;
		}
	}
	masInstances.SetUsedElements(uiKept);
}


//////////////////////////////////////////////////////////////////////////
//
// The instance listed as oi, NULL if it isn't listed.
//
//////////////////////////////////////////////////////////////////////////
SEvolverInstance* CEvolver::FindInstance(OIndex oi)
{
	SEvolverInstance	sKey;
	size				uiIndex;

	sKey.oi = oi;
	if (!masInstances.FindInSorted(&sKey, CompareEvolverInstance, &uiIndex))
	{
		return NULL;
	}
	return masInstances.Get(uiIndex);
}


//////////////////////////////////////////////////////////////////////////
//
// How many instances of the class were listed, for tests and messages.
//
//////////////////////////////////////////////////////////////////////////
size CEvolver::NumInstances(const char* szClassName)
{
	size	uiClass;
	size	i;
	size	uiCount;

	uiClass = GetClassIndex(szClassName);
	uiCount = 0;
	for (i = 0; i < masInstances.NumElements(); i++)
	{
		if (masInstances.Get(i)->uiClass == uiClass)
		{
			uiCount++;
		}
	}
	return uiCount;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the record of oi may be read into an object now: not if it is
// of a changed class whose rule's turn hasn't come, nor an instance not
// yet done of the class whose turn it is.  Such a read stops the run,
// naming the rule, the object and its class.  Called by the store's
// object system where a record is read (CInternalObjectDeserialiser).
//
//////////////////////////////////////////////////////////////////////////
bool CEvolver::AllowsRead(OIndex oi)
{
	SEvolverInstance*	psInstance;
	SEvolverClass*		psClass;
	SEvolverRow*		psRow;
	CChars				sz;

	psInstance = FindInstance(oi);
	if (psInstance == NULL)
	{
		return true;
	}
	psClass = masClasses.Get(psInstance->uiClass);
	if ((psClass->eState != ECS_Pending) && ((psClass->eState != ECS_UnderWay) || psInstance->bDone))
	{
		return true;
	}

	sz.Init();
	if (muiRuleRow != NO_EVOLVER_ROW)
	{
		psRow = masRows.Get(muiRuleRow);
		sz.Append("the ");
		switch (psRow->eKind)
		{
		case ERK_FieldChange:
			sz.Append("FieldChange");
			break;
		case ERK_InstanceChange:
			sz.Append("InstanceChange");
			break;
		case ERK_DatabaseBefore:
		case ERK_DatabaseAfter:
			sz.Append("DatabaseChange");
			break;
		case ERK_DropTransient:
			sz.Append("drop");
			break;
		}
		sz.Append(" rule");
		if (!psRow->szClass.Empty())
		{
			sz.Append(" of class [");
			sz.Append(psRow->szClass);
			sz.Append("]");
		}
		sz.Append(" (row [");
		sz.Append(muiRuleRow);
		sz.Append("])");
	}
	else
	{
		sz.Append("the evolver");
	}
	sz.Append(" read object [");
	sz.Append(IndexToString(oi));
	sz.Append("] of class [");
	sz.Append(psClass->pcOld->mszName);
	if (psClass->eState == ECS_Pending)
	{
		sz.Append("], whose rule's turn hasn't come: the rows are in the wrong order");
	}
	else
	{
		sz.Append("], an instance its class's rule hasn't reached yet");
	}
	Stop(sz.Text());
	sz.Kill();
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CEvolver::IsStopped(void)
{
	return mbStopped;
}


//////////////////////////////////////////////////////////////////////////
//
// The run stops: why is logged, and the store is left marked as being
// evolved, which every program and evolver refuses.
//
//////////////////////////////////////////////////////////////////////////
bool CEvolver::Stop(const char* szWhy)
{
	if (!mbStopped)
	{
		if (mpcFile != NULL)
		{
			gcLogger.Error2(__METHOD__, " The evolution stops: ", szWhy, ".  The file is left as it was.", NULL);
		}
		else
		{
			gcLogger.Error2(__METHOD__, " The evolution stops: ", szWhy, ".  The store is left marked as being evolved: its backup is restored.", NULL);
		}
	}
	mbStopped = true;
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The store evolved: checked (Check), the first batch marking it as
// being evolved, then the DatabaseChange rules before, each FieldChange
// row's turn, the InstanceChange rules, the DatabaseChange rules after,
// and the last batch, which writes the new schema and takes the mark
// off.  False if it can't be evolved (logged, the store untouched) or the
// run stops (logged, the store marked and refused from then).
//
//////////////////////////////////////////////////////////////////////////
bool CEvolver::Evolve(void)
{
	CChars	szFailures;
	bool	bResult;

	szFailures.Init();
	if (!Check(&szFailures))
	{
		gcLogger.Error2(__METHOD__, " The store can't be evolved: ", szFailures.Text(), ".", NULL);
		szFailures.Kill();
		mpcObjects->meSchemaCheck = SC_Refused;
		return false;
	}
	szFailures.Kill();

	bResult = BeginRun();
	bResult = bResult && RunDatabaseChanges(ERK_DatabaseBefore);
	bResult = bResult && RunFieldChanges();
	bResult = bResult && RunInstanceChanges();
	bResult = bResult && RepointToRemoved();
	bResult = bResult && RunDatabaseChanges(ERK_DatabaseAfter);
	bResult = bResult && ((FindRow(ERK_DatabaseAfter, "") == NO_EVOLVER_ROW) || RepointToRemoved());
	bResult = bResult && EndRun();
	mpcObjects->mpcEvolver = NULL;
	bResult = bResult && ((mpcFile == NULL) || mpcFile->Write(mpcSchema));
	if (!bResult)
	{
		Stop((mpcFile != NULL) ? "the evolved file couldn't be written" : "a batch couldn't be written");
		mpcObjects->meSchemaCheck = SC_Refused;
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The first batch: the schema, renamed, marked as being evolved and
// committed before anything else is written.  A stack's run first knows
// the merges of the layers under it.
//
//////////////////////////////////////////////////////////////////////////
bool CEvolver::BeginRun(void)
{
	ReturnOnFalse(ReadLayerMerges());
	mpcObjects->mpcEvolver = this;
	mpcObjects->meSchemaCheck = SC_Passed;
	mpcSchema->MarkEvolving(muiOldMajorVersion, muiMajorVersion);
	ReturnOnFalse(mpcObjects->WriteSchema());
	return Commit();
}


//////////////////////////////////////////////////////////////////////////
//
// What the run has changed written to the store and committed, the
// objects in memory first: a batch.  How durable it is is the store's: a
// Codabase's direct session commits durably and goes on, as a stack's
// writable layer does; a file is written whole after the run.
//
//////////////////////////////////////////////////////////////////////////
bool CEvolver::Commit(void)
{
	muiBatchWritten = 0;
	return mpcObjects->CommitSoFar();
}


//////////////////////////////////////////////////////////////////////////
//
// The DatabaseChange rules of the kind, in the table's order.
//
//////////////////////////////////////////////////////////////////////////
bool CEvolver::RunDatabaseChanges(EEvolverRowKind eKind)
{
	size			i;
	SEvolverRow*	psRow;
	bool			bResult;

	for (i = 0; i < masRows.NumElements(); i++)
	{
		psRow = masRows.Get(i);
		if (psRow->eKind == eKind)
		{
			muiRuleRow = i;
			bResult = psRow->fDatabaseChange(this);
			muiRuleRow = NO_EVOLVER_ROW;
			if (mbStopped)
			{
				return false;
			}
			if (!bResult)
			{
				CChars	sz;

				sz.Init("the DatabaseChange rule of row [");
				sz.Append(i);
				sz.Append("] failed");
				Stop(sz.Text());
				sz.Kill();
				return false;
			}
		}
	}
	return Commit();
}


//////////////////////////////////////////////////////////////////////////
//
// Each FieldChange and drop row's turn, in the table's order.
//
//////////////////////////////////////////////////////////////////////////
bool CEvolver::RunFieldChanges(void)
{
	size			i;
	SEvolverRow*	psRow;

	for (i = 0; i < masRows.NumElements(); i++)
	{
		psRow = masRows.Get(i);
		if ((psRow->eKind == ERK_FieldChange) || (psRow->eKind == ERK_DropTransient))
		{
			ReturnOnFalse(RunFieldChangeRow(i));
		}
	}
	return Commit();
}


//////////////////////////////////////////////////////////////////////////
//
// The turn of row uiRow: each instance, in index order, of each class it
// serves (its own, and those derived from it it serves).  A row whose
// class the store never held serves nothing.
//
//////////////////////////////////////////////////////////////////////////
bool CEvolver::RunFieldChangeRow(size uiRow)
{
	size				i;
	SEvolverRow*		psRow;
	SEvolverClass*		psClass;
	SEvolverInstance*	psInstance;
	bool				bResult;

	psRow = masRows.Get(uiRow);
	for (i = 0; i < masClasses.NumElements(); i++)
	{
		psClass = masClasses.Get(i);
		if (psClass->uiRow == uiRow)
		{
			psClass->eState = ECS_UnderWay;
		}
	}

	bResult = true;
	for (i = 0; bResult && (i < masInstances.NumElements()); i++)
	{
		psInstance = masInstances.Get(i);
		psClass = masClasses.Get(psInstance->uiClass);
		if ((psClass->uiRow == uiRow) && !psInstance->bDone)
		{
			if (psRow->eKind == ERK_DropTransient)
			{
				bResult = DropInstance(psInstance);
			}
			else
			{
				bResult = EvolveInstance(psInstance, uiRow);
			}
		}
	}

	for (i = 0; i < masClasses.NumElements(); i++)
	{
		psClass = masClasses.Get(i);
		if (psClass->uiRow == uiRow)
		{
			psClass->eState = ECS_Evolved;
		}
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// One instance's FieldChange: its old record read into a map, an object
// of its class as it is now made at its index (in a hollow's place if
// one stands for it), the fields of the same name, declaring class and
// type copied across, the row's rule run, and the object written as the
// record, with the holders the old record listed.
//
//////////////////////////////////////////////////////////////////////////
bool CEvolver::EvolveInstance(SEvolverInstance* psInstance, size uiRow)
{
	SEvolverRow*		psRow;
	SEvolverClass*		psClass;
	CRecordMemory		cRecord;
	void*				pvRecord;
	lsize				uiSize;
	CEvolverFields		cOld;
	CBaseObject*		pcObject;
	CPointer			pObject;
	OIndex				oi;
	bool				bResult;
	CChars				sz;

	oi = psInstance->oi;
	psRow = masRows.Get(uiRow);
	psClass = masClasses.Get(psInstance->uiClass);
	pvRecord = CInternalObjectDeserialiser::GetRecord(mpcObjects->mpcDataConnection, oi, &cRecord, &uiSize);
	if (pvRecord == NULL)
	{
		sz.Init("record [");
		sz.Append(IndexToString(oi));
		sz.Append("] can't be read");
		Stop(sz.Text());
		sz.Kill();
		return false;
	}
	bResult = cOld.Init(this, mpcSchema, pvRecord, uiSize);
	cRecord.Kill();
	if (!bResult)
	{
		cOld.Kill();
		return Stop("a record doesn't read by the store's schema");
	}

	pcObject = mpcObjects->AllocateForInternalDeserialisation(psClass->pcNow->mszName.Text(), cOld.GetName(), oi);
	if (pcObject == NULL)
	{
		cOld.Kill();
		return Stop("an object of a changed class can't be made");
	}
	pObject = pcObject;

	bResult = CopyFields(&cOld, pcObject, psClass->pcNow->mszName.Text());
	muiRuleRow = uiRow;
	bResult = bResult && psRow->fFieldChange(&cOld, pcObject, this);
	muiRuleRow = NO_EVOLVER_ROW;
	if (!mbStopped && (!bResult || cOld.IsBlockLeft()))
	{
		sz.Init("the FieldChange rule of class [");
		sz.Append(psRow->szClass);
		sz.Append("] ");
		sz.Append(bResult ? "left the block of object [" : "failed on object [");
		sz.Append(IndexToString(oi));
		sz.Append("] of class [");
		sz.Append(psClass->pcNow->mszName);
		sz.Append(bResult ? "] unread: it loads it (EvolveLoadBlock), reads it (ReadBlock) or drops it (DropBlock)" : "]");
		Stop(sz.Text());
		sz.Kill();
	}
	if (mbStopped)
	{
		cOld.Kill();
		return false;
	}

	pcObject->SetDirty(false);
	pcObject->Initialised();
	bResult = WriteEvolved(pcObject, &cOld, psClass);
	bResult = bResult && WriteMade(pcObject);
	cOld.Kill();
	psInstance->bDone = true;
	if (!bResult)
	{
		return Stop("an evolved object couldn't be written");
	}
	if (muiBatchWritten >= muiBatchSize)
	{
		return Commit();
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The objects a rule made, or changed, that the evolved object points
// to, at any depth: written now, as the evolved object was, since they
// go from memory with it.  A split's new object is one.
//
//////////////////////////////////////////////////////////////////////////
bool CEvolver::WriteMade(CBaseObject* pcObject)
{
	CArrayEmbeddedObjectPtr		apcTos;
	CArrayEmbeddedObjectPtr		apcSeen;
	CBaseObject*				pcContainer;
	size						i;
	size						j;
	bool						bResult;

	apcSeen.Init();
	apcSeen.Add(pcObject);
	bResult = true;
	for (i = 0; bResult && (i < apcSeen.NumElements()); i++)
	{
		apcTos.Init();
		apcSeen.GetPtr(i)->GetPointerTos(&apcTos);
		for (j = 0; j < apcTos.NumElements(); j++)
		{
			pcContainer = apcTos.GetPtr(j)->GetEmbeddingContainer();
			if (!pcContainer->IsHollow() && pcContainer->IsDirty() && (apcSeen.Find(pcContainer) == ARRAY_ELEMENT_NOT_FOUND))
			{
				apcSeen.Add(pcContainer);
			}
		}
		apcTos.Kill();
		if (i > 0)
		{
			bResult = mpcObjects->ForceSave((CBaseObject*)apcSeen.GetPtr(i));
		}
	}
	apcSeen.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The objects made since oiFirst was the next index, written for the
// first time.  An object a rule loaded has no path to the root, so what
// is made and held under it hasn't either, and would go from memory with
// it unwritten.
//
//////////////////////////////////////////////////////////////////////////
bool CEvolver::WriteMadeSince(OIndex oiFirst)
{
	CBaseObject*	pcObject;
	OIndex			oi;

	for (oi = oiFirst; oi < mpcObjects->mpcSequenceConnection->PeekNext(); oi++)
	{
		pcObject = mpcObjects->GetFromMemory(oi);
		if ((pcObject == NULL) || pcObject->IsHollow() || pcObject->IsTransient() || pcObject->IsStored() || pcObject->IsHeldOnlyByTransient())
		{
			continue;
		}
		pcObject->SetDirty(false);
		ReturnOnFalse(mpcObjects->ForceSave(pcObject));
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The field of the class as it is now that psNow describes took its
// value from the old field of this name: its own, or the old name a
// field rename gives it.
//
//////////////////////////////////////////////////////////////////////////
const char* CEvolver::GetOldFieldName(SObjectFieldDescription* psNow)
{
	size			i;
	SEvolverRename*	psRename;

	for (i = 0; i < masRenames.NumElements(); i++)
	{
		psRename = masRenames.Get(i);
		if (!psRename->szClass.Empty() && psRename->szClass.Equals(psNow->szDeclaringClass) && psRename->szNew.Equals(psNow->szName))
		{
			return psRename->szOld.Text();
		}
	}
	return psNow->szName.Text();
}


//////////////////////////////////////////////////////////////////////////
//
// Each field of pcObject whose old field (of the same name, declaring
// class and type) is in pcOld given the old value and taken out of the
// map, into the objects embedded in it too, at every depth.
//
//////////////////////////////////////////////////////////////////////////
bool CEvolver::CopyFields(CEvolverFields* pcOld, CBaseObject* pcObject, const char* szClassName)
{
	CClass*						pcClass;
	CObjectClassDescription		cNow;
	size						i;
	SObjectFieldDescription*	psNow;
	SEvolverField*				psOld;
	CBaseObject*				pcEmbedded;
	CPointerField*				pcPointerField;
	CPrimitiveField*			pcPrimitiveField;
	SDataIO*					psIO;
	CObjectReader*				pcReader;
	CPointer					pTarget;
	CPointerHeader				cHeader;
	bool						bResult;
	size						j;
	bool						bAllTaken;

	pcClass = pcObject->GetClass();
	cNow.Init(pcObject);
	bResult = true;

	for (i = 0; bResult && (i < cNow.macEmbedded.NumElements()); i++)
	{
		psNow = cNow.macEmbedded.Get(i);
		psOld = pcOld->Find(psNow, GetOldFieldName(psNow));
		if (psOld != NULL)
		{
			pcEmbedded = pcObject->GetEmbeddedField(i);
			bResult = CopyFields(psOld->pcEmbedded, pcEmbedded, psNow->szClass.Text());
			bAllTaken = !psOld->pcEmbedded->IsBlockLeft();
			for (j = 0; bAllTaken && (j < psOld->pcEmbedded->masFields.NumElements()); j++)
			{
				bAllTaken = psOld->pcEmbedded->masFields.Get(j)->bTaken;
			}
			psOld->bTaken = bAllTaken;
		}
	}

	for (i = 0; bResult && (i < cNow.macPointers.NumElements()); i++)
	{
		psNow = cNow.macPointers.Get(i);
		psOld = pcOld->Find(psNow, GetOldFieldName(psNow));
		if (psOld != NULL)
		{
			pcPointerField = (CPointerField*)pcClass->GetPointerFields()->GetPtr(i);
			bResult = pcOld->SeekTo(psOld->iStart)->ReadPointerHeader(&cHeader);
			if (bResult && (cHeader.miType != OBJECT_POINTER_NULL))
			{
				pTarget = Resolve(&cHeader);
				*pcPointerField->GetPointer(pcObject) = pTarget;
				pTarget = NULL;
			}
			cHeader.Kill();
			psOld->bTaken = true;
		}
	}

	for (i = 0; bResult && (i < cNow.macPrimitives.NumElements()); i++)
	{
		psNow = cNow.macPrimitives.Get(i);
		psOld = pcOld->Find(psNow, GetOldFieldName(psNow));
		if (psOld != NULL)
		{
			pcPrimitiveField = (CPrimitiveField*)pcClass->GetPrimitiveFields()->GetPtr(i);
			psIO = pcPrimitiveField->GetDataIO();
			pcReader = pcOld->SeekTo(psOld->iStart);
			bResult = (((SDataTypeIO*)pcPrimitiveField->GetValue(pcObject))->*(psIO->fReader))(pcReader);
			psOld->bTaken = true;
		}
	}

	for (i = 0; bResult && (i < cNow.macUnmanaged.NumElements()); i++)
	{
		psNow = cNow.macUnmanaged.Get(i);
		psOld = pcOld->Find(psNow, GetOldFieldName(psNow));
		if (psOld != NULL)
		{
			pcReader = pcOld->SeekTo(psOld->iStart);
			bResult = pcObject->LoadUnmanagedField(pcReader, (CUnmanagedField*)pcClass->GetUnmanagedFields()->GetPtr(i));
			psOld->bTaken = true;
		}
	}
	cNow.Kill();
	if (!bResult)
	{
		gcLogger.Error2(__METHOD__, " A field of class [", szClassName, "] couldn't be copied across from its old record.", NULL);
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// pcObject written to the store at its index: its fields as its class is
// now, then its holders, those in memory and those the old record
// listed (each embedded object's where the objects embedded in it are
// where they were, else all the object's own).
//
//////////////////////////////////////////////////////////////////////////
bool CEvolver::WriteEvolved(CBaseObject* pcObject, CEvolverFields* pcOld, SEvolverClass* psClass)
{
	CMemoryFile		cMemory;
	CObjectWriter	cWriter;
	filePos			iFroms;
	size			uiPosition;
	bool			bAdded;
	bool			bResult;
	void*			pvData;
	lsize			uiSize;

	bAdded = false;
	ReturnOnFalse(mpcSchema->AddObjectClasses(pcObject, &bAdded));
	if (bAdded)
	{
		ReturnOnFalse(mpcObjects->WriteSchema());
	}

	cMemory.Init();
	cMemory.Open(EFM_ReadWrite_Create);
	cWriter.Init(&cMemory, NULL);
	cWriter.SetSchema(mpcSchema);
	bResult = cWriter.Write(pcObject);
	bResult = bResult && cWriter.BeginBlock(OBJECT_FROM_HEAP, &iFroms);
	uiPosition = 0;
	bResult = bResult && WriteHolders(&cWriter, pcObject, &uiPosition, pcOld, psClass->bSameLayout, true);
	bResult = bResult && cWriter.EndBlock(iFroms);
	if (bResult)
	{
		pvData = cMemory.GetBufferPointer();
		uiSize = cMemory.GetBufferSize();
		if (pcObject->IsNamed())
		{
			bResult = mpcObjects->mpcDataConnection->Put(pcObject->GetIndex(), pcObject->GetName(), pvData, uiSize);
		}
		else
		{
			bResult = mpcObjects->mpcDataConnection->Put(pcObject->GetIndex(), pvData, uiSize);
		}
		muiBatchWritten += uiSize;
	}
	cMemory.Close();
	cWriter.Kill();
	cMemory.Kill();
	if (bResult)
	{
		pcObject->SetStored(true);
	}
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The holders of pcObject and of each object embedded in it, in the
// order CBaseObject::SaveHeapFroms writes them: those in memory, then
// those the old record listed for the same position that aren't among
// them.
//
//////////////////////////////////////////////////////////////////////////
bool CEvolver::WriteHolders(CObjectWriter* pcWriter, CBaseObject* pcObject, size* puiPosition, CEvolverFields* pcOld, bool bSameLayout, bool bOutermost)
{
	size				i;
	size				j;
	size				uiPosition;
	size				uiNumInMemory;
	size				uiCount;
	SEvolverHolder*		psHolder;
	CBaseObject*		pcHolder;
	CArrayOIndex		aoiInMemory;
	bool				bResult;

	for (i = 0; i < pcObject->NumEmbeddedFields(); i++)
	{
		ReturnOnFalse(WriteHolders(pcWriter, pcObject->GetEmbeddedField(i), puiPosition, pcOld, bSameLayout, false));
	}
	uiPosition = *puiPosition;
	(*puiPosition)++;

	aoiInMemory.Init();
	uiNumInMemory = pcObject->CEmbeddedObject::NumHeapFroms();
	for (i = 0; i < uiNumInMemory; i++)
	{
		pcHolder = pcObject->CEmbeddedObject::GetHeapFrom(i);
		aoiInMemory.Add(pcHolder->GetEmbeddingContainer()->GetIndex());
	}

	uiCount = uiNumInMemory;
	for (j = 0; j < pcOld->NumHolders(); j++)
	{
		psHolder = pcOld->GetHolder(j);
		if ((bSameLayout ? (psHolder->uiPosition == uiPosition) : bOutermost) && (aoiInMemory.Find(psHolder->oi) == ARRAY_LARGE_ELEMENT_NOT_FOUND))
		{
			uiCount++;
		}
	}

	bResult = pcWriter->WriteSize(uiCount);
	for (i = 0; bResult && (i < uiNumInMemory); i++)
	{
		bResult = pcWriter->WriteHolder(pcObject->CEmbeddedObject::GetHeapFrom(i));
	}
	for (j = 0; bResult && (j < pcOld->NumHolders()); j++)
	{
		psHolder = pcOld->GetHolder(j);
		if ((bSameLayout ? (psHolder->uiPosition == uiPosition) : bOutermost) && (aoiInMemory.Find(psHolder->oi) == ARRAY_LARGE_ELEMENT_NOT_FOUND))
		{
			bResult = pcWriter->WriteInt32(psHolder->iType);
			bResult = bResult && pcWriter->WriteInt64(psHolder->oi);
			if (bResult && (psHolder->iType == OBJECT_POINTER_NAMED))
			{
				bResult = pcWriter->WriteString(psHolder->szName.Text());
			}
			bResult = bResult && pcWriter->WriteInt16(psHolder->uiNumEmbedded);
			bResult = bResult && pcWriter->WriteInt16(psHolder->uiEmbeddedIndex);
		}
	}
	aoiInMemory.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// One instance of a class made transient deleted, the stock rule: an
// object of the class made at its index with no field read, standing for
// the record, then destroyed as any stored object is, which sets the
// pointers to it from objects in memory to NULL and removes the record.
// The others are set to NULL as their objects are loaded, or for a file
// or a store with merges by RepointToRemoved.
//
//////////////////////////////////////////////////////////////////////////
bool CEvolver::DropInstance(SEvolverInstance* psInstance)
{
	SEvolverClass*	psClass;
	CBaseObject*	pcObject;
	CChars			szName;
	OIndex			oi;
	bool			bResult;

	oi = psInstance->oi;
	psClass = masClasses.Get(psInstance->uiClass);
	szName.Init();
	if (!mpcObjects->mpcDataConnection->GetName(oi, &szName))
	{
		szName.Clear();
	}
	pcObject = mpcObjects->AllocateForInternalDeserialisation(psClass->pcNow->mszName.Text(), szName.Text(), oi);
	szName.Kill();
	if (pcObject == NULL)
	{
		return Stop("an object of a class made transient can't be made to drop its record");
	}
	pcObject->SetDirty(false);
	pcObject->SetStored(true);
	pcObject->Initialised();

	muiRuleRow = psClass->uiRow;
	bResult = mpcObjects->Destroy(pcObject);
	muiRuleRow = NO_EVOLVER_ROW;
	psInstance->bDone = true;
	if (!bResult && !mbStopped)
	{
		return Stop("a record of a class made transient couldn't be dropped");
	}
	return bResult && !mbStopped;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the InstanceChange row psRow serves psClass: its own class's,
// or that of a class it is derived from.  Each row serving a class runs
// on its instances, a base's first.
//
//////////////////////////////////////////////////////////////////////////
bool CEvolver::IsServedByInstanceRow(SEvolverClass* psClass, SEvolverRow* psRow)
{
	CObjectClassDescription*	pcDescription;
	size						i;

	if (psRow->eKind != ERK_InstanceChange)
	{
		return false;
	}
	pcDescription = (psClass->pcNow != NULL) ? psClass->pcNow : psClass->pcOld;
	if (psRow->szClass.Equals(pcDescription->mszName))
	{
		return true;
	}
	for (i = 0; i < pcDescription->maszBases.NumElements(); i++)
	{
		if (psRow->szClass.Equals(pcDescription->maszBases.Get(i)->Text()))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether an InstanceChange row serves psClass, its own or a base's.
//
//////////////////////////////////////////////////////////////////////////
bool CEvolver::HasInstanceRow(SEvolverClass* psClass)
{
	size	i;

	for (i = 0; i < masRows.NumElements(); i++)
	{
		if (IsServedByInstanceRow(psClass, masRows.Get(i)))
		{
			return true;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The run follows the table, and a base's InstanceChange rule runs on a
// derived class's instances before the derived class's own: so the
// base's row comes first in the table.
//
//////////////////////////////////////////////////////////////////////////
void CEvolver::CheckInstanceRowOrder(CChars* pszFailures)
{
	size			i;
	size			j;
	SEvolverRow*	psRow;
	SEvolverRow*	psLater;
	SEvolverClass*	psClass;
	CChars			sz;

	for (i = 0; i < masRows.NumElements(); i++)
	{
		psRow = masRows.Get(i);
		psClass = GetClass(psRow->szClass.Text());
		if ((psRow->eKind != ERK_InstanceChange) || (psClass == NULL))
		{
			continue;
		}
		for (j = i + 1; j < masRows.NumElements(); j++)
		{
			psLater = masRows.Get(j);
			if (!psLater->szClass.Equals(psRow->szClass) && IsServedByInstanceRow(psClass, psLater))
			{
				sz.Init("class [");
				sz.Append(psRow->szClass);
				sz.Append("]'s InstanceChange row comes before its base [");
				sz.Append(psLater->szClass);
				sz.Append("]'s, which runs first on its instances");
				AppendFailure(pszFailures, sz.Text());
				sz.Kill();
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The InstanceChange rules, in the table's order, each on each instance
// still in the store of a class it serves, in index order.  What a rule
// made is written before its instance is let go.
//
//////////////////////////////////////////////////////////////////////////
bool CEvolver::RunInstanceChanges(void)
{
	size				i;
	size				j;
	SEvolverRow*		psRow;
	SEvolverInstance*	psInstance;
	OIndex				oi;
	OIndex				oiMade;
	bool				bResult;
	CChars				sz;

	for (i = 0; i < masRows.NumElements(); i++)
	{
		psRow = masRows.Get(i);
		if (psRow->eKind != ERK_InstanceChange)
		{
			continue;
		}
		for (j = 0; j < masInstances.NumElements(); j++)
		{
			psInstance = masInstances.Get(j);
			oi = psInstance->oi;
			if (!IsServedByInstanceRow(masClasses.Get(psInstance->uiClass), psRow) || !mpcObjects->mpcDataConnection->Contains(oi))
			{
				continue;
			}

			CPointer	pObject;

			pObject = mpcObjects->Get(oi);
			if (pObject.IsNull())
			{
				if (mbStopped)
				{
					return false;
				}
				continue;
			}
			muiRuleRow = i;
			oiMade = mpcObjects->mpcSequenceConnection->PeekNext();
			bResult = psRow->fInstanceChange(pObject.BaseObject(), this);
			muiRuleRow = NO_EVOLVER_ROW;
			if (!mbStopped && bResult && !WriteMadeSince(oiMade))
			{
				Stop("an object an InstanceChange rule made couldn't be written");
			}
			pObject = NULL;
			if (mbStopped)
			{
				return false;
			}
			if (!bResult)
			{
				sz.Init("the InstanceChange rule of class [");
				sz.Append(psRow->szClass);
				sz.Append("] failed on object [");
				sz.Append(IndexToString(oi));
				sz.Append("]");
				Stop(sz.Text());
				sz.Kill();
				return false;
			}
		}
		ReturnOnFalse(Commit());
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The last batch: each evolved class's description put in the schema,
// the entries of deprecated classes and classes made transient taken
// out, the schema given this evolver's major version and its mark taken
// off, committed.
//
//////////////////////////////////////////////////////////////////////////
bool CEvolver::EndRun(void)
{
	size			i;
	size			j;
	SEvolverClass*	psClass;
	CClass*			pcClass;
	const char*		szName;

	ReturnOnFalse(Commit());
	for (i = 0; i < masClasses.NumElements(); i++)
	{
		psClass = masClasses.Get(i);
		if (psClass->pcNow == NULL)
		{
			continue;
		}
		szName = psClass->pcNow->mszName.Text();
		pcClass = mpcObjects->GetClasses()->Get(szName);
		if ((pcClass != NULL) && (pcClass->IsDeprecated() || pcClass->IsTransient()))
		{
			mpcSchema->RemoveClass(szName);
		}
		else if (psClass->bChanged)
		{
			for (j = 0; j < mapcNow.NumElements(); j++)
			{
				if (mapcNow.GetPtr(j) == psClass->pcNow)
				{
					mapcNow.SetPtr(j, NULL);
				}
			}
			if (!mpcSchema->ReplaceClass(psClass->pcNow))
			{
				SafeKill(psClass->pcNow);
			}
		}
		psClass->pcOld = NULL;
		psClass->pcNow = NULL;
	}
	mpcSchema->SetIdentity(mszSchemaName.Text(), muiMajorVersion, muiMinorVersion);
	mpcSchema->ClearEvolving();
	ReturnOnFalse(mpcObjects->WriteSchema());
	ReturnOnFalse(WriteMerges());
	return Commit();
}


//////////////////////////////////////////////////////////////////////////
//
// The run's merges, with those of the layers under it, kept in the
// store's merges record for the run of a layer that is made over it:
// that layer may hold a copy of an object this run merged, which its
// own run then retires as this one did.  A store with no merges has no
// record, the last run's taken away.  A file isn't layered, so keeps
// none.
//
//////////////////////////////////////////////////////////////////////////
bool CEvolver::WriteMerges(void)
{
	CDataConnection*	pcConnection;

	if (mpcFile != NULL)
	{
		return true;
	}
	pcConnection = mpcObjects->mpcDataConnection;
	if (masMerges.NumElements() > 0)
	{
		return pcConnection->Put(MERGES_O_INDEX, MERGES_OBJECT_NAME, masMerges.GetData(), masMerges.ByteSize());
	}
	if (pcConnection->LayerOf(MERGES_O_INDEX) == 0)
	{
		return pcConnection->Remove(MERGES_O_INDEX);
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The merges each layer under a stack's top was evolved with, from its
// merges record, so that GetMergedInto answers for an object a lower
// layer's run merged, whose copy the top holds.
//
//////////////////////////////////////////////////////////////////////////
bool CEvolver::ReadLayerMerges(void)
{
	CDataConnection*	pcConnection;
	CDataReader*		pcLayer;
	CRecordMemory		cRecord;
	SEvolverMerge*		psMerges;
	lsize				uiSize;
	size				i;
	size				j;
	size				uiMerges;

	pcConnection = mpcObjects->mpcDataConnection;
	for (i = pcConnection->NumLayers() - 1; i >= 1; i--)
	{
		pcLayer = pcConnection->GetLayer(i);
		if (pcLayer->Contains(MERGES_O_INDEX))
		{
			psMerges = (SEvolverMerge*)CInternalObjectDeserialiser::GetRecord(pcLayer, MERGES_O_INDEX, &cRecord, &uiSize);
			if (psMerges == NULL)
			{
				return Stop("the merges record of a layer under the stack's top can't be read");
			}
			if ((uiSize % sizeof(SEvolverMerge)) != 0)
			{
				cRecord.Kill();
				return Stop("the merges record of a layer under the stack's top can't be read");
			}
			uiMerges = (size)(uiSize / sizeof(SEvolverMerge));
			for (j = 0; j < uiMerges; j++)
			{
				Merged(psMerges[j].oiMerged, psMerges[j].oiInto);
			}
			cRecord.Kill();
		}
	}
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A pointer to an object the run deleted (dropped, retired, or destroyed
// by a rule) is left in each record whose object wasn't loaded then.
// Each object is loaded (of a stack's top layer: those under it were by
// their own runs), and each pointer to an index that is gone is pointed
// at the object it was merged into, or set to NULL.  A store without
// merges needs none of it: its pointers to deleted objects are loaded as
// NULL (CInternalObjectDeserialiser::IsMissing).  Memory is emptied as it
// goes, or everything the root reaches would stay once the root is loaded,
// and as it ends.
//
//////////////////////////////////////////////////////////////////////////
bool CEvolver::RepointToRemoved(void)
{
	CDataConnection*			pcConnection;
	SIndexTreeFileIterator		sIter;
	CArrayOIndex				aoiRecords;
	CArrayEmbeddedObjectPtr		apcTos;
	CArrayTemplatePtr<CBaseObject>	apcRemoved;
	CBaseObject*				pcContainer;
	CPointer					pObject;
	CPointer					pInto;
	CObjectRemapFrom			cRemap;
	OIndex						oi;
	OIndex						oiInto;
	lsize						i;
	size						j;
	size						uiRepointed;
	bool						bResult;

	if ((mpcFile == NULL) && (masMerges.NumElements() == 0))
	{
		return true;
	}

	pcConnection = mpcObjects->mpcDataConnection;
	aoiRecords.Init();
	oi = pcConnection->StartIndexIteration(&sIter, NULL, NULL, 0);
	while (oi != INVALID_O_INDEX)
	{
		if ((oi < FIRST_RESERVED_O_INDEX) && (pcConnection->LayerOf(oi) == 0))
		{
			aoiRecords.Add(oi);
		}
		oi = pcConnection->IndexIterate(&sIter, NULL, NULL, 0);
	}

	bResult = true;
	if (pcConnection->HasIterationFailed())
	{
		bResult = Stop("the store's records can't all be listed to repoint their pointers to deleted objects");
	}
	uiRepointed = 0;
	for (i = 0; bResult && (i < aoiRecords.NumElements()); i++)
	{
		pObject = mpcObjects->Get(aoiRecords.GetValue(i));
		if (pObject.IsNull())
		{
			bResult = Stop("an evolved object couldn't be loaded to repoint its pointers to deleted objects");
			break;
		}

		//Each removed object once: it is freed as it is repointed.
		apcTos.Init();
		apcRemoved.Init();
		pObject.BaseObject()->GetPointerTos(&apcTos);
		for (j = 0; j < apcTos.NumElements(); j++)
		{
			pcContainer = apcTos.GetPtr(j)->GetEmbeddingContainer();
			if (pcContainer->IsHollow() && !pcConnection->Contains(pcContainer->GetIndex()) && (apcRemoved.Find(pcContainer) == ARRAY_ELEMENT_NOT_FOUND))
			{
				apcRemoved.Add(pcContainer);
			}
		}
		apcTos.Kill();

		for (j = 0; bResult && (j < apcRemoved.NumElements()); j++)
		{
			pcContainer = apcRemoved.GetPtr(j);
			SetHoldersDirty(pcContainer);
			oiInto = GetLivingInto(pcContainer->GetIndex());
			if (oiInto != INVALID_O_INDEX)
			{
				pInto = mpcObjects->Get(oiInto);
				if (pInto.IsNull())
				{
					bResult = Stop("an object merged into another couldn't be repointed to it");
				}
				else
				{
					cRemap.Remap(pcContainer, pInto.BaseObject());
				}
			}
			else
			{
				pcContainer->KillInternal(true, true);
			}
		}
		if (apcRemoved.NumElements() > 0)
		{
			uiRepointed++;
		}
		apcRemoved.Kill();
		pObject = NULL;
		pInto = NULL;
		if (bResult && ((uiRepointed >= EVOLVER_REPOINT_OBJECTS) || (mpcObjects->NumMemoryIndexes() >= EVOLVER_REPOINT_OBJECTS)))
		{
			uiRepointed = 0;
			bResult = Commit() && mpcObjects->UnloadAll();
		}
	}
	aoiRecords.Kill();
	return bResult && Commit() && mpcObjects->UnloadAll();
}


//////////////////////////////////////////////////////////////////////////
//
// The objects in memory that point at pcObject, or at one embedded in it,
// marked as changed: their pointers are about to be.
//
//////////////////////////////////////////////////////////////////////////
void CEvolver::SetHoldersDirty(CBaseObject* pcObject)
{
	CEmbeddedObject*	pcEmbedded;
	size				i;
	size				j;

	for (i = 0; i < pcObject->NumEmbedded(); i++)
	{
		pcEmbedded = pcObject->GetEmbeddedObject(i);
		for (j = 0; j < pcEmbedded->CEmbeddedObject::NumHeapFroms(); j++)
		{
			pcEmbedded->CEmbeddedObject::GetHeapFrom(j)->GetEmbeddingContainer()->SetDirty(true);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A merge: oiMerged lives on in oiInto, for the merged class's
// InstanceChange rule to find (GetMergedInto).  Kept at the end of the
// run in the store's merges record, for the layers made over it.
//
//////////////////////////////////////////////////////////////////////////
void CEvolver::Merged(OIndex oiMerged, OIndex oiInto)
{
	SEvolverMerge	sMerge;

	sMerge.oiMerged = oiMerged;
	sMerge.oiInto = oiInto;
	masMerges.InsertIntoSorted(CompareEvolverMerge, &sMerge, true);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a pointer to oi, which has no record, is kept as it is loaded,
// for RepointToRemoved to find: a file's, and one to an object that was
// merged into another.  Any other is loaded as NULL.
//
//////////////////////////////////////////////////////////////////////////
bool CEvolver::IsRepointed(OIndex oi)
{
	return (mpcFile != NULL) || (GetMergedInto(oi) != INVALID_O_INDEX);
}


//////////////////////////////////////////////////////////////////////////
//
// The instance oiMerged was merged into, INVALID_O_INDEX if none.
//
//////////////////////////////////////////////////////////////////////////
OIndex CEvolver::GetMergedInto(OIndex oiMerged)
{
	SEvolverMerge	sKey;
	size			uiIndex;

	sKey.oiMerged = oiMerged;
	if (!masMerges.FindInSorted(&sKey, CompareEvolverMerge, &uiIndex))
	{
		return INVALID_O_INDEX;
	}
	return masMerges.Get(uiIndex)->oiInto;
}


//////////////////////////////////////////////////////////////////////////
//
// The instance the store holds that oiMerged lives on in, through each
// merge of what it was merged into, INVALID_O_INDEX if it wasn't merged.
//
//////////////////////////////////////////////////////////////////////////
OIndex CEvolver::GetLivingInto(OIndex oiMerged)
{
	OIndex	oiInto;
	OIndex	oiNext;
	size	i;

	//As many steps as there are merges, should the rules have merged objects into each other.
	oiInto = GetMergedInto(oiMerged);
	for (i = 0; (oiInto != INVALID_O_INDEX) && (i < masMerges.NumElements()) && !mpcObjects->mpcDataConnection->Contains(oiInto); i++)
	{
		oiNext = GetMergedInto(oiInto);
		if (oiNext == INVALID_O_INDEX)
		{
			break;
		}
		oiInto = oiNext;
	}
	return oiInto;
}


//////////////////////////////////////////////////////////////////////////
//
// A merged instance's last act, from its class's InstanceChange rule:
// its holders in memory point at pcInto instead, and it is destroyed.
// Those that aren't are repointed after the rules, by the merge, which is
// recorded here if no rule did (RepointToRemoved).  pcInto's class must
// have the embedded objects pcMerged's holders point into.
//
//////////////////////////////////////////////////////////////////////////
bool CEvolver::Retire(CBaseObject* pcMerged, CBaseObject* pcInto)
{
	CObjectRemapFrom	cRemap;
	OIndex				oiMerged;

	oiMerged = pcMerged->GetIndex();
	Merged(oiMerged, pcInto->GetIndex());
	SetHoldersDirty(pcMerged);
	cRemap.Remap(pcMerged, pcInto);
	return !mpcObjects->mpcDataConnection->Contains(oiMerged) || mpcObjects->mpcDataConnection->Remove(oiMerged);
}


//////////////////////////////////////////////////////////////////////////
//
// The stock empty rule: for a changed class whose every field the
// evolver copied across (one reordered, or with a field lost), or a
// derived class a base's change reached.
//
//////////////////////////////////////////////////////////////////////////
//noinspection StubBody, UnusedParameter: the stock rule that does nothing, on purpose; its parameters are a rule's.
bool CEvolver::EvolveEmpty(CEvolverFields* pcOld, CBaseObject* pcObject, CEvolver* pcEvolver)
{
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// The stock rule that loads the block as it is: the class's own Load is
// given what its Save wrote, and that of each embedded object, where the
// block's version is the one the class saves now.
//
//////////////////////////////////////////////////////////////////////////
//noinspection UnusedParameter: its parameters are a rule's (EvolverFieldChange).
bool CEvolver::EvolveLoadBlock(CEvolverFields* pcOld, CBaseObject* pcObject, CEvolver* pcEvolver)
{
	return LoadBlocks(pcOld, pcObject);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CEvolver::LoadBlocks(CEvolverFields* pcOld, CBaseObject* pcObject)
{
	size			i;
	size			j;
	SEvolverField*	psField;
	CArrayVoidPtr*	papv;
	CField*			pcField;

	papv = pcObject->GetClass()->GetEmbeddedObjectFields();
	for (i = 0; i < pcOld->masFields.NumElements(); i++)
	{
		psField = pcOld->masFields.Get(i);
		if (psField->pcEmbedded == NULL)
		{
			continue;
		}
		for (j = 0; j < papv->NumElements(); j++)
		{
			pcField = (CField*)papv->GetPtr(j);
			if (psField->psDescription->szName.Equals(pcField->GetName()))
			{
				ReturnOnFalse(LoadBlocks(psField->pcEmbedded, pcObject->GetEmbeddedField(j)));
				break;
			}
		}
	}
	if ((pcOld->BlockSize() == 0) && (pcOld->BlockVersion() == pcObject->SaveVersion()))
	{
		pcOld->DropBlock();
		return true;
	}
	return pcOld->LoadBlock(pcObject);
}
