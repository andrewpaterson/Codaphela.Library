/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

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
#ifndef __IMAGE_COLOUR_H__
#define __IMAGE_COLOUR_H__
#include "BaseLib/DataOnDisk.h"
#include "BaseLib/FloatHelper.h"
#include "StandardLib/Unknown.h"
#include "ImageChannel.h"


class CFileReader;
class CFileWriter;
class CArraySize;


#define MAX_IMAGE_COLOUR_BYTES 16


struct SImageColour
{
	uint8	c[MAX_IMAGE_COLOUR_BYTES];

	void	Zero(void);
	void	Full(void);
	bool	IsZero(size iDataSize);
	bool	Equals(SImageColour* psColour, size iDataSize);
	bool	Equals(void* pvColour, size iDataSize);
};


DATA_OF_FIXED_WIDTH(SImageColour, MAX_IMAGE_COLOUR_BYTES);


class CImageColour : public CUnknown
{
CONSTRUCTABLE(CImageColour);
public:
			void	Init(void);
			void	Kill(void) override;

	virtual float32	GetValue(EChannel eChannel) =0;
	virtual void	GetChannels(CArraySize* pai) =0;
};


//Need separate R, G and B colours also.
class CImageColourRGB : public CImageColour
{
CONSTRUCTABLE(CImageColourRGB);
public:
	float32	mfRed;
	float32	mfGreen;
	float32	mfBlue;

	void	Init(float32 r, float32 g, float32 b);

	float32	GetValue(EChannel eChannel) override;
	void	GetChannels(CArraySize* pai) override;

	bool	Load(CFileReader* pcFile) override;
	bool	Save(CFileWriter* pcFile) override;
};


class CImageColourARGB : public CImageColour
{
CONSTRUCTABLE(CImageColourARGB);
public:
	float32	mfAlpha;
	float32	mfRed;
	float32	mfGreen;
	float32	mfBlue;

	void	Init(float32 a, float32 r, float32 g, float32 b);
	void	Zero(void);

	float32	GetValue(EChannel eChannel) override;
	void	GetChannels(CArraySize* pai) override;

	bool	Load(CFileReader* pcFile) override;
	bool	Save(CFileWriter* pcFile) override;
};


class CImageColourOpacity : public CImageColour
{
CONSTRUCTABLE(CImageColourOpacity);
public:
	float32	mfOpacity;

	void	Init(float32 a);

	float32	GetValue(EChannel eChannel) override;
	void	GetChannels(CArraySize* pai) override;

	bool	Load(CFileReader* pcFile) override;
	bool	Save(CFileWriter* pcFile) override;
};


class CImageColourSpecular : public CImageColour
{
CONSTRUCTABLE(CImageColourSpecular);
public:
	float32	mfSpecular;

	void	Init(float32 s);

	float32	GetValue(EChannel eChannel) override;
	void	GetChannels(CArraySize* pai) override;

	bool	Load(CFileReader* pcFile) override;
	bool	Save(CFileWriter* pcFile) override;
};


class CImageColourNormal : public CImageColour
{
CONSTRUCTABLE(CImageColourNormal);
public:
	float32	mfX;
	float32	mfY;
	float32	mfZ;

	void	Init(float32 x, float32 y, float32 z);

	float32	GetValue(EChannel eChannel) override;
	void	GetChannels(CArraySize* pai) override;

	bool	Load(CFileReader* pcFile) override;
	bool	Save(CFileWriter* pcFile) override;
};


class CImageColourCombo2 : public CImageColour
{
CONSTRUCTABLE(CImageColourCombo2);
public:
	CImageColour*	mapcImageColours[2];

	//Can't have a '1' combo and more than 3 is getting silly (You can chain them if needed).
	void	Init(CImageColour* pc1, CImageColour* pc2);

	float32	GetValue(EChannel eChannel) override;
	void	GetChannels(CArraySize* pai) override;
};


#endif // __IMAGE_COLOUR_H__

