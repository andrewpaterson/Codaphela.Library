#ifndef __PORTABLE_STORE_TEST_CLASSES_H__
#define __PORTABLE_STORE_TEST_CLASSES_H__
#include "BaseLib/ArrayInt.h"
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Chars.h"
#include "BaseLib/DataOnDisk.h"
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"


//Classes with a field of every kind whose size depends on the build, for the store and the file every build is to
//open: the values the test gives them fit the smallest build, the W65C816's.

//A plain enum of small values: an int on every build.
enum EPortablePlain
{
	PP_None,
	PP_First,
	PP_Second,
};

//A plain enum with a negative value: signed on every build.
enum EPortableSigned
{
	PS_Below = -2,
	PS_Zero = 0,
	PS_Above = 2,
};

//A plain enum that is an unsigned int where an int is 16 bits.
enum EPortableWide
{
	PW_Low = 1,
	PW_High = 0xFFFF,
};

//An enum with a stated width, which it keeps on disk.
enum EPortableByte : uint8
{
	PB_Low = 1,
	PB_High = 200,
};

//A struct of fixed widths, its padding named: the same bytes on every build.
struct SPortableFixed
{
	int32	iValue;
	uint16	uiShort;
	uint8	uiByte;
	uint8	uiPadding;
	float32	fValue;
};

DATA_OF_FIXED_WIDTH(SPortableFixed, 12);

//A struct holding sizes, as SSizeVec2 is.
struct SPortableSizes
{
	size	uiWidth;
	size	uiHeight;
};

DATA_OF_SIZES(SPortableSizes, 2);

//A struct nothing is said of: its size depends on the build.
struct SPortableUnchecked
{
	int32	iValue;
	size	uiValue;
};

//A struct of ints written whole in an array, as CMeshFace is.
struct SPortableFace
{
	int		aiCorner[3];
	int		iName;
};

typedef CArrayTemplate<SPortableFace>	CArrayPortableFace;


class CPortableLeaf : public CObject
{
CONSTRUCTABLE(CPortableLeaf)
DESTRUCTABLE(CPortableLeaf)
public:
	int		miNumber;
	CChars	mszText;

	void	Init(int iNumber, const char* szText);
	void	Class(void) override;
	void	Free(void) override;
};


//An embedded object.
class CPortablePart : public CObject
{
CONSTRUCTABLE(CPortablePart)
DESTRUCTABLE(CPortablePart)
public:
	int		miCount;
	size	muiLength;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
};


//Fields the object system saves at one size on every build, and nothing else: no struct, and no Save of its own.
class CPortablePlain : public CObject
{
CONSTRUCTABLE(CPortablePlain)
DESTRUCTABLE(CPortablePlain)
public:
	int				miInt;
	int				miNegative;
	int				maiInts[3];
	uint			muiUnsigned;
	size			muiSize;
	size			muiNone;  //MAX_SIZE.
	size			mauiSizes[2];
	lsize			muiLarge;
	lsize			muiLargeNone;  //MAX_LSIZE.
	EPortablePlain	mePlain;
	EPortableSigned	meSigned;
	EPortableWide	meWide;
	EPortableByte	meByte;
	size			muiNamed;  //A size whose values have names, as SupportLib's EChannel is.
	size			muiNamedNone;  //MAX_SIZE.
	int32			mi32;
	void*			mpvUnsaved;
	CChars			msz;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
};


//A field of a struct nothing is said of, which can't be saved.
class CPortableUnchecked : public CObject
{
CONSTRUCTABLE(CPortableUnchecked)
DESTRUCTABLE(CPortableUnchecked)
public:
	SPortableUnchecked	msUnchecked;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
};


//A float96, whose format depends on the build, which can't be saved.
class CPortableFloat96 : public CObject
{
CONSTRUCTABLE(CPortableFloat96)
DESTRUCTABLE(CPortableFloat96)
public:
	float128	mf96;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;
};


class CPortableThing : public CObject
{
CONSTRUCTABLE(CPortableThing)
DESTRUCTABLE(CPortableThing)
public:
	CPortablePart		mcPart;
	Ptr<CPortableLeaf>	mpLeaf;
	Ptr<CPortableThing>	mpNext;

	int					miInt;
	int					miNegative;
	int					maiInts[3];
	size				muiSize;
	size				muiNone;  //MAX_SIZE.
	size				mauiSizes[2];
	lsize				muiLarge;
	lsize				muiLargeNone;  //MAX_LSIZE.
	EPortablePlain		mePlain;
	EPortableSigned		meSigned;
	EPortableWide		meWide;
	EPortableByte		meByte;
	int32				mi32;
	int64				mi64;
	float32				mf32;
	bool				mb;
	CChars				msz;
	SPortableFixed		msFixed;
	SPortableSizes		msSizes;
	void*				mpvUnsaved;

	//What Save writes.
	int					miSaved;
	size				muiSaved;
	CArrayInt			maiSaved;
	CArrayPortableFace	masFaces;

	void	Init(void);
	void	Class(void) override;
	void	Free(void) override;

	bool	Save(CObjectWriter* pcFile) override;
	bool	Load(CObjectReader* pcFile) override;
};


#endif // __PORTABLE_STORE_TEST_CLASSES_H__

