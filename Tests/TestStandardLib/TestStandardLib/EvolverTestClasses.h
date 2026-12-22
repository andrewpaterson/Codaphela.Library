#ifndef __EVOLVER_TEST_CLASSES_H__
#define __EVOLVER_TEST_CLASSES_H__
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "StandardLib/Array.h"
#include "DescribedObjectTestClasses.h"


//Classes in two versions, each pair under one name, as a program before and after a change to its classes has them
//(TestEvolver.cpp).  A session of a test makes the constructors of one version only.


//A node as version 1 has it,
class CEvolveNodeOne : public CObject
{
DESCRIBED_TEST_CLASS(CEvolveNodeOne, "CEvolveNode")
DESTRUCTABLE(CEvolveNodeOne)
public:
	Ptr<CEvolveNodeOne>	mpNext;
	int32	miValue;
	CChars	mszLabel;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
};


//and as version 2: its value wider, under another name, and a field gained.
class CEvolveNodeTwo : public CObject
{
DESCRIBED_TEST_CLASS(CEvolveNodeTwo, "CEvolveNode")
DESTRUCTABLE(CEvolveNodeTwo)
public:
	Ptr<CEvolveNodeTwo>	mpNext;
	int64	mlValue;
	CChars	mszLabel;
	int32	miGained;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
};


//An embedded object as version 1 has it,
class CEvolvePartOne : public CObject
{
DESCRIBED_TEST_CLASS(CEvolvePartOne, "CEvolvePart")
DESTRUCTABLE(CEvolvePartOne)
public:
	int32	miX;
	int32	miY;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
};


//and as version 2: its fields reordered and one gained.
class CEvolvePartTwo : public CObject
{
DESCRIBED_TEST_CLASS(CEvolvePartTwo, "CEvolvePart")
DESTRUCTABLE(CEvolvePartTwo)
public:
	int32	miY;
	int32	miX;
	int32	miZ;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
};


//What embeds the part, and an array of nodes, as version 1 has it,
class CEvolveHolderOne : public CObject
{
DESCRIBED_TEST_CLASS(CEvolveHolderOne, "CEvolveHolder")
DESTRUCTABLE(CEvolveHolderOne)
public:
	CEvolvePartOne	mcPart;
	CArray<CEvolveNodeOne>	macNodes;
	int32	miH;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
};


//and as version 2: its own fields the same, the part's changed.
class CEvolveHolderTwo : public CObject
{
DESCRIBED_TEST_CLASS(CEvolveHolderTwo, "CEvolveHolder")
DESTRUCTABLE(CEvolveHolderTwo)
public:
	CEvolvePartTwo	mcPart;
	CArray<CEvolveNodeTwo>	macNodes;
	int32	miH;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
};


//A base class as version 1 has it,
class CEvolveBaseOne : public CObject
{
DESCRIBED_TEST_CLASS(CEvolveBaseOne, "CEvolveBase")
DESTRUCTABLE(CEvolveBaseOne)
public:
	int32	miBase;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
};


//and a class derived from it;
class CEvolveDerivedOne : public CEvolveBaseOne
{
DESCRIBED_TEST_CLASS(CEvolveDerivedOne, "CEvolveDerived")
DESTRUCTABLE(CEvolveDerivedOne)
public:
	int32	miOwn;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
};


//the base as version 2 has it, a field gained,
class CEvolveBaseTwo : public CObject
{
DESCRIBED_TEST_CLASS(CEvolveBaseTwo, "CEvolveBase")
DESTRUCTABLE(CEvolveBaseTwo)
public:
	int32	miBase;
	int32	miBaseGained;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
};


//and the derived class, its own fields the same.
class CEvolveDerivedTwo : public CEvolveBaseTwo
{
DESCRIBED_TEST_CLASS(CEvolveDerivedTwo, "CEvolveDerived")
DESTRUCTABLE(CEvolveDerivedTwo)
public:
	int32	miOwn;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
};


//A class as version 1 names it,
class CEvolveOldName : public CObject
{
DESCRIBED_TEST_CLASS(CEvolveOldName, "CEvolveOldName")
DESTRUCTABLE(CEvolveOldName)
public:
	int32	mi;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
};


//and as version 2 does.
class CEvolveNewName : public CObject
{
DESCRIBED_TEST_CLASS(CEvolveNewName, "CEvolveNewName")
DESTRUCTABLE(CEvolveNewName)
public:
	int32	mi;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
};


//What points to the renamed class, as version 1 has it,
class CEvolveKeeperOne : public CObject
{
DESCRIBED_TEST_CLASS(CEvolveKeeperOne, "CEvolveKeeper")
DESTRUCTABLE(CEvolveKeeperOne)
public:
	Ptr<CEvolveOldName>	mpRenamed;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
};


//and as version 2 does.
class CEvolveKeeperTwo : public CObject
{
DESCRIBED_TEST_CLASS(CEvolveKeeperTwo, "CEvolveKeeper")
DESTRUCTABLE(CEvolveKeeperTwo)
public:
	Ptr<CEvolveNewName>	mpRenamed;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
};


//A class whose Save writes a block, as version 1 has it,
class CEvolveBlockOne : public CObject
{
DESCRIBED_TEST_CLASS(CEvolveBlockOne, "CEvolveBlock")
DESTRUCTABLE(CEvolveBlockOne)
public:
	int32	miSaved;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
	bool	Save(CObjectWriter* pcFile) override;
	bool	Load(CObjectReader* pcFile) override;
};


//and as version 2, a field gained and its block the same.
class CEvolveBlockTwo : public CObject
{
DESCRIBED_TEST_CLASS(CEvolveBlockTwo, "CEvolveBlock")
DESTRUCTABLE(CEvolveBlockTwo)
public:
	int32	miSaved;
	int32	miGained;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
	bool	Save(CObjectWriter* pcFile) override;
	bool	Load(CObjectReader* pcFile) override;
};


//What reads a node in its rule, as version 1 has it,
class CEvolveReaderOne : public CObject
{
DESCRIBED_TEST_CLASS(CEvolveReaderOne, "CEvolveReader")
DESTRUCTABLE(CEvolveReaderOne)
public:
	Ptr<CEvolveNodeOne>	mpNode;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
};


//and as version 2.
class CEvolveReaderTwo : public CObject
{
DESCRIBED_TEST_CLASS(CEvolveReaderTwo, "CEvolveReader")
DESTRUCTABLE(CEvolveReaderTwo)
public:
	Ptr<CEvolveNodeTwo>	mpNode;
	int64	mlCopied;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
};


//A class merged into another, as version 1 has it,
class CEvolveMergeBOne : public CObject
{
DESCRIBED_TEST_CLASS(CEvolveMergeBOne, "CEvolveMergeB")
DESTRUCTABLE(CEvolveMergeBOne)
public:
	int32	miB;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
};


//and as version 2, deprecated;
class CEvolveMergeBTwo : public CObject
{
DESCRIBED_TEST_CLASS(CEvolveMergeBTwo, "CEvolveMergeB")
DESTRUCTABLE(CEvolveMergeBTwo)
public:
	int32	miB;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
};


//what it merges into, as version 1 has it,
class CEvolveMergeAOne : public CObject
{
DESCRIBED_TEST_CLASS(CEvolveMergeAOne, "CEvolveMergeA")
DESTRUCTABLE(CEvolveMergeAOne)
public:
	Ptr<CEvolveMergeBOne>	mpB;
	int32	miA;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
};


//and as version 2, holding what the merged object held.
class CEvolveMergeATwo : public CObject
{
DESCRIBED_TEST_CLASS(CEvolveMergeATwo, "CEvolveMergeA")
DESTRUCTABLE(CEvolveMergeATwo)
public:
	int32	miA;
	int32	miFromB;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
};


//What points at any object: the same in both versions.
class CEvolveAnyHolder : public CObject
{
DESCRIBED_TEST_CLASS(CEvolveAnyHolder, "CEvolveAnyHolder")
DESTRUCTABLE(CEvolveAnyHolder)
public:
	Ptr<CObject>	mpAny;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
};


//A class stored in version 1,
class CEvolveCacheOne : public CObject
{
DESCRIBED_TEST_CLASS(CEvolveCacheOne, "CEvolveCache")
DESTRUCTABLE(CEvolveCacheOne)
public:
	int32	mi;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
};


//and transient in version 2;
class CEvolveCacheTwo : public CObject
{
DESCRIBED_TEST_CLASS(CEvolveCacheTwo, "CEvolveCache")
DESTRUCTABLE(CEvolveCacheTwo)
public:
	int32	mi;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
};


//what points to it, as version 1 has it,
class CEvolveCacheUserOne : public CObject
{
DESCRIBED_TEST_CLASS(CEvolveCacheUserOne, "CEvolveCacheUser")
DESTRUCTABLE(CEvolveCacheUserOne)
public:
	Ptr<CEvolveCacheOne>	mpCache;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
};


//and as version 2.
class CEvolveCacheUserTwo : public CObject
{
DESCRIBED_TEST_CLASS(CEvolveCacheUserTwo, "CEvolveCacheUser")
DESTRUCTABLE(CEvolveCacheUserTwo)
public:
	Ptr<CEvolveCacheTwo>	mpCache;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
};


#endif // __EVOLVER_TEST_CLASSES_H__
