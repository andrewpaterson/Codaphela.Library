#include "BaseLib/ErrorTypes.h"
#include "StandardLib/ClassDefines.h"
#include "StandardLib/ObjectWriter.h"
#include "StandardLib/ObjectReader.h"
#include "PortableStoreTestClasses.h"


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPortableLeaf::Init(int iNumber, const char* szText)
{
	PreInit();
	miNumber = iNumber;
	mszText.Init(szText);
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPortableLeaf::Class(void)
{
	U_SInt(miNumber);
	U_String(mszText);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPortableLeaf::Free(void)
{
	mszText.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPortablePart::Init(void)
{
	PreInit();
	miCount = 0;
	muiLength = 0;
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPortablePart::Class(void)
{
	U_SInt(miCount);
	U_Size(muiLength);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPortablePart::Free(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPortablePlain::Init(void)
{
	PreInit();
	//noinspection DuplicatedCode: each test class sets and declares its own fields.
	miInt = 0;
	miNegative = 0;
	memset(maiInts, 0, sizeof(maiInts));
	muiUnsigned = 0;
	muiSize = 0;
	muiNone = MAX_SIZE;
	memset(mauiSizes, 0, sizeof(mauiSizes));
	muiLarge = 0;
	muiLargeNone = MAX_LSIZE;
	mePlain = PP_None;
	meSigned = PS_Zero;
	meWide = PW_Low;
	meByte = PB_Low;
	muiNamed = 0;
	muiNamedNone = MAX_SIZE;
	mi32 = 0;
	mpvUnsaved = NULL;
	msz.Init();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPortablePlain::Class(void)
{
	//noinspection DuplicatedCode: each test class sets and declares its own fields.
	U_SInt(miInt);
	U_SInt(miNegative);
	U_SIntArray(maiInts, 3);
	U_SUInt(muiUnsigned);
	U_Size(muiSize);
	U_Size(muiNone);
	U_SizeArray(mauiSizes, 2);
	U_LSize(muiLarge);
	U_LSize(muiLargeNone);
	U_Enum(mePlain);
	U_Enum(meSigned);
	U_Enum(meWide);
	U_Enum(meByte);
	U_EnumSize(muiNamed);
	U_EnumSize(muiNamedNone);
	U_Int32(mi32);
	U_Pointer(mpvUnsaved);
	U_String(msz);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPortablePlain::Free(void)
{
	msz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPortableThing::Init(void)
{
	PreInit();
	mcPart.Init();
	miInt = 0;
	miNegative = 0;
	memset(maiInts, 0, sizeof(maiInts));
	muiSize = 0;
	muiNone = MAX_SIZE;
	memset(mauiSizes, 0, sizeof(mauiSizes));
	muiLarge = 0;
	muiLargeNone = MAX_LSIZE;
	mePlain = PP_None;
	meSigned = PS_Zero;
	meWide = PW_Low;
	meByte = PB_Low;
	mi32 = 0;
	mi64 = 0;
	mf32 = 0.0f;
	mb = false;
	msz.Init();
	memset(&msFixed, 0, sizeof(SPortableFixed));
	memset(&msSizes, 0, sizeof(SPortableSizes));
	mpvUnsaved = NULL;
	miSaved = 0;
	muiSaved = 0;
	maiSaved.Init();
	masFaces.Init();
	PostInit();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPortableThing::Class(void)
{
	M_Embedded(mcPart);
	M_Pointer(mpLeaf);
	M_Pointer(mpNext);
	U_SInt(miInt);
	U_SInt(miNegative);
	U_SIntArray(maiInts, 3);
	U_Size(muiSize);
	U_Size(muiNone);
	U_SizeArray(mauiSizes, 2);
	U_LSize(muiLarge);
	U_LSize(muiLargeNone);
	U_Enum(mePlain);
	U_Enum(meSigned);
	U_Enum(meWide);
	U_Enum(meByte);
	U_Int32(mi32);
	U_Int64(mi64);
	U_Float32(mf32);
	U_Bool(mb);
	U_String(msz);
	U_Data(SPortableFixed, msFixed);
	U_Data(SPortableSizes, msSizes);
	U_Pointer(mpvUnsaved);
	U_Unknown(int, miSaved);
	U_Unknown(size, muiSaved);
	U_Unknown(CArrayInt, maiSaved);
	U_Unknown(CArrayPortableFace, masFaces);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CPortableThing::Free(void)
{
	masFaces.Kill();
	maiSaved.Kill();
	msz.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// What the class saves itself, each in the way the libraries' classes
// do: an int, a size, an array of ints and an array of structs of ints,
// the arrays as their memory is.
//
//////////////////////////////////////////////////////////////////////////
bool CPortableThing::Save(CObjectWriter* pcFile)
{
	ReturnOnFalse(pcFile->WriteSInt(miSaved));
	ReturnOnFalse(pcFile->WriteSize(muiSaved));
	ReturnOnFalse(maiSaved.WriteInts(pcFile));
	return masFaces.WriteInts(pcFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
bool CPortableThing::Load(CObjectReader* pcFile)
{
	ReturnOnFalse(pcFile->ReadSInt(&miSaved));
	ReturnOnFalse(pcFile->ReadSize(&muiSaved));
	ReturnOnFalse(maiSaved.ReadInts(pcFile));
	return masFaces.ReadInts(pcFile);
}

