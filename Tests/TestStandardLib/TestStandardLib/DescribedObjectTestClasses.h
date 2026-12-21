#ifndef __DESCRIBED_OBJECT_TEST_CLASSES_H__
#define __DESCRIBED_OBJECT_TEST_CLASSES_H__
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "StandardLib/Array.h"
#include "StandardLib/Integer.h"
#include "StandardLib/Float.h"


//Two versions of a class, both under the name szName: a file written with the first is read with the second, as a
//file written with a class before it changed is read once it has (objects.md, "Files that describe themselves").
#define DESCRIBED_TEST_CLASS(c, szName) \
public:\
static const char* StaticClassName(void)\
{\
	return szName;\
}\
const char* ClassName(void) override\
{\
	return szName;\
}\
size ClassSize(void) override\
{\
	return sizeof(c);\
}


//What the described objects point to; the same in both versions.
class CDescribedLeaf : public CObject
{
CONSTRUCTABLE(CDescribedLeaf)
DESTRUCTABLE(CDescribedLeaf)
public:
	int32	mi;

	void	Init(int32 i);
	void	Class(void) override;
	void	Free(void) override;
};


//The leaf as a later version has it: a field gained.
class CDescribedLeafGained : public CDescribedLeaf
{
DESCRIBED_TEST_CLASS(CDescribedLeafGained, "CDescribedLeaf")
DESTRUCTABLE(CDescribedLeafGained)
public:
	int32	miGained;

	void	Class(void) override;
};


//The leaf as a later version has it, deprecated: the same fields, its objects loading and not saving.
class CDescribedLeafDeprecated : public CDescribedLeaf
{
DESCRIBED_TEST_CLASS(CDescribedLeafDeprecated, "CDescribedLeaf")
DESTRUCTABLE(CDescribedLeafDeprecated)
public:
	void	Class(void) override;
};


//The leaf as another later version has it: the same fields, but its Save's block a later version.
class CDescribedLeafLater : public CDescribedLeaf
{
DESCRIBED_TEST_CLASS(CDescribedLeafLater, "CDescribedLeaf")
DESTRUCTABLE(CDescribedLeafLater)
public:
	uint32	SaveVersion(void) const override;
};


//An embedded object, as it was,
class CDescribedPartOne : public CObject
{
DESCRIBED_TEST_CLASS(CDescribedPartOne, "CDescribedPart")
DESTRUCTABLE(CDescribedPartOne)
public:
	int32	miA;
	Int32	mi32B;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
};


//and as it is: its fields in another order, and one gained.
class CDescribedPartTwo : public CObject
{
DESCRIBED_TEST_CLASS(CDescribedPartTwo, "CDescribedPart")
DESTRUCTABLE(CDescribedPartTwo)
public:
	Int32	mi32B;
	int32	miA;
	int32	miGained;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
};


//An embedded object of a class the second version no longer has a field of.
class CDescribedLostPart : public CObject
{
CONSTRUCTABLE(CDescribedLostPart)
DESTRUCTABLE(CDescribedLostPart)
public:
	int32				mi;
	Ptr<CDescribedLeaf>	mp;
	Float32				mf32;
	CChars				msz;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
};


//The class as a file was written with it: Save writes two numbers, as version 0.
class CDescribedOne : public CObject
{
DESCRIBED_TEST_CLASS(CDescribedOne, "CDescribed")
DESTRUCTABLE(CDescribedOne)
public:
	CDescribedPartOne	mcPart;
	CDescribedLostPart	mcLostPart;
	Ptr<CDescribedLeaf>	mpKept;
	Ptr<CDescribedLeaf>	mpLost;
	Int32				mi32Lost;
	Float32				mChanged;
	int32				miFirst;
	int32				miSecond;
	int32				miLost;
	CChars				msz;
	CChars				mszLost;
	int32				maiChanged[2];
	int32				miSaved;
	int32				miSavedLater;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
	bool	Save(CObjectWriter* pcFile) override;
	bool	Load(CObjectReader* pcFile) override;
};


//The class as it is now: fields lost, gained, moved and changed in type or length; Save writes three numbers, as
//version 1.  A file CDescribedOne wrote doesn't read with it.
class CDescribedTwo : public CObject
{
DESCRIBED_TEST_CLASS(CDescribedTwo, "CDescribed")
DESTRUCTABLE(CDescribedTwo)
public:
	Int32				mi32Gained;
	Int32				mChanged;
	CDescribedPartTwo	mcPart;
	Ptr<CDescribedLeaf>	mpKept;
	int32				miSecond;
	int32				miGained;
	int32				miFirst;
	CChars				msz;
	int32				maiChanged[3];
	int32				miSaved;
	int32				miSavedLater;
	int32				miSavedLatest;
	uint32				muiLoadedVersion;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
	uint32	SaveVersion(void) const override;
	bool	Save(CObjectWriter* pcFile) override;
	bool	Load(CObjectReader* pcFile) override;
};



//A base, a class derived from it that declares no field, and one derived from that: which class declares each field,
//and the classes pointer fields are declared to point to.
class CDescribedBase : public CObject
{
CONSTRUCTABLE(CDescribedBase)
DESTRUCTABLE(CDescribedBase)
public:
	int32							mi;
	Ptr<CDescribedLeaf>				mpLeaf;
	Ptr<CArray<CDescribedLeaf>>		mpLeaves;
	CPointer						mpAny;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
};


class CDescribedMiddle : public CDescribedBase
{
CONSTRUCTABLE(CDescribedMiddle)
DESTRUCTABLE(CDescribedMiddle)
public:
	void	Class(void) override;
};


class CDescribedDerived : public CDescribedMiddle
{
CONSTRUCTABLE(CDescribedDerived)
DESTRUCTABLE(CDescribedDerived)
public:
	int32	mj;

	void	Class(void) override;
};


#endif // __DESCRIBED_OBJECT_TEST_CLASSES_H__

