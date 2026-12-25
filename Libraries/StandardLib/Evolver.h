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
#ifndef __EVOLVER_H__
#define __EVOLVER_H__
#include "BaseLib/DataOnDisk.h"
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/ArrayTemplatePtr.h"
#include "BaseLib/Chars.h"
#include "BaseLib/HashMapString.h"
#include "BaseLib/IndexedGeneral.h"
#include "InternalObjectDeserialiser.h"
#include "ObjectSchema.h"
#include "EvolverFields.h"


class CBaseObject;
class CObjects;
class CObjectWriter;
class CEvolver;
class CEvolverFile;


//A FieldChange rule: fills pcObject, made of its class as it is now at the old record's index, from pcOld, the record's
//fields as they were, less those the evolver copied across.  Runs once for each instance, in its class's turn.
typedef bool (*EvolverFieldChange)(CEvolverFields* pcOld, CBaseObject* pcObject, CEvolver* pcEvolver);

//An InstanceChange rule: runs on each instance of its class, a real object, after every FieldChange rule.  It may
//change, delete, make and repoint objects.
typedef bool (*EvolverInstanceChange)(CBaseObject* pcObject, CEvolver* pcEvolver);

//A DatabaseChange rule: of no class, run once, before the FieldChange rules or after the InstanceChange rules.
typedef bool (*EvolverDatabaseChange)(CEvolver* pcEvolver);


enum EEvolverRowKind
{
	ERK_FieldChange,
	ERK_InstanceChange,
	ERK_DatabaseBefore,
	ERK_DatabaseAfter,
	ERK_DropTransient,  //The stock rule for a class made transient: its records deleted, the pointers to them NULL.
};


//A row of the rule table: a rule and the class it is of, in the table's order.
struct SEvolverRow
{
	EEvolverRowKind			eKind;
	CChars					szClass;  //Empty for a DatabaseChange rule.
	EvolverFieldChange		fFieldChange;
	EvolverInstanceChange	fInstanceChange;
	EvolverDatabaseChange	fDatabaseChange;
	bool					bEmbeddedMoved;  //The class's embedded objects may change place: its rules repoint what pointed into them.
};


//A rename of the table: a class, or a field of a class, that was called szOld.
struct SEvolverRename
{
	CChars	szClass;  //The class the field is declared by; empty for a class's rename.
	CChars	szOld;
	CChars	szNew;
};


//Where a class stands in the run, for the wrong-order stop.
enum EEvolverClassState
{
	ECS_Unchanged,  //Its records are left as they are.
	ECS_Pending,  //Changed, its rule's turn not reached: none of its records is to be read.
	ECS_UnderWay,  //Its rule's turn: only its instances done may be read.
	ECS_Evolved,
};


//A class of the store's schema, as the evolver found it before the first batch.
struct SEvolverClass
{
	CObjectClassDescription*	pcOld;  //The store's (the schema's, renamed).
	CObjectClassDescription*	pcNow;  //As it is now (the evolver's), NULL if the program hasn't it.
	bool						bChanged;  //Its records are rewritten.
	bool						bSameLayout;  //Its embedded objects, at any depth, are where they were.
	bool						bListed;  //Its instances are listed: it is changed or named by a row.
	size						uiRow;  //The FieldChange or stock row that serves it, its own or its nearest base's; NO_EVOLVER_ROW if none.
	size						uiRecords;  //How many records of it the store holds: objects of it stored on their own.
	EEvolverClassState			eState;
};


//An instance listed before the first batch, by index.
struct SEvolverInstance
{
	OIndex	oi;
	size	uiClass;  //Its class's index in the evolver's classes.
	bool	bDone;  //Its FieldChange rule has run, or it was deleted.
};


//An instance merged into another by a rule (CEvolver::Merged), kept for the run and in the store's merges record.
struct SEvolverMerge
{
	OIndex	oiMerged;
	OIndex	oiInto;
};

DATA_OF_FIXED_WIDTH(SEvolverMerge, 16);  //The record is an array of them as they are in memory.


#define NO_EVOLVER_ROW	((size)-1)


typedef CArrayTemplate<SEvolverRow>			CArrayEvolverRow;
typedef CArrayTemplate<SEvolverRename>		CArrayEvolverRename;
typedef CArrayTemplate<SEvolverClass>		CArrayEvolverClass;
typedef CArrayTemplate<SEvolverInstance>	CArrayEvolverInstance;
typedef CArrayTemplate<SEvolverMerge>		CArrayEvolverMerge;


//Design page: Docs/libraries/standardlib/evolver.md
//The database evolver: brings a store written at the major version before its own to its own, in place, by the rules
//of its table.  A schema's evolver program makes one over the store's object system, before any object is made, adds
//its rows in order and calls Evolve.  Everything that can be known before anything is written is checked first, and
//all that is wrong is said at once with the store left untouched (Check).  A chunk file of objects is evolved through
//a CEvolverFile, the store of its program's object system, which the evolved file is written from at the end.
class CEvolver
{
friend class CEvolverFields;
protected:
	CObjects*						mpcObjects;
	CEvolverFile*					mpcFile;  //The file evolved, NULL for a store.
	CObjectSchema*					mpcSchema;  //The store's, CObjects' own: renamed, then made the new one.
	CChars							mszSchemaName;
	uint32							muiMajorVersion;
	uint32							muiMinorVersion;
	uint32							muiOldMajorVersion;
	CArrayEvolverRow				masRows;
	CArrayEvolverRename				masRenames;
	CArrayEvolverClass				masClasses;  //The store schema's classes, in its order, once checked.
	CHashMapString<size>			mcClassIndices;  //Into masClasses, by name.
	CArrayTemplatePtr<CObjectClassDescription>	mapcNow;  //The program's classes as they are now, the stored ones and those embedded in them.
	CArrayEvolverInstance			masInstances;  //Sorted by index.
	CArrayEvolverMerge				masMerges;  //Sorted by the merged instance's index.
	CInternalObjectDeserialiser		mcDependents;  //Makes the pointers an old record or block holds.
	size							muiRuleRow;  //The row whose rule is running, NO_EVOLVER_ROW between rules.
	bool							mbChecked;
	CChars							mszFailures;  //What Check found, kept for a second call.
	bool							mbRenamed;
	bool							mbStopped;  //The run was stopped: a rule read what it may not.
	lsize							muiBatchSize;  //The bytes of records written before a batch is committed.
	lsize							muiBatchWritten;

public:
	void					Init(CObjects* pcObjects, const char* szSchemaName, uint32 uiMajorVersion, uint32 uiMinorVersion);
	//noinspection UnusedLibraryFunction: library API: a schema's evolver program for its files calls it; TestStandardLib and those programs aren't in the analysed solutions.
	void					Init(CObjects* pcObjects, CEvolverFile* pcFile, const char* szSchemaName, uint32 uiMajorVersion, uint32 uiMinorVersion);
	void					Kill(void);

	//noinspection UnusedLibraryFunction: library API: TestStandardLib's TestEvolver and the schemas' evolver programs call it, which the analysed solutions don't build.
	void					AddRename(const char* szOldName, const char* szNewName);
	//noinspection UnusedLibraryFunction: library API: TestStandardLib's TestEvolver and the schemas' evolver programs call it, which the analysed solutions don't build.
	void					AddFieldRename(const char* szClass, const char* szOldField, const char* szNewField);
	//noinspection UnusedLibraryFunction: library API: TestStandardLib's TestEvolver and the schemas' evolver programs call it, which the analysed solutions don't build.
	void					AddFieldChange(const char* szClass, EvolverFieldChange fRule, bool bEmbeddedMoved = false);
	//noinspection UnusedLibraryFunction: library API: TestStandardLib's TestEvolver and the schemas' evolver programs call it, which the analysed solutions don't build.
	void					AddInstanceChange(const char* szClass, EvolverInstanceChange fRule);
	//noinspection UnusedLibraryFunction: library API: TestStandardLib's TestEvolver and the schemas' evolver programs call it, which the analysed solutions don't build.
	void					AddDatabaseChangeBefore(EvolverDatabaseChange fRule);
	//noinspection UnusedLibraryFunction: library API: TestStandardLib's TestEvolver and the schemas' evolver programs call it, which the analysed solutions don't build.
	void					AddDatabaseChangeAfter(EvolverDatabaseChange fRule);
	//noinspection UnusedLibraryFunction: library API: TestStandardLib's TestEvolver and the schemas' evolver programs call it, which the analysed solutions don't build.
	void					AddDropTransient(const char* szClass);
	//noinspection UnusedLibraryFunction: library API: TestStandardLib's TestEvolver and the schemas' evolver programs call it, which the analysed solutions don't build.
	void					SetBatchSize(lsize uiBatchSize);

	bool					Check(CChars* pszFailures);
	//noinspection UnusedLibraryFunction: library API: TestStandardLib's TestEvolver and the schemas' evolver programs call it, which the analysed solutions don't build.
	bool					Evolve(void);

	CObjects*				GetObjects(void);
	void					Merged(OIndex oiMerged, OIndex oiInto);
	//noinspection UnusedLibraryFunction: library API: TestStandardLib's TestEvolver and the schemas' evolver programs call it, which the analysed solutions don't build.
	OIndex					GetMergedInto(OIndex oiMerged);
	//noinspection UnusedLibraryFunction: library API: TestStandardLib's TestEvolver and the schemas' evolver programs call it, which the analysed solutions don't build.
	bool					Retire(CBaseObject* pcMerged, CBaseObject* pcInto);
	size					NumInstances(const char* szClassName);
	bool					AllowsRead(OIndex oi);
	bool					IsRepointed(OIndex oi);
	bool					IsStopped(void);

	//noinspection UnusedLibraryFunction: library API: TestStandardLib's TestEvolver and the schemas' evolver programs call it, which the analysed solutions don't build.
	static bool				EvolveEmpty(CEvolverFields* pcOld, CBaseObject* pcObject, CEvolver* pcEvolver);
	//noinspection UnusedLibraryFunction: library API: TestStandardLib's TestEvolver and the schemas' evolver programs call it, which the analysed solutions don't build.
	static bool				EvolveLoadBlock(CEvolverFields* pcOld, CBaseObject* pcObject, CEvolver* pcEvolver);

protected:
	SEvolverRow*			AddRow(EEvolverRowKind eKind, const char* szClass);
	CInternalObjectDeserialiser*	GetDependents(void);
	CEmbeddedObject*		Resolve(CPointerHeader* pcHeader);

	void					ApplyRenames(void);
	void					CheckIdentity(CChars* pszFailures);
	void					CheckLayers(CChars* pszFailures);
	bool					ReadLayerMerges(void);
	bool					WriteMerges(void);
	bool					WriteMade(CBaseObject* pcObject);
	bool					WriteMadeSince(OIndex oiFirst);
	bool					IsServedByInstanceRow(SEvolverClass* psClass, SEvolverRow* psRow);
	bool					HasInstanceRow(SEvolverClass* psClass);
	void					CheckInstanceRowOrder(CChars* pszFailures);
	bool					DescribeClasses(CChars* pszFailures);
	void					DescribeObject(CBaseObject* pcObject);
	CObjectClassDescription*	GetNow(const char* szClassName);
	SEvolverClass*			GetClass(const char* szClassName);
	size					GetClassIndex(const char* szClassName);
	size					FindRow(EEvolverRowKind eKind, const char* szClass);
	bool					IsNamedByRow(const char* szClass);
	void					AppendLayout(CObjectSchema* pcSchema, CObjectClassDescription* pcDescription, bool bOld, CChars* psz);
	void					CheckClasses(CChars* pszFailures);
	bool					ListInstances(CChars* pszFailures);
	void					KeepListedInstances(void);
	void					CheckStore(CChars* pszFailures);
	SEvolverInstance*		FindInstance(OIndex oi);
	void					AppendFailure(CChars* pszFailures, const char* szFirst, const char* szName = NULL, const char* szLast = NULL);

	bool					BeginRun(void);
	bool					RunDatabaseChanges(EEvolverRowKind eKind);
	bool					RunFieldChanges(void);
	bool					RunFieldChangeRow(size uiRow);
	bool					EvolveInstance(SEvolverInstance* psInstance, size uiRow);
	bool					DropInstance(SEvolverInstance* psInstance);
	bool					CopyFields(CEvolverFields* pcOld, CBaseObject* pcObject, const char* szClassName);
	const char*				GetOldFieldName(SObjectFieldDescription* psNow);
	bool					WriteEvolved(CBaseObject* pcObject, CEvolverFields* pcOld, SEvolverClass* psClass);
	bool					WriteHolders(CObjectWriter* pcWriter, CBaseObject* pcObject, size* puiPosition, CEvolverFields* pcOld, bool bSameLayout, bool bOutermost);
	bool					RunInstanceChanges(void);
	bool					EndRun(void);
	bool					RepointToRemoved(void);
	OIndex					GetLivingInto(OIndex oiMerged);
	static void				SetHoldersDirty(CBaseObject* pcObject);
	bool					Commit(void);
	bool					Stop(const char* szWhy);
	static bool				LoadBlocks(CEvolverFields* pcOld, CBaseObject* pcObject);
};


#endif // __EVOLVER_H__
