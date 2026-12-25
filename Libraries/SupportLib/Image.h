#ifndef __IMAGE_H__
#define __IMAGE_H__
/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2009 Andrew Paterson

This file is part of The Codaphela Project: Codaphela SupportLib

Codaphela SupportLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela SupportLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela SupportLib.  If not, see <http://www.gnu.org/licenses/>.

libpng is Copyright Glenn Randers-Pehrson
zlib is Copyright Jean-loup Gailly and Mark Adler

** ------------------------------------------------------------------------ **/
#include "BaseLib/GeometricTypes.h"
#include "BaseLib/SizeVec2.h"
#include "BaseLib/IntVec2.h"
#include "BaseLib/UInt32Vec2.h"
#include "BaseLib/ArrayInt.h"
#include "StandardLib/Channels.h"
#include "StandardLib/Array.h"
#include "ImageChannel.h"
#include "Int32Rect.h"
#include "ImageColour.h"
#include "ColourFormat.h"


#define IMAGE_DATA_FLAGS_DONT_FREE	1
#define IMAGE_DATA_FLAGS_A8R8G8B8	4  //Standard 32 bit colour image which Colour functions will work on.
#define IMAGE_DATA_CHANGING			8
#define USE_DEFAULT_SIZE			0x80000000


struct SImageChangingDesc
{
	uint32	uiWidth;
	uint32	uiHeight;
};


class CImageCelBlitterCache;
//Design page: Docs/libraries/supportlib/images.md
class CImage : public CObject
{
friend class CImageCopier;
friend class CImageAccessor;
friend class CImageDivider;
CONSTRUCTABLE(CImage);
DESTRUCTABLE(CImage);
public:
	CChannels						mcChannels;
	SUInt32Vec2						msSize;
	SImageChangingDesc*				mpsImageChangingDesc;
	Ptr<CImageCelBlitterCache>		mpBlitterCache;  //The blitters that draw onto this image.  Not a clean place for it; another cache like it would need a better way to attach to images.
	uint64							muiChangeStamp;  //When its pixels, size or format last changed (GetChangeStamp).

public:
	void					Init(void);
	void					Init(uint32 uiWidth, uint32 uiHeight);
	void					Init(uint32 uiWidth, uint32 uiHeight, EPrimitiveType eType, EChannel eFirst, ...);
	void					Init(uint32 uiWidth, uint32 uiHeight, void* pvUserData, EPrimitiveType eType, EChannel eFirst, ...);
	void					Init(uint32 uiWidth, uint32 uiHeight, CImageChannelsSource* pcSource);
	void					Init(uint32 uiWidth, uint32 uiHeight, void* pvUserData, CImageChannelsSource* pcSource);
	void					Init(uint32 uiWidth, uint32 uiHeight, Ptr<CImage> pChannelsSource);
	void					Init(uint32 uiWidth, uint32 uiHeight, EColourFormat eFormat, EColourOrder eOrder, ERGBColourBits eColourBits, ERGBAlphaBits eAlphaBits);
	void					Init(uint32 uiWidth, uint32 uiHeight, CColourFormatHelper* pcHelper);
	void					Init(uint32 uiWidth, uint32 uiHeight, CArrayChannel* pasNewChannels);
	void					Init(Ptr<CImage> pChannelsSource);  //This only sets up channels and dimensions.
	void					Class(void) override;
	void					Free(void) override;

	void					ReInit(void);
	void					ReInit(uint32 uiWidth, uint32 uiHeight, EPrimitiveType eType, EChannel eFirst, ...);

	void					BeginChange(void);
	void					AddChannel(SChannel* psChannel);
	void					AddChannel(size iChannel, EPrimitiveType eType, bool bReverse = false);
	void					AddChannel(size iChannel, EPrimitiveType eType, char* szShortName, char* szLongName = NULL, bool bReverse = false);
	bool					AddChannel(Ptr<CImage> pSourceImage, size iChannel, EPrimitiveType eType);
	void					AddChannel(size iChannel1, size iChannel2, EPrimitiveType eType, bool bReverse = false);
	void					AddChannel(size iChannel1, size iChannel2, size iChannel3, EPrimitiveType eType, bool bReverse = false);
	void					AddChannel(size iChannel1, size iChannel2, size iChannel3, size iChannel4, EPrimitiveType eType, bool bReverse = false);
	void					AddChannels(CImageChannelsSource* pcSource);
	void					AddChannels(CArrayChannel* pasChannels);
	void					AddChannels(Ptr<CImage> pSourceChannels);
	bool					RemoveChannel(size iChannel);

	void					SetSize(uint32 uiWidth, uint32 uiHeight);
	uint32					GetHeight(void) const;
	uint32					GetWidth(void) const;
	uint32					GetImageHeight(void) const;
	uint32					GetImageWidth(void) const;
	void					ByteAlignChannels(void);
	bool					RenameChannel(size iOldName, size iNewName);
	bool					EndChange(void);
	bool					IsChanging(void) const;

	Ptr<CImageCelBlitterCache>	GetBlitterCache(void);

	void					Copy(Ptr<CImage> pSource);
	void					CopyIntoInitialised(Ptr<CImage> pSource);
	void					Black(void);
	void					White(void);

	void					SetData(void* pvData);
	void*					GetData(void);
	const void*				GetConstData(void) const;
	lsize					GetByteSize(void);
	CChannels*				GetChannels(void);
	CChannels*				GetChannelsToRead(void);
	void					Changed(void);
	uint64					GetChangeStamp(void) const;
	lsize					GetPixelSize(void) const;
	size					GetPixelByteStride(void) const;
	size					GetPixelBitStride(void) const;
	SSizeVec2				GetDimension(void) const;

	bool					IsSameFormat(Ptr<CImage> pOther);
	bool					IsValid(int x, int y);
	CChannel*				GetChannel(size iChannel);
	CChannel*				GetChannelAtIndex(size iIndex);
	void					GetAllChannels(CArraySize* paiChannels);
	void					GetAllChannels(CArrayChannel* pasChannels);
	EPrimitiveType			GetPrimitiveType(void);  //Returns PT_Undefined if more than one.
	void					GetAllPrimitiveTypes(CArrayInt* paiPrimitiveTypes);
	void					GetChannelsForType(EPrimitiveType eType, CArraySize* paiChannels);

	size					NumChannels(void) const;
	const char*				GetChannelLongName(size iChannel);
	const char*				GetChannelShortName(size iChannel);
	bool					HasChannel(size iChannel);
	bool					HasChannels(size iFirst, ...);

	CArrayChannelOffset*	GetChannelOffsets(void);

	EColourOrder			GetColourOrder(void);
	EColourFormat			GetColourFormat(void);
	ERGBColourBits			GetColourBits(void);
	ERGBAlphaBits			GetAlphaBits(void);

	void					SetChannelDebugNames(size iChannel);

	bool					Matches(CColourFormatHelper* pcHelper, bool bReverse = false);
	bool					Matches(CArrayChannel* pasChannels);

	void					Print(CChars* psz) override;
	void					Dump(void) override;

	bool					Load(CObjectReader* pcFile) override;

protected:
	void					PrivateInit(void);
	void					PrivateInit(uint32 uiWidth, uint32 uiHeight, void* pvUserData, EPrimitiveType eType, EChannel eFirst, va_list vaMarker);
	void					AddChannels(EPrimitiveType eType, EChannel eFirst, va_list vaMarker);
	void					CopySize(CImage* pcSource);
};


typedef CArray<CImage> CArrayImage;


#endif // __IMAGE_H__

