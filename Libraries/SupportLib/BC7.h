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

The BC7 encoder and decoder are Richard Geldreich, Jr.'s bc7enc.cpp and
bc7decomp.cpp, derived from bc7enc_rdo at b943862
(github.com/richgel999/bc7enc_rdo), which he offers under the MIT license or
in the public domain (Unlicense); taken as public domain.  With thanks to him.

** ------------------------------------------------------------------------ **/
#ifndef __BC7_H__
#define __BC7_H__
#include "BaseLib/PrimitiveTypes.h"


//A BC7 block's bytes: 4 by 4 texels.
#define BC7_BLOCK_BYTES		16
#define BC7_BLOCK_TEXELS	16

//Mode 1's (and 7's) two subset partitions.
#define BC7_MAX_PARTITIONS	64

//The most effort an encode takes (bc7enc's uber level).
#define BC7_MAX_EFFORT		4


//How a CBC7Encoder encodes a block (bc7enc's bc7enc_compress_block_params, without its rate-distortion options).
//
//Opaque blocks are encoded in mode 6 (one subset, 7 bit endpoints and 4 bit indices) or mode 1 (two subsets, one of
//iPartitions partitions, 6 bit endpoints and 3 bit indices), whichever has the less error.  Blocks with a texel not wholly
//opaque are encoded in mode 6, 5 (colour and alpha apart) or 7 (two subsets of 5 bit endpoints with alpha).
//
//Error is measured in red, green and blue evenly (linear: for normals and anything not a colour), or in luma and chroma,
//weighted towards luma (perceptual: for colours).
//
//An opaque block in mode 6 keeps its alpha too, as the 7 bits of each endpoint and the p bit it shares with red, green and
//blue: bc7enc picks the p bits for the colour alone, so about one opaque block in 13 decodes with alpha 254.  With
//bOpaqueAlpha (the default) mode 6's p bits are 1 for an opaque block, so it decodes with alpha 255, for a little less
//precision in its colour (TestBC7); without it every block is bc7enc's, byte for byte.
struct SBC7Settings
{
	uint32	uiModes;  //A bit for each mode that may be used (1 << 6 and so on); modes 1 and 6 for opaque blocks, 5, 6 and 7 for alpha.
	uint32	uiPartitions;  //How many of mode 1's partitions are tried, the most used first; 0 for no mode 1 (nor 7).
	uint32	auiWeights[4];  //Of the error in red, green, blue and alpha (in luma, red and blue chroma and alpha when perceptual).
	uint32	uiEffort;  //0 to BC7_MAX_EFFORT: how much more, past the first fit, is tried.  Each step is slower and better.
	bool	bPerceptual;  //Error in luma and chroma; else in red, green and blue.
	bool	bLeastSquares;  //Refit the endpoints by least squares; slightly slower and better.
	bool	bPartitionFilter;  //Skip the less used partitions unless the most used suggest them: up to 11% faster for about 0.08dB.
	bool	bOpaqueAlpha;  //An opaque block decodes with alpha 255 exactly (mode 6's p bits 1).

	void	Init(bool bPerceptual, uint32 uiEffort = 0);  //Every mode, every partition, least squares and the filter.
};


//The endpoints that best make one value of a channel from one interpolated index.
struct SBC7Endpoint
{
	uint16	uiError;
	uint8	uiLow;
	uint8	uiHigh;
};


struct SBC7Colour;
struct SBC7Float4;
struct SBC7CellParams;
struct SBC7CellResults;
struct SBC7BlockResults;


//Encodes 4 by 4 texels into a BC7 block.  Init works out its tables once, then any number of threads may encode with it
//at once, as Encode only reads them.  It holds about 7KB.
class CBC7Encoder
{
public:
	SBC7Endpoint	maasMode1Endpoints[256][2];  //[value][p bit]
	SBC7Endpoint	maaasMode7Endpoints[256][2][2];  //[value][high p bit][low p bit]
	float32			maafMode1Midpoints[64][2];
	float32			mafMode5Midpoints[128];
	float32			maafMode7Midpoints[32][2];

	void	Init(void);
	void	Kill(void);

	bool	Encode(uint8* puiBlock, uint8* puiRGBA, SBC7Settings* psSettings);
	void	EncodeTexels(uint8* puiBlocks, uint32* puiTexels, int iWidth, int iHeight, SBC7Settings* psSettings);

protected:
	uint64	PackMode1OneColour(SBC7CellParams* psParams, SBC7CellResults* psResults, uint32 r, uint32 g, uint32 b, uint8* puiSelectors);
	uint64	PackMode7OneColour(SBC7CellParams* psParams, SBC7CellResults* psResults, uint32 r, uint32 g, uint32 b, uint32 a, uint8* puiSelectors, uint32 uiTexels, SBC7Colour* psTexels);
	uint64	FindOptimalSolution(uint32 uiMode, SBC7Float4 xl, SBC7Float4 xh, SBC7CellParams* psParams, SBC7CellResults* psResults);
	uint64	CompressCell(uint32 uiMode, SBC7CellParams* psParams, SBC7CellResults* psResults, SBC7Settings* psSettings);
	void	EncodeAlphaMode5(SBC7Colour* psTexels, SBC7Settings* psSettings, SBC7CellParams* psParams, uint32 uiLowAlpha, uint32 uiHighAlpha, SBC7BlockResults* psResults5, uint64* puiMode5Error, uint64* puiMode5AlphaError);
	bool	EncodeHalves(uint32 uiMode, SBC7Colour* psTexels, uint32 uiPartition, SBC7Settings* psSettings, SBC7CellParams* psParams, uint64 uiBestError, SBC7BlockResults* psResults);
	void	EncodeAlphaBlock(uint8* puiBlock, SBC7Colour* psTexels, SBC7Settings* psSettings, SBC7CellParams* psParams);
	void	EncodeOpaqueBlock(uint8* puiBlock, SBC7Colour* psTexels, SBC7Settings* psSettings, SBC7CellParams* psParams);
};


bool	BC7Decode(uint8* puiRGBA, uint8* puiBlock);
void	BC7DecodeTexels(uint32* puiTexels, uint8* puiBlocks, int iWidth, int iHeight);
lsize	BC7BlocksBytes(int iWidth, int iHeight);


#endif // __BC7_H__

