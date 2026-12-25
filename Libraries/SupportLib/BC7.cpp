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
#include <math.h>
#include <string.h>
#include "BC7.h"


//The port keeps bc7enc's arithmetic step for step (its types, its order and its float roundings), so that it encodes
//every block as bc7enc does, byte for byte.  Left out: the rate-distortion and reduced-entropy options (mode 6's reduced
//endpoints, mode 1's biased p bits and their weights, which only help a following LZ compressor), forced selectors and
//forced alpha, and the decoder's SSE.


//A texel's red, green, blue and alpha.
struct SBC7Colour
{
	uint8	aui[4];
};


struct SBC7Float4
{
	float32	af[4];
};


//What one subset (or the whole block) is encoded with (bc7enc's color_cell_compressor_params).
struct SBC7CellParams
{
	uint32			uiTexels;
	SBC7Colour*		psTexels;
	uint32			uiSelectorWeights;
	const uint32*	puiSelectorWeights;
	SBC7Float4*		psSelectorWeightsX;
	uint32			uiCompBits;
	uint32			auiWeights[4];
	bool			bAlpha;
	bool			bPBits;
	bool			bSharedPBit;
	bool			bPerceptual;
	bool			bOpaqueAlpha;  //Mode 6's p bits 1, for a block with no alpha (bAlpha false), so that it decodes with alpha 255.
};


//The best a subset has been encoded with so far (color_cell_compressor_results).
struct SBC7CellResults
{
	uint64		uiBestError;
	SBC7Colour	sLow;
	SBC7Colour	sHigh;
	uint32		auiPBits[2];
	uint8*		puiSelectors;
	uint8*		puiSelectorsTemp;
};


//What a block is written from (bc7_optimization_results).
struct SBC7BlockResults
{
	uint32		uiMode;
	uint32		uiPartition;
	uint8		auiSelectors[16];
	uint8		auiAlphaSelectors[16];
	SBC7Colour	asLow[3];
	SBC7Colour	asHigh[3];
	uint32		aauiPBits[3][2];
	uint32		uiRotation;
	uint32		uiIndexSelector;
};


//The index a single colour is made from in mode 1, and in mode 7.
#define BC7_MODE1_OPTIMAL_INDEX		2
#define BC7_MODE7_OPTIMAL_INDEX		1


//BC7's interpolation weights, in 64ths, for 2, 3 and 4 bit indices.
static const uint32	gauiBC7Weights2[4] = { 0, 21, 43, 64 };
static const uint32	gauiBC7Weights3[8] = { 0, 9, 18, 27, 37, 46, 55, 64 };
static const uint32	gauiBC7Weights4[16] = { 0, 4, 9, 13, 17, 21, 26, 30, 34, 38, 43, 47, 51, 55, 60, 64 };
//For each weight w (of 64ths) used in a least squares fit: w * w, (1 - w) * w, (1 - w) * (1 - w) and w, w as a fraction..
static const float32	gafBC7Weights2x[4 * 4] = { 0.000000f, 0.000000f, 1.000000f, 0.000000f, 0.107666f, 0.220459f, 0.451416f, 0.328125f, 0.451416f, 0.220459f, 0.107666f, 0.671875f, 1.000000f, 0.000000f, 0.000000f, 1.000000f };
static const float32	gafBC7Weights3x[8 * 4] = { 0.000000f, 0.000000f, 1.000000f, 0.000000f, 0.019775f, 0.120850f, 0.738525f, 0.140625f, 0.079102f, 0.202148f, 0.516602f, 0.281250f, 0.177979f, 0.243896f, 0.334229f, 0.421875f, 0.334229f, 0.243896f, 0.177979f, 0.578125f, 0.516602f, 0.202148f,
	0.079102f, 0.718750f, 0.738525f, 0.120850f, 0.019775f, 0.859375f, 1.000000f, 0.000000f, 0.000000f, 1.000000f };
static const float32	gafBC7Weights4x[16 * 4] = { 0.000000f, 0.000000f, 1.000000f, 0.000000f, 0.003906f, 0.058594f, 0.878906f, 0.062500f, 0.019775f, 0.120850f, 0.738525f, 0.140625f, 0.041260f, 0.161865f, 0.635010f, 0.203125f, 0.070557f, 0.195068f, 0.539307f, 0.265625f, 0.107666f, 0.220459f,
	0.451416f, 0.328125f, 0.165039f, 0.241211f, 0.352539f, 0.406250f, 0.219727f, 0.249023f, 0.282227f, 0.468750f, 0.282227f, 0.249023f, 0.219727f, 0.531250f, 0.352539f, 0.241211f, 0.165039f, 0.593750f, 0.451416f, 0.220459f, 0.107666f, 0.671875f, 0.539307f, 0.195068f, 0.070557f, 0.734375f,
	0.635010f, 0.161865f, 0.041260f, 0.796875f, 0.738525f, 0.120850f, 0.019775f, 0.859375f, 0.878906f, 0.058594f, 0.003906f, 0.937500f, 1.000000f, 0.000000f, 0.000000f, 1.000000f };

static const uint8	gauiBC7Partition1[16] = { 0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0 };
static const uint8	gauiBC7Partition2[64 * 16] =
{
	0,0,1,1,0,0,1,1,0,0,1,1,0,0,1,1,		0,0,0,1,0,0,0,1,0,0,0,1,0,0,0,1,		0,1,1,1,0,1,1,1,0,1,1,1,0,1,1,1,		0,0,0,1,0,0,1,1,0,0,1,1,0,1,1,1,		0,0,0,0,0,0,0,1,0,0,0,1,0,0,1,1,		0,0,1,1,0,1,1,1,0,1,1,1,1,1,1,1,		0,0,0,1,0,0,1,1,0,1,1,1,1,1,1,1,		0,0,0,0,0,0,0,1,0,0,1,1,0,1,1,1,
	0,0,0,0,0,0,0,0,0,0,0,1,0,0,1,1,		0,0,1,1,0,1,1,1,1,1,1,1,1,1,1,1,		0,0,0,0,0,0,0,1,0,1,1,1,1,1,1,1,		0,0,0,0,0,0,0,0,0,0,0,1,0,1,1,1,		0,0,0,1,0,1,1,1,1,1,1,1,1,1,1,1,		0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,		0,0,0,0,1,1,1,1,1,1,1,1,1,1,1,1,		0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,
	0,0,0,0,1,0,0,0,1,1,1,0,1,1,1,1,		0,1,1,1,0,0,0,1,0,0,0,0,0,0,0,0,		0,0,0,0,0,0,0,0,1,0,0,0,1,1,1,0,		0,1,1,1,0,0,1,1,0,0,0,1,0,0,0,0,		0,0,1,1,0,0,0,1,0,0,0,0,0,0,0,0,		0,0,0,0,1,0,0,0,1,1,0,0,1,1,1,0,		0,0,0,0,0,0,0,0,1,0,0,0,1,1,0,0,		0,1,1,1,0,0,1,1,0,0,1,1,0,0,0,1,
	0,0,1,1,0,0,0,1,0,0,0,1,0,0,0,0,		0,0,0,0,1,0,0,0,1,0,0,0,1,1,0,0,		0,1,1,0,0,1,1,0,0,1,1,0,0,1,1,0,		0,0,1,1,0,1,1,0,0,1,1,0,1,1,0,0,		0,0,0,1,0,1,1,1,1,1,1,0,1,0,0,0,		0,0,0,0,1,1,1,1,1,1,1,1,0,0,0,0,		0,1,1,1,0,0,0,1,1,0,0,0,1,1,1,0,		0,0,1,1,1,0,0,1,1,0,0,1,1,1,0,0,
	0,1,0,1,0,1,0,1,0,1,0,1,0,1,0,1,		0,0,0,0,1,1,1,1,0,0,0,0,1,1,1,1,		0,1,0,1,1,0,1,0,0,1,0,1,1,0,1,0,		0,0,1,1,0,0,1,1,1,1,0,0,1,1,0,0,		0,0,1,1,1,1,0,0,0,0,1,1,1,1,0,0,		0,1,0,1,0,1,0,1,1,0,1,0,1,0,1,0,		0,1,1,0,1,0,0,1,0,1,1,0,1,0,0,1,		0,1,0,1,1,0,1,0,1,0,1,0,0,1,0,1,
	0,1,1,1,0,0,1,1,1,1,0,0,1,1,1,0,		0,0,0,1,0,0,1,1,1,1,0,0,1,0,0,0,		0,0,1,1,0,0,1,0,0,1,0,0,1,1,0,0,		0,0,1,1,1,0,1,1,1,1,0,1,1,1,0,0,		0,1,1,0,1,0,0,1,1,0,0,1,0,1,1,0,		0,0,1,1,1,1,0,0,1,1,0,0,0,0,1,1,		0,1,1,0,0,1,1,0,1,0,0,1,1,0,0,1,		0,0,0,0,0,1,1,0,0,1,1,0,0,0,0,0,
	0,1,0,0,1,1,1,0,0,1,0,0,0,0,0,0,		0,0,1,0,0,1,1,1,0,0,1,0,0,0,0,0,		0,0,0,0,0,0,1,0,0,1,1,1,0,0,1,0,		0,0,0,0,0,1,0,0,1,1,1,0,0,1,0,0,		0,1,1,0,1,1,0,0,1,0,0,1,0,0,1,1,		0,0,1,1,0,1,1,0,1,1,0,0,1,0,0,1,		0,1,1,0,0,0,1,1,1,0,0,1,1,1,0,0,		0,0,1,1,1,0,0,1,1,1,0,0,0,1,1,0,
	0,1,1,0,1,1,0,0,1,1,0,0,1,0,0,1,		0,1,1,0,0,0,1,1,0,0,1,1,1,0,0,1,		0,1,1,1,1,1,1,0,1,0,0,0,0,0,0,1,		0,0,0,1,1,0,0,0,1,1,1,0,0,1,1,1,		0,0,0,0,1,1,1,1,0,0,1,1,0,0,1,1,		0,0,1,1,0,0,1,1,1,1,1,1,0,0,0,0,		0,0,1,0,0,0,1,0,1,1,1,0,1,1,1,0,		0,1,0,0,0,1,0,0,0,1,1,1,0,1,1,1
};

static const uint8	gauiBC7Partition3[64 * 16] =
{
	0,0,1,1,0,0,1,1,0,2,2,1,2,2,2,2,		0,0,0,1,0,0,1,1,2,2,1,1,2,2,2,1,		0,0,0,0,2,0,0,1,2,2,1,1,2,2,1,1,		0,2,2,2,0,0,2,2,0,0,1,1,0,1,1,1,		0,0,0,0,0,0,0,0,1,1,2,2,1,1,2,2,		0,0,1,1,0,0,1,1,0,0,2,2,0,0,2,2,		0,0,2,2,0,0,2,2,1,1,1,1,1,1,1,1,		0,0,1,1,0,0,1,1,2,2,1,1,2,2,1,1,
	0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,		0,0,0,0,1,1,1,1,1,1,1,1,2,2,2,2,		0,0,0,0,1,1,1,1,2,2,2,2,2,2,2,2,		0,0,1,2,0,0,1,2,0,0,1,2,0,0,1,2,		0,1,1,2,0,1,1,2,0,1,1,2,0,1,1,2,		0,1,2,2,0,1,2,2,0,1,2,2,0,1,2,2,		0,0,1,1,0,1,1,2,1,1,2,2,1,2,2,2,		0,0,1,1,2,0,0,1,2,2,0,0,2,2,2,0,
	0,0,0,1,0,0,1,1,0,1,1,2,1,1,2,2,		0,1,1,1,0,0,1,1,2,0,0,1,2,2,0,0,		0,0,0,0,1,1,2,2,1,1,2,2,1,1,2,2,		0,0,2,2,0,0,2,2,0,0,2,2,1,1,1,1,		0,1,1,1,0,1,1,1,0,2,2,2,0,2,2,2,		0,0,0,1,0,0,0,1,2,2,2,1,2,2,2,1,		0,0,0,0,0,0,1,1,0,1,2,2,0,1,2,2,		0,0,0,0,1,1,0,0,2,2,1,0,2,2,1,0,
	0,1,2,2,0,1,2,2,0,0,1,1,0,0,0,0,		0,0,1,2,0,0,1,2,1,1,2,2,2,2,2,2,		0,1,1,0,1,2,2,1,1,2,2,1,0,1,1,0,		0,0,0,0,0,1,1,0,1,2,2,1,1,2,2,1,		0,0,2,2,1,1,0,2,1,1,0,2,0,0,2,2,		0,1,1,0,0,1,1,0,2,0,0,2,2,2,2,2,		0,0,1,1,0,1,2,2,0,1,2,2,0,0,1,1,		0,0,0,0,2,0,0,0,2,2,1,1,2,2,2,1,
	0,0,0,0,0,0,0,2,1,1,2,2,1,2,2,2,		0,2,2,2,0,0,2,2,0,0,1,2,0,0,1,1,		0,0,1,1,0,0,1,2,0,0,2,2,0,2,2,2,		0,1,2,0,0,1,2,0,0,1,2,0,0,1,2,0,		0,0,0,0,1,1,1,1,2,2,2,2,0,0,0,0,		0,1,2,0,1,2,0,1,2,0,1,2,0,1,2,0,		0,1,2,0,2,0,1,2,1,2,0,1,0,1,2,0,		0,0,1,1,2,2,0,0,1,1,2,2,0,0,1,1,
	0,0,1,1,1,1,2,2,2,2,0,0,0,0,1,1,		0,1,0,1,0,1,0,1,2,2,2,2,2,2,2,2,		0,0,0,0,0,0,0,0,2,1,2,1,2,1,2,1,		0,0,2,2,1,1,2,2,0,0,2,2,1,1,2,2,		0,0,2,2,0,0,1,1,0,0,2,2,0,0,1,1,		0,2,2,0,1,2,2,1,0,2,2,0,1,2,2,1,		0,1,0,1,2,2,2,2,2,2,2,2,0,1,0,1,		0,0,0,0,2,1,2,1,2,1,2,1,2,1,2,1,
	0,1,0,1,0,1,0,1,0,1,0,1,2,2,2,2,		0,2,2,2,0,1,1,1,0,2,2,2,0,1,1,1,		0,0,0,2,1,1,1,2,0,0,0,2,1,1,1,2,		0,0,0,0,2,1,1,2,2,1,1,2,2,1,1,2,		0,2,2,2,0,1,1,1,0,1,1,1,0,2,2,2,		0,0,0,2,1,1,1,2,1,1,1,2,0,0,0,2,		0,1,1,0,0,1,1,0,0,1,1,0,2,2,2,2,		0,0,0,0,0,0,0,0,2,1,1,2,2,1,1,2,
	0,1,1,0,0,1,1,0,2,2,2,2,2,2,2,2,		0,0,2,2,0,0,1,1,0,0,1,1,0,0,2,2,		0,0,2,2,1,1,2,2,1,1,2,2,0,0,2,2,		0,0,0,0,0,0,0,0,0,0,0,0,2,1,1,2,		0,0,0,2,0,0,0,1,0,0,0,2,0,0,0,1,		0,2,2,2,1,2,2,2,0,2,2,2,1,2,2,2,		0,1,0,1,2,2,2,2,2,2,2,2,2,2,2,2,		0,1,1,1,2,0,1,1,2,2,0,1,2,2,2,0,
};

static const uint8	gauiBC7AnchorThirdSubset1[64] =
{
	3, 3,15,15, 8, 3,15,15,		8, 8, 6, 6, 6, 5, 3, 3,		3, 3, 8,15, 3, 3, 6,10,		5, 8, 8, 6, 8, 5,15,15,		8,15, 3, 5, 6,10, 8,15,		15, 3,15, 5,15,15,15,15,		3,15, 5, 5, 5, 8, 5,10,		5,10, 8,13,15,12, 3, 3
};

static const uint8	gauiBC7AnchorThirdSubset2[64] =
{
	15, 8, 8, 3,15,15, 3, 8,		15,15,15,15,15,15,15, 8,		15, 8,15, 3,15, 8,15, 8,		3,15, 6,10,15,15,10, 8,		15, 3,15,10,10, 8, 9,10,		6,15, 8,15, 3, 6, 6, 8,		15, 3,15,15,15,15,15,15,		15,15,15,15, 3,15,15, 8
};

static const uint8	gauiBC7AnchorSecondSubset[64] = {	15,15,15,15,15,15,15,15,		15,15,15,15,15,15,15,15,		15, 2, 8, 2, 2, 8, 8,15,		2, 8, 2, 2, 8, 8, 2, 2,		15,15, 6, 8, 2, 8,15,15,		2, 8, 2, 2, 2,15,15, 6,		6, 2, 6, 8,15,15, 2, 2,		15,15,15,15,15, 2, 2,15 };

static const uint8	gauiBC7Subsets[8] = { 3, 2, 3, 2, 1, 1, 1, 2 };
static const uint8	gauiBC7PartitionBits[8] = { 4, 6, 6, 6, 0, 0, 0, 6 };
static const uint8	gauiBC7ColourIndexBits[8] = { 3, 3, 2, 2, 2, 2, 4, 2 };
static const uint8	gauiBC7AlphaIndexBits[8] = { 0, 0, 0, 0, 3, 2, 4, 2 };
static const uint8	gauiBC7HasPBits[8] = { 1, 1, 0, 1, 0, 0, 1, 1 };
static const uint8	gauiBC7SharedPBits[8] = { 0, 1, 0, 0, 0, 0, 0, 0 };
static const uint8	gauiBC7ColourPrecision[8] = { 4, 6, 5, 7, 5, 7, 7, 5 };
static const int8	gaiBC7AlphaPrecision[8] = { 0, 0, 0, 0, 6, 8, 7, 5 };


//Which of the most used partitions must be the best found for each of the next to be tried (bPartitionFilter): the
//first 14 in gauiBC7PartitionOrder are ranked, and the best of them says which others are worth trying.  A loss of about
//0.08dB, up to 11% faster.
static const uint32	gauiBC7PartitionPredictors[35] =
{
	MAX_UINT32,
	MAX_UINT32,
	MAX_UINT32,
	MAX_UINT32,
	MAX_UINT32,
	((uint32)1 << 1) | ((uint32)1 << 2) | ((uint32)1 << 8),
	((uint32)1 << 1) | ((uint32)1 << 3) | ((uint32)1 << 7),
	MAX_UINT32,
	MAX_UINT32,
	((uint32)1 << 2) | ((uint32)1 << 8) | ((uint32)1 << 16),
	((uint32)1 << 7) | ((uint32)1 << 3) | ((uint32)1 << 15),
	MAX_UINT32,
	((uint32)1 << 8) | ((uint32)1 << 14) | ((uint32)1 << 16),
	((uint32)1 << 7) | ((uint32)1 << 14) | ((uint32)1 << 15),
	MAX_UINT32,
	MAX_UINT32,
	MAX_UINT32,
	MAX_UINT32,
	((uint32)1 << 14) | ((uint32)1 << 15),
	((uint32)1 << 16) | ((uint32)1 << 22) | ((uint32)1 << 14),
	((uint32)1 << 17) | ((uint32)1 << 24) | ((uint32)1 << 14),
	((uint32)1 << 2) | ((uint32)1 << 14) | ((uint32)1 << 15) | ((uint32)1 << 1),
	MAX_UINT32,
	((uint32)1 << 1) | ((uint32)1 << 3) | ((uint32)1 << 14) | ((uint32)1 << 16) | ((uint32)1 << 22),
	MAX_UINT32,
	((uint32)1 << 1) | ((uint32)1 << 2) | ((uint32)1 << 15) | ((uint32)1 << 17) | ((uint32)1 << 24),
	((uint32)1 << 1) | ((uint32)1 << 3) | ((uint32)1 << 22),
	MAX_UINT32,
	MAX_UINT32,
	MAX_UINT32,
	((uint32)1 << 14) | ((uint32)1 << 15) | ((uint32)1 << 16) | ((uint32)1 << 17),
	MAX_UINT32,
	MAX_UINT32,
	((uint32)1 << 1) | ((uint32)1 << 2) | ((uint32)1 << 3) | ((uint32)1 << 27) | ((uint32)1 << 4) | ((uint32)1 << 24),
	((uint32)1 << 14) | ((uint32)1 << 15) | ((uint32)1 << 16) | ((uint32)1 << 11) | ((uint32)1 << 17) | ((uint32)1 << 27)
};


//Mode 1's partitions, the most used (across a large set of images) first, so trying fewer loses little.  The checkerboard,
//34, must be at 34.
static const uint8	gauiBC7PartitionOrder[64] =
{
	1 - 1, 14 - 1, 2 - 1, 3 - 1, 16 - 1, 15 - 1, 11 - 1, 17 - 1,
	4 - 1, 24 - 1, 27 - 1, 7 - 1, 8 - 1, 22 - 1, 20 - 1, 30 - 1,
	9 - 1, 5 - 1, 10 - 1, 21 - 1, 6 - 1, 32 - 1, 23 - 1, 18 - 1,
	19 - 1, 12 - 1, 13 - 1, 31 - 1, 25 - 1, 26 - 1, 29 - 1, 28 - 1,
	33 - 1, 34 - 1, 35 - 1, 46 - 1, 47 - 1, 52 - 1, 50 - 1, 51 - 1,
	49 - 1, 39 - 1, 40 - 1, 38 - 1, 54 - 1, 53 - 1, 55 - 1, 37 - 1,
	58 - 1, 59 - 1, 56 - 1, 42 - 1, 41 - 1, 43 - 1, 44 - 1, 60 - 1,
	45 - 1, 57 - 1, 48 - 1, 36 - 1, 61 - 1, 64 - 1, 63 - 1, 62 - 1
};

//////////////////////////////////////////////////////////////////////////
//
// Small helpers.
//
//////////////////////////////////////////////////////////////////////////
static inline int32 BC7ClampInt(int32 iValue, int32 iLow, int32 iHigh) { if (iValue < iLow) iValue = iLow; else if (iValue > iHigh) iValue = iHigh; return iValue; }
static inline float32 BC7ClampFloat(float32 fValue, float32 fLow, float32 fHigh) { if (fValue < fLow) fValue = fLow; else if (fValue > fHigh) fValue = fHigh; return fValue; }
static inline float32 BC7Saturate(float32 fValue) { return BC7ClampFloat(fValue, 0, 1.0f); }
static inline uint32 BC7MinUint(uint32 a, uint32 b) { return (a < b) ? a : b; }
static inline uint32 BC7MaxUint(uint32 a, uint32 b) { return (a > b) ? a : b; }
static inline float32 BC7MinFloat(float32 a, float32 b) { return (a < b) ? a : b; }
static inline float32 BC7MaxFloat(float32 a, float32 b) { return (a > b) ? a : b; }
static inline int32 BC7SquareInt(int32 i) { return i * i; }
static inline float32 BC7SquareFloat(float32 f) { return f * f; }
static inline int32 BC7Abs(int32 i) { return (i < 0) ? -i : i; }


//bc7enc weighs each mode's error by a float (always 1 here), which rounds an error past 2^24 to a float's precision.  Kept,
//so that a close choice between modes is the same as bc7enc's.
static inline uint64 BC7RoundError(uint64 uiError) { return (uint64)((float32)uiError + 0.5f); }


static inline void BC7SetColourClamped(SBC7Colour* psColour, int32 r, int32 g, int32 b, int32 a) { psColour->aui[0] = (uint8)BC7ClampInt(r, 0, 255); psColour->aui[1] = (uint8)BC7ClampInt(g, 0, 255); psColour->aui[2] = (uint8)BC7ClampInt(b, 0, 255); psColour->aui[3] = (uint8)BC7ClampInt(a, 0, 255); }
static inline void BC7SetColour(SBC7Colour* psColour, int32 r, int32 g, int32 b, int32 a) { psColour->aui[0] = (uint8)r; psColour->aui[1] = (uint8)g; psColour->aui[2] = (uint8)b; psColour->aui[3] = (uint8)a; }
static inline bool BC7ColoursDiffer(SBC7Colour* ps1, SBC7Colour* ps2) { return (ps1->aui[0] != ps2->aui[0]) || (ps1->aui[1] != ps2->aui[1]) || (ps1->aui[2] != ps2->aui[2]) || (ps1->aui[3] != ps2->aui[3]); }

static inline void BC7Float4SetScalar(SBC7Float4* ps, float32 f) { ps->af[0] = f; ps->af[1] = f; ps->af[2] = f; ps->af[3] = f; }
static inline void BC7Float4Set(SBC7Float4* ps, float32 x, float32 y, float32 z, float32 w) { ps->af[0] = x; ps->af[1] = y; ps->af[2] = z; ps->af[3] = w; }
static inline void BC7Float4SaturateInPlace(SBC7Float4* ps) { ps->af[0] = BC7Saturate(ps->af[0]); ps->af[1] = BC7Saturate(ps->af[1]); ps->af[2] = BC7Saturate(ps->af[2]); ps->af[3] = BC7Saturate(ps->af[3]); }
static inline SBC7Float4 BC7Float4Saturate(SBC7Float4* ps) { SBC7Float4 s; s.af[0] = BC7Saturate(ps->af[0]); s.af[1] = BC7Saturate(ps->af[1]); s.af[2] = BC7Saturate(ps->af[2]); s.af[3] = BC7Saturate(ps->af[3]); return s; }
static inline SBC7Float4 BC7Float4FromColour(SBC7Colour* psColour) { SBC7Float4 s; BC7Float4Set(&s, psColour->aui[0], psColour->aui[1], psColour->aui[2], psColour->aui[3]); return s; }
static inline SBC7Float4 BC7Float4Add(SBC7Float4* ps1, SBC7Float4* ps2) { SBC7Float4 s; BC7Float4Set(&s, ps1->af[0] + ps2->af[0], ps1->af[1] + ps2->af[1], ps1->af[2] + ps2->af[2], ps1->af[3] + ps2->af[3]); return s; }
static inline SBC7Float4 BC7Float4Subtract(SBC7Float4* ps1, SBC7Float4* ps2) { SBC7Float4 s; BC7Float4Set(&s, ps1->af[0] - ps2->af[0], ps1->af[1] - ps2->af[1], ps1->af[2] - ps2->af[2], ps1->af[3] - ps2->af[3]); return s; }
static inline float32 BC7Float4Dot(SBC7Float4* ps1, SBC7Float4* ps2) { return ps1->af[0] * ps2->af[0] + ps1->af[1] * ps2->af[1] + ps1->af[2] * ps2->af[2] + ps1->af[3] * ps2->af[3]; }
static inline SBC7Float4 BC7Float4Multiply(SBC7Float4* ps, float32 f) { SBC7Float4 s; BC7Float4Set(&s, ps->af[0] * f, ps->af[1] * f, ps->af[2] * f, ps->af[3] * f); return s; }
static inline void BC7Float4NormaliseInPlace(SBC7Float4* ps) { float32 f = ps->af[0] * ps->af[0] + ps->af[1] * ps->af[1] + ps->af[2] * ps->af[2] + ps->af[3] * ps->af[3]; if (f != 0.0f) { f = 1.0f / sqrtf(f); ps->af[0] *= f; ps->af[1] *= f; ps->af[2] *= f; ps->af[3] *= f; } }


//////////////////////////////////////////////////////////////////////////
//
// Every mode, every partition, least squares and the partition filter,
// and the error's weights for colour (perceptual) or not.
//
//////////////////////////////////////////////////////////////////////////
void SBC7Settings::Init(bool bPerceptual, uint32 uiEffort)
{
	uiModes = MAX_UINT32;
	uiPartitions = BC7_MAX_PARTITIONS;
	this->uiEffort = uiEffort;
	bLeastSquares = true;
	bPartitionFilter = true;
	bOpaqueAlpha = true;
	this->bPerceptual = bPerceptual;
	if (bPerceptual)
	{
		auiWeights[0] = 128;
		auiWeights[1] = 64;
		auiWeights[2] = 16;
		auiWeights[3] = 32;
	}
	else
	{
		auiWeights[0] = 1;
		auiWeights[1] = 1;
		auiWeights[2] = 1;
		auiWeights[3] = 1;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The midpoints between the values of an endpoint of uiBits bits and a p bit,
// for each p bit.
//
//////////////////////////////////////////////////////////////////////////
static void BC7PBitMidpoints(float32 (*paafMidpoints)[2], uint32 uiBits)
{
	uint32		p;
	uint32		i;
	uint32		uiValues;
	uint32		uiShift;
	uint32		uiLow;
	uint32		uiHigh;
	float32		fLow;
	float32		fHigh;

	uiValues = 1 << uiBits;
	uiShift = 7 - uiBits;
	for (p = 0; p < 2; p++)
	{
		for (i = 0; i < uiValues; i++)
		{
			uiLow = ((i << 1) | p) << uiShift;
			uiLow |= (uiLow >> (uiBits + 1));
			fLow = uiLow / 255.0f;

			uiHigh = ((BC7MinUint(uiValues - 1, (i + 1)) << 1) | p) << uiShift;
			uiHigh |= (uiHigh >> (uiBits + 1));
			fHigh = uiHigh / 255.0f;

			if (i == uiValues - 1)
			{
				paafMidpoints[i][p] = 1.0f;
			}
			else
			{
				paafMidpoints[i][p] = (fLow + fHigh) / 2.0f;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The midpoints between a mode's quantised endpoint values, and for each
// value of a channel the endpoints whose interpolation by mode 1's (and
// mode 7's) middle index is nearest it (bc7enc_compress_block_init).
//
//////////////////////////////////////////////////////////////////////////
void CBC7Encoder::Init(void)
{
	uint32			i;
	uint32			uiLow;
	uint32			uiHigh;
	uint32			l;
	uint32			h;
	uint32			hp;
	uint32			lp;
	float32			fLow;
	float32			fHigh;
	int32			c;
	int32			k;
	int32			iError;
	SBC7Endpoint	sBest;

	BC7PBitMidpoints(maafMode7Midpoints, 5);
	BC7PBitMidpoints(maafMode1Midpoints, 6);

	//Mode 5's.
	for (i = 0; i < 128; i++)
	{
		uiLow = (i << 1);
		uiLow |= (uiLow >> 7);
		fLow = uiLow / 255.0f;

		uiHigh = BC7MinUint(127, i + 1) << 1;
		uiHigh |= (uiHigh >> 7);
		fHigh = uiHigh / 255.0f;

		if (i == 127)
		{
			mafMode5Midpoints[i] = 1.0f;
		}
		else
		{
			mafMode5Midpoints[i] = (fLow + fHigh) / 2.0f;
		}
	}

	//Mode 1's single colours.
	for (c = 0; c < 256; c++)
	{
		for (lp = 0; lp < 2; lp++)
		{
			sBest.uiError = MAX_UINT16;
			sBest.uiLow = 0;
			sBest.uiHigh = 0;
			for (l = 0; l < 64; l++)
			{
				uiLow = ((l << 1) | lp) << 1;
				uiLow |= (uiLow >> 7);
				for (h = 0; h < 64; h++)
				{
					uiHigh = ((h << 1) | lp) << 1;
					uiHigh |= (uiHigh >> 7);
					k = (uiLow * (64 - gauiBC7Weights3[BC7_MODE1_OPTIMAL_INDEX]) + uiHigh * gauiBC7Weights3[BC7_MODE1_OPTIMAL_INDEX] + 32) >> 6;
					iError = (k - c) * (k - c);
					if (iError < sBest.uiError)
					{
						sBest.uiError = (uint16)iError;
						sBest.uiLow = (uint8)l;
						sBest.uiHigh = (uint8)h;
					}
				}
			}
			maasMode1Endpoints[c][lp] = sBest;
		}
	}

	//Mode 7's single colours: 5 bit endpoints with a p bit each, 2 bit indices.
	for (c = 0; c < 256; c++)
	{
		for (hp = 0; hp < 2; hp++)
		{
			for (lp = 0; lp < 2; lp++)
			{
				sBest.uiError = MAX_UINT16;
				sBest.uiLow = 0;
				sBest.uiHigh = 0;

				for (l = 0; l < 32; l++)
				{
					uiLow = ((l << 1) | lp) << 2;
					uiLow |= (uiLow >> 6);

					for (h = 0; h < 32; h++)
					{
						uiHigh = ((h << 1) | hp) << 2;
						uiHigh |= (uiHigh >> 6);

						k = (uiLow * (64 - gauiBC7Weights2[BC7_MODE7_OPTIMAL_INDEX]) + uiHigh * gauiBC7Weights2[BC7_MODE7_OPTIMAL_INDEX] + 32) >> 6;

						iError = (k - c) * (k - c);
						if (iError < sBest.uiError)
						{
							sBest.uiError = (uint16)iError;
							sBest.uiLow = (uint8)l;
							sBest.uiHigh = (uint8)h;
						}
					}
				}

				maaasMode7Endpoints[c][hp][lp] = sBest;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CBC7Encoder::Kill(void)
{
}


//////////////////////////////////////////////////////////////////////////
//
// The endpoints that fit uiTexels texels best for their selectors, by
// least squares (the normal equations, expanded and simplified).  A
// channel whose fit falls outside 0 to 255 and whose texels are all one
// value is that value.
//
//////////////////////////////////////////////////////////////////////////
static void BC7LeastSquaresRGBA(uint32 uiTexels, uint8* puiSelectors, SBC7Float4* psSelectorWeights, SBC7Float4* psLow, SBC7Float4* psHigh, SBC7Colour* psTexels)
{
	float32	z00, z01, z10, z11;
	float32	q00_r, q10_r, t_r;
	float32	q00_g, q10_g, t_g;
	float32	q00_b, q10_b, t_b;
	float32	q00_a, q10_a, t_a;
	float32	w;
	float32	fDet;
	float32	iz00, iz01, iz10, iz11;
	uint32	i;
	uint32	c;
	uint32	uiSelector;
	uint32	uiLowest;
	uint32	uiHighest;

	z00 = 0.0f; z01 = 0.0f; z10 = 0.0f; z11 = 0.0f;
	q00_r = 0.0f; q10_r = 0.0f; t_r = 0.0f;
	q00_g = 0.0f; q10_g = 0.0f; t_g = 0.0f;
	q00_b = 0.0f; q10_b = 0.0f; t_b = 0.0f;
	q00_a = 0.0f; q10_a = 0.0f; t_a = 0.0f;
	for (i = 0; i < uiTexels; i++)
	{
		uiSelector = puiSelectors[i];
		z00 += psSelectorWeights[uiSelector].af[0];
		z10 += psSelectorWeights[uiSelector].af[1];
		z11 += psSelectorWeights[uiSelector].af[2];
		w = psSelectorWeights[uiSelector].af[3];
		q00_r += w * psTexels[i].aui[0]; t_r += psTexels[i].aui[0];
		q00_g += w * psTexels[i].aui[1]; t_g += psTexels[i].aui[1];
		q00_b += w * psTexels[i].aui[2]; t_b += psTexels[i].aui[2];
		q00_a += w * psTexels[i].aui[3]; t_a += psTexels[i].aui[3];
	}

	q10_r = t_r - q00_r;
	q10_g = t_g - q00_g;
	q10_b = t_b - q00_b;
	q10_a = t_a - q00_a;

	z01 = z10;

	fDet = z00 * z11 - z01 * z10;
	if (fDet != 0.0f)
	{
		fDet = 1.0f / fDet;
	}

	iz00 = z11 * fDet;
	iz01 = -z01 * fDet;
	iz10 = -z10 * fDet;
	iz11 = z00 * fDet;

	psLow->af[0] = (float32)(iz00 * q00_r + iz01 * q10_r); psHigh->af[0] = (float32)(iz10 * q00_r + iz11 * q10_r);
	psLow->af[1] = (float32)(iz00 * q00_g + iz01 * q10_g); psHigh->af[1] = (float32)(iz10 * q00_g + iz11 * q10_g);
	psLow->af[2] = (float32)(iz00 * q00_b + iz01 * q10_b); psHigh->af[2] = (float32)(iz10 * q00_b + iz11 * q10_b);
	psLow->af[3] = (float32)(iz00 * q00_a + iz01 * q10_a); psHigh->af[3] = (float32)(iz10 * q00_a + iz11 * q10_a);

	for (c = 0; c < 4; c++)
	{
		if ((psLow->af[c] < 0.0f) || (psHigh->af[c] > 255.0f))
		{
			uiLowest = MAX_UINT32;
			uiHighest = 0;
			for (i = 0; i < uiTexels; i++)
			{
				uiLowest = BC7MinUint(uiLowest, psTexels[i].aui[c]);
				uiHighest = BC7MaxUint(uiHighest, psTexels[i].aui[c]);
			}

			if (uiLowest == uiHighest)
			{
				psLow->af[c] = (float32)uiLowest;
				psHigh->af[c] = (float32)uiHighest;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// As BC7LeastSquaresRGBA, with alpha always 255.
//
//////////////////////////////////////////////////////////////////////////
static void BC7LeastSquaresRGB(uint32 uiTexels, uint8* puiSelectors, SBC7Float4* psSelectorWeights, SBC7Float4* psLow, SBC7Float4* psHigh, SBC7Colour* psTexels)
{
	float32	z00, z01, z10, z11;
	float32	q00_r, q10_r, t_r;
	float32	q00_g, q10_g, t_g;
	float32	q00_b, q10_b, t_b;
	float32	w;
	float32	fDet;
	float32	iz00, iz01, iz10, iz11;
	uint32	i;
	uint32	c;
	uint32	uiSelector;
	uint32	uiLowest;
	uint32	uiHighest;

	z00 = 0.0f; z01 = 0.0f; z10 = 0.0f; z11 = 0.0f;
	q00_r = 0.0f; q10_r = 0.0f; t_r = 0.0f;
	q00_g = 0.0f; q10_g = 0.0f; t_g = 0.0f;
	q00_b = 0.0f; q10_b = 0.0f; t_b = 0.0f;
	for (i = 0; i < uiTexels; i++)
	{
		uiSelector = puiSelectors[i];
		z00 += psSelectorWeights[uiSelector].af[0];
		z10 += psSelectorWeights[uiSelector].af[1];
		z11 += psSelectorWeights[uiSelector].af[2];
		w = psSelectorWeights[uiSelector].af[3];
		q00_r += w * psTexels[i].aui[0]; t_r += psTexels[i].aui[0];
		q00_g += w * psTexels[i].aui[1]; t_g += psTexels[i].aui[1];
		q00_b += w * psTexels[i].aui[2]; t_b += psTexels[i].aui[2];
	}

	q10_r = t_r - q00_r;
	q10_g = t_g - q00_g;
	q10_b = t_b - q00_b;

	z01 = z10;

	fDet = z00 * z11 - z01 * z10;
	if (fDet != 0.0f)
	{
		fDet = 1.0f / fDet;
	}

	iz00 = z11 * fDet;
	iz01 = -z01 * fDet;
	iz10 = -z10 * fDet;
	iz11 = z00 * fDet;

	psLow->af[0] = (float32)(iz00 * q00_r + iz01 * q10_r); psHigh->af[0] = (float32)(iz10 * q00_r + iz11 * q10_r);
	psLow->af[1] = (float32)(iz00 * q00_g + iz01 * q10_g); psHigh->af[1] = (float32)(iz10 * q00_g + iz11 * q10_g);
	psLow->af[2] = (float32)(iz00 * q00_b + iz01 * q10_b); psHigh->af[2] = (float32)(iz10 * q00_b + iz11 * q10_b);
	psLow->af[3] = 255.0f; psHigh->af[3] = 255.0f;

	for (c = 0; c < 3; c++)
	{
		if ((psLow->af[c] < 0.0f) || (psHigh->af[c] > 255.0f))
		{
			uiLowest = MAX_UINT32;
			uiHighest = 0;
			for (i = 0; i < uiTexels; i++)
			{
				uiLowest = BC7MinUint(uiLowest, psTexels[i].aui[c]);
				uiHighest = BC7MaxUint(uiHighest, psTexels[i].aui[c]);
			}

			if (uiLowest == uiHighest)
			{
				psLow->af[c] = (float32)uiLowest;
				psHigh->af[c] = (float32)uiHighest;
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// As BC7LeastSquaresRGBA, for alpha alone.
//
//////////////////////////////////////////////////////////////////////////
static void BC7LeastSquaresAlpha(uint32 uiTexels, uint8* puiSelectors, SBC7Float4* psSelectorWeights, float32* pfLow, float32* pfHigh, SBC7Colour* psTexels)
{
	float32	z00, z01, z10, z11;
	float32	q00_a, q10_a, t_a;
	float32	w;
	float32	fDet;
	float32	iz00, iz01, iz10, iz11;
	uint32	i;
	uint32	uiSelector;
	uint32	uiLowest;
	uint32	uiHighest;

	z00 = 0.0f; z01 = 0.0f; z10 = 0.0f; z11 = 0.0f;
	q00_a = 0.0f; q10_a = 0.0f; t_a = 0.0f;
	for (i = 0; i < uiTexels; i++)
	{
		uiSelector = puiSelectors[i];

		z00 += psSelectorWeights[uiSelector].af[0];
		z10 += psSelectorWeights[uiSelector].af[1];
		z11 += psSelectorWeights[uiSelector].af[2];

		w = psSelectorWeights[uiSelector].af[3];

		q00_a += w * psTexels[i].aui[3]; t_a += psTexels[i].aui[3];
	}

	q10_a = t_a - q00_a;

	z01 = z10;

	fDet = z00 * z11 - z01 * z10;
	if (fDet != 0.0f)
	{
		fDet = 1.0f / fDet;
	}

	iz00 = z11 * fDet;
	iz01 = -z01 * fDet;
	iz10 = -z10 * fDet;
	iz11 = z00 * fDet;

	*pfLow = (float32)(iz00 * q00_a + iz01 * q10_a); *pfHigh = (float32)(iz10 * q00_a + iz11 * q10_a);

	if ((*pfLow < 0.0f) || (*pfHigh > 255.0f))
	{
		uiLowest = MAX_UINT32;
		uiHighest = 0;
		for (i = 0; i < uiTexels; i++)
		{
			uiLowest = BC7MinUint(uiLowest, psTexels[i].aui[3]);
			uiHighest = BC7MaxUint(uiHighest, psTexels[i].aui[3]);
		}

		if (uiLowest == uiHighest)
		{
			*pfLow = (float32)uiLowest;
			*pfHigh = (float32)uiHighest;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A quantised endpoint (with its p bit) widened to 8 bits a channel.
//
//////////////////////////////////////////////////////////////////////////
static inline SBC7Colour BC7ScaleColour(SBC7Colour* psColour, SBC7CellParams* psParams)
{
	SBC7Colour	sResult;
	uint32		n;
	uint32		i;
	uint32		v;

	n = psParams->uiCompBits + (psParams->bPBits ? 1 : 0);

	for (i = 0; i < 4; i++)
	{
		v = (uint32)psColour->aui[i] << (8 - n);
		v |= (v >> n);
		sResult.aui[i] = (uint8)(v);
	}

	return sResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The weighted squared distance between two colours' red, green and
// blue, or between their luma and chroma (an integer YCbCr) when
// perceptual.
//
//////////////////////////////////////////////////////////////////////////
static inline uint64 BC7ColourDistanceRGB(SBC7Colour* ps1, SBC7Colour* ps2, bool bPerceptual, uint32* puiWeights)
{
	int32	dr;
	int32	dg;
	int32	db;
	int32	l1;
	int32	cr1;
	int32	cb1;
	int32	l2;
	int32	cr2;
	int32	cb2;

	if (bPerceptual)
	{
		l1 = (int32)ps1->aui[0] * 109 + (int32)ps1->aui[1] * 366 + (int32)ps1->aui[2] * 37;
		cr1 = ((int32)ps1->aui[0] << 9) - l1;
		cb1 = ((int32)ps1->aui[2] << 9) - l1;
		l2 = (int32)ps2->aui[0] * 109 + (int32)ps2->aui[1] * 366 + (int32)ps2->aui[2] * 37;
		cr2 = ((int32)ps2->aui[0] << 9) - l2;
		cb2 = ((int32)ps2->aui[2] << 9) - l2;
		dr = (l1 - l2) >> 8;
		dg = (cr1 - cr2) >> 8;
		db = (cb1 - cb2) >> 8;
	}
	else
	{
		dr = (int32)ps1->aui[0] - (int32)ps2->aui[0];
		dg = (int32)ps1->aui[1] - (int32)ps2->aui[1];
		db = (int32)ps1->aui[2] - (int32)ps2->aui[2];
	}

	return puiWeights[0] * (uint32)(dr * dr) + puiWeights[1] * (uint32)(dg * dg) + puiWeights[2] * (uint32)(db * db);
}


//////////////////////////////////////////////////////////////////////////
//
// As BC7ColourDistanceRGB, with alpha's.
//
//////////////////////////////////////////////////////////////////////////
static inline uint64 BC7ColourDistanceRGBA(SBC7Colour* ps1, SBC7Colour* ps2, bool bPerceptual, uint32* puiWeights)
{
	int32	da;

	da = (int32)ps1->aui[3] - (int32)ps2->aui[3];
	return BC7ColourDistanceRGB(ps1, ps2, bPerceptual, puiWeights) + (puiWeights[3] * (uint32)(da * da));
}


//////////////////////////////////////////////////////////////////////////
//
// A subset as the single colour r, g, b in mode 1, from the table of
// best endpoints for each value; every selector the middle index.
//
//////////////////////////////////////////////////////////////////////////
uint64 CBC7Encoder::PackMode1OneColour(SBC7CellParams* psParams, SBC7CellResults* psResults, uint32 r, uint32 g, uint32 b, uint8* puiSelectors)
{
	uint32			uiBestError;
	uint32			uiBestP;
	uint32			p;
	uint32			uiError;
	SBC7Endpoint*	psRed;
	SBC7Endpoint*	psGreen;
	SBC7Endpoint*	psBlue;
	SBC7Colour		sColour;
	uint32			i;
	uint32			uiLow;
	uint32			uiHigh;
	uint64			uiTotalError;

	uiBestError = MAX_UINT32;
	uiBestP = 0;

	for (p = 0; p < 2; p++)
	{
		uiError = maasMode1Endpoints[r][p].uiError + maasMode1Endpoints[g][p].uiError + maasMode1Endpoints[b][p].uiError;
		if (uiError < uiBestError)
		{
			uiBestError = uiError;
			uiBestP = p;
			if (!uiBestError)
			{
				break;
			}
		}
	}

	psRed = &maasMode1Endpoints[r][uiBestP];
	psGreen = &maasMode1Endpoints[g][uiBestP];
	psBlue = &maasMode1Endpoints[b][uiBestP];

	BC7SetColour(&psResults->sLow, psRed->uiLow, psGreen->uiLow, psBlue->uiLow, 0);
	BC7SetColour(&psResults->sHigh, psRed->uiHigh, psGreen->uiHigh, psBlue->uiHigh, 0);
	psResults->auiPBits[0] = uiBestP;
	psResults->auiPBits[1] = 0;

	memset(puiSelectors, BC7_MODE1_OPTIMAL_INDEX, psParams->uiTexels);

	for (i = 0; i < 3; i++)
	{
		uiLow = ((psResults->sLow.aui[i] << 1) | psResults->auiPBits[0]) << 1;
		uiLow |= (uiLow >> 7);

		uiHigh = ((psResults->sHigh.aui[i] << 1) | psResults->auiPBits[0]) << 1;
		uiHigh |= (uiHigh >> 7);

		sColour.aui[i] = (uint8)((uiLow * (64 - gauiBC7Weights3[BC7_MODE1_OPTIMAL_INDEX]) + uiHigh * gauiBC7Weights3[BC7_MODE1_OPTIMAL_INDEX] + 32) >> 6);
	}
	sColour.aui[3] = 255;

	uiTotalError = 0;
	for (i = 0; i < psParams->uiTexels; i++)
	{
		uiTotalError += BC7ColourDistanceRGB(&sColour, &psParams->psTexels[i], psParams->bPerceptual, psParams->auiWeights);
	}

	psResults->uiBestError = uiTotalError;

	return uiTotalError;
}


//////////////////////////////////////////////////////////////////////////
//
// As PackMode1OneColour, in mode 7 with alpha.
//
//////////////////////////////////////////////////////////////////////////
uint64 CBC7Encoder::PackMode7OneColour(SBC7CellParams* psParams, SBC7CellResults* psResults, uint32 r, uint32 g, uint32 b, uint32 a, uint8* puiSelectors, uint32 uiTexels, SBC7Colour* psTexels)
{
	uint32			uiBestError;
	uint32			uiBestP;
	uint32			p;
	uint32			uiHighP;
	uint32			uiLowP;
	uint32			uiError;
	SBC7Endpoint*	psRed;
	SBC7Endpoint*	psGreen;
	SBC7Endpoint*	psBlue;
	SBC7Endpoint*	psAlpha;
	SBC7Colour		sColour;
	uint32			i;
	uint32			uiLow;
	uint32			uiHigh;
	uint64			uiTotalError;

	uiBestError = MAX_UINT32;
	uiBestP = 0;

	for (p = 0; p < 4; p++)
	{
		uiHighP = p >> 1;
		uiLowP = p & 1;
		uiError = maaasMode7Endpoints[r][uiHighP][uiLowP].uiError + maaasMode7Endpoints[g][uiHighP][uiLowP].uiError + maaasMode7Endpoints[b][uiHighP][uiLowP].uiError + maaasMode7Endpoints[a][uiHighP][uiLowP].uiError;
		if (uiError < uiBestError)
		{
			uiBestError = uiError;
			uiBestP = p;
			if (!uiBestError)
			{
				break;
			}
		}
	}

	uiHighP = uiBestP >> 1;
	uiLowP = uiBestP & 1;

	psRed = &maaasMode7Endpoints[r][uiHighP][uiLowP];
	psGreen = &maaasMode7Endpoints[g][uiHighP][uiLowP];
	psBlue = &maaasMode7Endpoints[b][uiHighP][uiLowP];
	psAlpha = &maaasMode7Endpoints[a][uiHighP][uiLowP];

	BC7SetColour(&psResults->sLow, psRed->uiLow, psGreen->uiLow, psBlue->uiLow, psAlpha->uiLow);
	BC7SetColour(&psResults->sHigh, psRed->uiHigh, psGreen->uiHigh, psBlue->uiHigh, psAlpha->uiHigh);
	psResults->auiPBits[0] = uiLowP;
	psResults->auiPBits[1] = uiHighP;

	for (i = 0; i < uiTexels; i++)
	{
		puiSelectors[i] = (uint8)BC7_MODE7_OPTIMAL_INDEX;
	}

	for (i = 0; i < 4; i++)
	{
		uiLow = (psResults->sLow.aui[i] << 1) | psResults->auiPBits[0];
		uiHigh = (psResults->sHigh.aui[i] << 1) | psResults->auiPBits[1];

		uiLow = (uiLow << 2) | (uiLow >> 6);
		uiHigh = (uiHigh << 2) | (uiHigh >> 6);

		sColour.aui[i] = (uint8)((uiLow * (64 - gauiBC7Weights2[BC7_MODE7_OPTIMAL_INDEX]) + uiHigh * gauiBC7Weights2[BC7_MODE7_OPTIMAL_INDEX] + 32) >> 6);
	}

	uiTotalError = 0;
	for (i = 0; i < uiTexels; i++)
	{
		uiTotalError += BC7ColourDistanceRGBA(&sColour, &psTexels[i], psParams->bPerceptual, psParams->auiWeights);
	}

	psResults->uiBestError = uiTotalError;

	return uiTotalError;
}


//////////////////////////////////////////////////////////////////////////
//
// The error of endpoints psLow and psHigh (quantised, without their p
// bits) with each texel's best selector; kept in psResults if it's the
// least yet.
//
//////////////////////////////////////////////////////////////////////////
static uint64 BC7EvaluateSolution(SBC7Colour* psLow, SBC7Colour* psHigh, uint32* puiPBits, SBC7CellParams* psParams, SBC7CellResults* psResults)
{
	SBC7Colour	sQuantMin;
	SBC7Colour	sQuantMax;
	uint32		uiMinPBit;
	uint32		uiMaxPBit;
	SBC7Colour	sActualMin;
	SBC7Colour	sActualMax;
	uint32		N;
	SBC7Colour	asWeighted[16];
	uint32		uiChannels;
	uint32		i;
	uint32		j;
	int32		lr;
	int32		lg;
	int32		lb;
	int32		la;
	int32		dr;
	int32		dg;
	int32		db;
	int32		da;
	uint64		uiTotalError;
	float32		f;
	SBC7Colour*	psTexel;
	int32		r;
	int32		g;
	int32		b;
	int32		a;
	int32		iSelector;
	uint64		uiError0;
	uint64		uiError1;
	uint64		uiBestError;
	uint64		uiError;
	uint32		uiBestSelector;

	sQuantMin = *psLow;
	sQuantMax = *psHigh;

	if (psParams->bPBits)
	{
		if (psParams->bSharedPBit)
		{
			uiMaxPBit = uiMinPBit = puiPBits[0];
		}
		else
		{
			uiMinPBit = puiPBits[0];
			uiMaxPBit = puiPBits[1];
		}

		sQuantMin.aui[0] = (uint8)((psLow->aui[0] << 1) | uiMinPBit);
		sQuantMin.aui[1] = (uint8)((psLow->aui[1] << 1) | uiMinPBit);
		sQuantMin.aui[2] = (uint8)((psLow->aui[2] << 1) | uiMinPBit);
		sQuantMin.aui[3] = (uint8)((psLow->aui[3] << 1) | uiMinPBit);

		sQuantMax.aui[0] = (uint8)((psHigh->aui[0] << 1) | uiMaxPBit);
		sQuantMax.aui[1] = (uint8)((psHigh->aui[1] << 1) | uiMaxPBit);
		sQuantMax.aui[2] = (uint8)((psHigh->aui[2] << 1) | uiMaxPBit);
		sQuantMax.aui[3] = (uint8)((psHigh->aui[3] << 1) | uiMaxPBit);
	}

	sActualMin = BC7ScaleColour(&sQuantMin, psParams);
	sActualMax = BC7ScaleColour(&sQuantMax, psParams);

	N = psParams->uiSelectorWeights;

	asWeighted[0] = sActualMin;
	asWeighted[N - 1] = sActualMax;

	uiChannels = psParams->bAlpha ? 4 : 3;
	for (i = 1; i < (N - 1); i++)
	{
		for (j = 0; j < uiChannels; j++)
		{
			asWeighted[i].aui[j] = (uint8)((sActualMin.aui[j] * (64 - psParams->puiSelectorWeights[i]) + sActualMax.aui[j] * psParams->puiSelectorWeights[i] + 32) >> 6);
		}
	}

	lr = sActualMin.aui[0];
	lg = sActualMin.aui[1];
	lb = sActualMin.aui[2];
	dr = sActualMax.aui[0] - lr;
	dg = sActualMax.aui[1] - lg;
	db = sActualMax.aui[2] - lb;

	uiTotalError = 0;

	if (!psParams->bPerceptual)
	{
		if (psParams->bAlpha)
		{
			la = sActualMin.aui[3];
			da = sActualMax.aui[3] - la;

			f = N / (float32)(BC7SquareInt(dr) + BC7SquareInt(dg) + BC7SquareInt(db) + BC7SquareInt(da) + .00000125f);

			for (i = 0; i < psParams->uiTexels; i++)
			{
				psTexel = &psParams->psTexels[i];
				r = psTexel->aui[0];
				g = psTexel->aui[1];
				b = psTexel->aui[2];
				a = psTexel->aui[3];

				iSelector = (int32)((float32)((r - lr) * dr + (g - lg) * dg + (b - lb) * db + (a - la) * da) * f + .5f);
				iSelector = BC7ClampInt(iSelector, 1, N - 1);

				uiError0 = BC7ColourDistanceRGBA(&asWeighted[iSelector - 1], psTexel, false, psParams->auiWeights);
				uiError1 = BC7ColourDistanceRGBA(&asWeighted[iSelector], psTexel, false, psParams->auiWeights);

				if (uiError1 > uiError0)
				{
					uiError1 = uiError0;
					--iSelector;
				}
				uiTotalError += uiError1;

				psResults->puiSelectorsTemp[i] = (uint8)iSelector;
			}
		}
		else
		{
			f = N / (float32)(BC7SquareInt(dr) + BC7SquareInt(dg) + BC7SquareInt(db) + .00000125f);

			for (i = 0; i < psParams->uiTexels; i++)
			{
				psTexel = &psParams->psTexels[i];
				r = psTexel->aui[0];
				g = psTexel->aui[1];
				b = psTexel->aui[2];

				iSelector = (int32)((float32)((r - lr) * dr + (g - lg) * dg + (b - lb) * db) * f + .5f);
				iSelector = BC7ClampInt(iSelector, 1, N - 1);

				uiError0 = BC7ColourDistanceRGB(&asWeighted[iSelector - 1], psTexel, false, psParams->auiWeights);
				uiError1 = BC7ColourDistanceRGB(&asWeighted[iSelector], psTexel, false, psParams->auiWeights);

				uiBestSelector = iSelector;
				uiBestError = uiError1;
				if (uiError0 < uiBestError)
				{
					uiBestError = uiError0;
					uiBestSelector = iSelector - 1;
				}

				uiTotalError += uiBestError;

				psResults->puiSelectorsTemp[i] = (uint8)uiBestSelector;
			}
		}
	}
	else
	{
		for (i = 0; i < psParams->uiTexels; i++)
		{
			uiBestError = MAX_UINT64;
			uiBestSelector = 0;

			if (psParams->bAlpha)
			{
				for (j = 0; j < N; j++)
				{
					uiError = BC7ColourDistanceRGBA(&asWeighted[j], &psParams->psTexels[i], true, psParams->auiWeights);
					if (uiError < uiBestError)
					{
						uiBestError = uiError;
						uiBestSelector = j;
					}
				}
			}
			else
			{
				for (j = 0; j < N; j++)
				{
					uiError = BC7ColourDistanceRGB(&asWeighted[j], &psParams->psTexels[i], true, psParams->auiWeights);
					if (uiError < uiBestError)
					{
						uiBestError = uiError;
						uiBestSelector = j;
					}
				}
			}

			uiTotalError += uiBestError;

			psResults->puiSelectorsTemp[i] = (uint8)uiBestSelector;
		}
	}

	if (uiTotalError < psResults->uiBestError)
	{
		psResults->uiBestError = uiTotalError;

		psResults->sLow = *psLow;
		psResults->sHigh = *psHigh;

		psResults->auiPBits[0] = puiPBits[0];
		psResults->auiPBits[1] = puiPBits[1];

		memcpy(psResults->puiSelectors, psResults->puiSelectorsTemp, sizeof(psResults->puiSelectors[0]) * psParams->uiTexels);
	}

	return uiTotalError;
}


//////////////////////////////////////////////////////////////////////////
//
// Mode 1: where a channel's two quantised endpoints are the same but its
// fit's were not, moves one a step apart, so a ramp in a grey keeps some
// freedom.
//
//////////////////////////////////////////////////////////////////////////
static void BC7FixDegenerateEndpoints(uint32 uiMode, SBC7Colour* psTrialMin, SBC7Colour* psTrialMax, SBC7Float4* psLow, SBC7Float4* psHigh, uint32 uiScale)
{
	uint32	i;

	if (uiMode == 1)
	{
		for (i = 0; i < 3; i++)
		{
			if (psTrialMin->aui[i] == psTrialMax->aui[i])
			{
				if (fabsf(psLow->af[i] - psHigh->af[i]) > 0.0f)
				{
					if (psTrialMin->aui[i] > (uiScale >> 1))
					{
						if (psTrialMin->aui[i] > 0)
						{
							psTrialMin->aui[i]--;
						}
						else if (psTrialMax->aui[i] < uiScale)
						{
							psTrialMax->aui[i]++;
						}
					}
					else
					{
						if (psTrialMax->aui[i] < uiScale)
						{
							psTrialMax->aui[i]++;
						}
						else if (psTrialMin->aui[i] > 0)
						{
							psTrialMin->aui[i]--;
						}
					}
				}
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Quantises the endpoints xl and xh (0 to 1 a channel), choosing the
// p bits that keep them nearest, and evaluates them if they're new.
//
//////////////////////////////////////////////////////////////////////////
uint64 CBC7Encoder::FindOptimalSolution(uint32 uiMode, SBC7Float4 xl, SBC7Float4 xh, SBC7CellParams* psParams, SBC7CellResults* psResults)
{
	int32		iScaleP;
	float32		fScaleP;
	int32		iTotalChannels;
	uint32		auiBestPBits[2];
	SBC7Colour	sBestMin;
	SBC7Colour	sBestMax;
	float32		fBestError0;
	float32		fBestError1;
	float32		fBestError;
	int32		p;
	SBC7Colour	sMin;
	SBC7Colour	sMax;
	uint32		c;
	int32		vl;
	int32		vh;
	SBC7Colour	sScaledLow;
	SBC7Colour	sScaledHigh;
	float32		fError0;
	float32		fError1;
	float32		fError;
	int32		i;
	uint32		j;
	int32		iScale;
	float32		fScale;
	SBC7Colour	sTrialMin;
	SBC7Colour	sTrialMax;

	BC7Float4SaturateInPlace(&xl);
	BC7Float4SaturateInPlace(&xh);

	if (psParams->bPBits)
	{
		iScaleP = ((int32)1 << (psParams->uiCompBits + 1)) - 1;
		fScaleP = (float32)iScaleP;

		iTotalChannels = psParams->bAlpha ? 4 : 3;

		if (!psParams->bSharedPBit)
		{
			fBestError0 = 1e+9;
			fBestError1 = 1e+9;

			//An opaque block's alpha is 7 bits of 127 and the p bit: only 1 makes it 255.
			for (p = (psParams->bOpaqueAlpha && !psParams->bAlpha) ? 1 : 0; p < 2; p++)
			{
				//A p bit chooses between quantisation intervals: of 2^(bits + 1) levels, with p bit 0 a value v (0 to 1) is
				//bin b = floor(v * (levels - 1) / 2 + .5), with 1 b = floor((v * (levels - 1) - 1) / 2 + .5).
				if (psParams->uiCompBits == 5)
				{
					for (c = 0; c < 4; c++)
					{
						vl = (int32)(xl.af[c] * 31.0f);
						vl += (xl.af[c] > maafMode7Midpoints[vl][p]);
						sMin.aui[c] = (uint8)BC7ClampInt(vl * 2 + p, p, 63 - 1 + p);

						vh = (int32)(xh.af[c] * 31.0f);
						vh += (xh.af[c] > maafMode7Midpoints[vh][p]);
						sMax.aui[c] = (uint8)BC7ClampInt(vh * 2 + p, p, 63 - 1 + p);
					}
				}
				else
				{
					for (c = 0; c < 4; c++)
					{
						sMin.aui[c] = (uint8)(BC7ClampInt(((int32)((xl.af[c] * fScaleP - p) / 2.0f + .5f)) * 2 + p, p, iScaleP - 1 + p));
						sMax.aui[c] = (uint8)(BC7ClampInt(((int32)((xh.af[c] * fScaleP - p) / 2.0f + .5f)) * 2 + p, p, iScaleP - 1 + p));
					}
				}

				sScaledLow = BC7ScaleColour(&sMin, psParams);
				sScaledHigh = BC7ScaleColour(&sMax, psParams);

				fError0 = 0;
				fError1 = 0;
				for (i = 0; i < iTotalChannels; i++)
				{
					fError0 += BC7SquareFloat(sScaledLow.aui[i] - xl.af[i] * 255.0f);
					fError1 += BC7SquareFloat(sScaledHigh.aui[i] - xh.af[i] * 255.0f);
				}

				if (fError0 < fBestError0)
				{
					fBestError0 = fError0;
					auiBestPBits[0] = p;

					sBestMin.aui[0] = sMin.aui[0] >> 1;
					sBestMin.aui[1] = sMin.aui[1] >> 1;
					sBestMin.aui[2] = sMin.aui[2] >> 1;
					sBestMin.aui[3] = sMin.aui[3] >> 1;
				}

				if (fError1 < fBestError1)
				{
					fBestError1 = fError1;
					auiBestPBits[1] = p;

					sBestMax.aui[0] = sMax.aui[0] >> 1;
					sBestMax.aui[1] = sMax.aui[1] >> 1;
					sBestMax.aui[2] = sMax.aui[2] >> 1;
					sBestMax.aui[3] = sMax.aui[3] >> 1;
				}
			}
		}
		else
		{
			//The endpoints share a p bit.
			fBestError = 1e+9;

			for (p = 0; p < 2; p++)
			{
				if (psParams->uiCompBits == 6)
				{
					for (c = 0; c < 4; c++)
					{
						vl = (int32)(xl.af[c] * 63.0f);
						vl += (xl.af[c] > maafMode1Midpoints[vl][p]);
						sMin.aui[c] = (uint8)BC7ClampInt(vl * 2 + p, p, 127 - 1 + p);

						vh = (int32)(xh.af[c] * 63.0f);
						vh += (xh.af[c] > maafMode1Midpoints[vh][p]);
						sMax.aui[c] = (uint8)BC7ClampInt(vh * 2 + p, p, 127 - 1 + p);
					}
				}
				else
				{
					for (c = 0; c < 4; c++)
					{
						sMin.aui[c] = (uint8)(BC7ClampInt(((int32)((xl.af[c] * fScaleP - p) / 2.0f + .5f)) * 2 + p, p, iScaleP - 1 + p));
						sMax.aui[c] = (uint8)(BC7ClampInt(((int32)((xh.af[c] * fScaleP - p) / 2.0f + .5f)) * 2 + p, p, iScaleP - 1 + p));
					}
				}

				sScaledLow = BC7ScaleColour(&sMin, psParams);
				sScaledHigh = BC7ScaleColour(&sMax, psParams);

				fError = 0;
				for (i = 0; i < iTotalChannels; i++)
				{
					fError += BC7SquareFloat((sScaledLow.aui[i] / 255.0f) - xl.af[i]) + BC7SquareFloat((sScaledHigh.aui[i] / 255.0f) - xh.af[i]);
				}

				if (fError < fBestError)
				{
					fBestError = fError;
					auiBestPBits[0] = p;
					auiBestPBits[1] = p;
					for (j = 0; j < 4; j++)
					{
						sBestMin.aui[j] = sMin.aui[j] >> 1;
						sBestMax.aui[j] = sMax.aui[j] >> 1;
					}
				}
			}
		}

		BC7FixDegenerateEndpoints(uiMode, &sBestMin, &sBestMax, &xl, &xh, iScaleP >> 1);

		if ((psResults->uiBestError == MAX_UINT64) || BC7ColoursDiffer(&sBestMin, &psResults->sLow) || BC7ColoursDiffer(&sBestMax, &psResults->sHigh) || (auiBestPBits[0] != psResults->auiPBits[0]) || (auiBestPBits[1] != psResults->auiPBits[1]))
		{
			BC7EvaluateSolution(&sBestMin, &sBestMax, auiBestPBits, psParams, psResults);
		}
	}
	else
	{
		iScale = ((int32)1 << psParams->uiCompBits) - 1;
		fScale = (float32)iScale;

		if (psParams->uiCompBits == 7)
		{
			for (c = 0; c < 4; c++)
			{
				vl = (int32)(xl.af[c] * 127.0f);
				vl += (xl.af[c] > mafMode5Midpoints[vl]);
				sTrialMin.aui[c] = (uint8)BC7ClampInt(vl, 0, 127);

				vh = (int32)(xh.af[c] * 127.0f);
				vh += (xh.af[c] > mafMode5Midpoints[vh]);
				sTrialMax.aui[c] = (uint8)BC7ClampInt(vh, 0, 127);
			}
		}
		else
		{
			BC7SetColourClamped(&sTrialMin, (int32)(xl.af[0] * fScale + .5f), (int32)(xl.af[1] * fScale + .5f), (int32)(xl.af[2] * fScale + .5f), (int32)(xl.af[3] * fScale + .5f));
			BC7SetColourClamped(&sTrialMax, (int32)(xh.af[0] * fScale + .5f), (int32)(xh.af[1] * fScale + .5f), (int32)(xh.af[2] * fScale + .5f), (int32)(xh.af[3] * fScale + .5f));
		}

		BC7FixDegenerateEndpoints(uiMode, &sTrialMin, &sTrialMax, &xl, &xh, iScale);

		if ((psResults->uiBestError == MAX_UINT64) || BC7ColoursDiffer(&sTrialMin, &psResults->sLow) || BC7ColoursDiffer(&sTrialMax, &psResults->sHigh))
		{
			BC7EvaluateSolution(&sTrialMin, &sTrialMax, psResults->auiPBits, psParams, psResults);
		}
	}

	return psResults->uiBestError;
}


//////////////////////////////////////////////////////////////////////////
//
// The least squares fit of a cell's texels for uiSelectors, scaled to 0
// to 1 a channel.
//
//////////////////////////////////////////////////////////////////////////
static void BC7LeastSquares(SBC7CellParams* psParams, uint8* puiSelectors, SBC7Float4* psLow, SBC7Float4* psHigh)
{
	BC7Float4SetScalar(psLow, 0.0f);
	BC7Float4SetScalar(psHigh, 0.0f);
	if (psParams->bAlpha)
	{
		BC7LeastSquaresRGBA(psParams->uiTexels, puiSelectors, psParams->psSelectorWeightsX, psLow, psHigh, psParams->psTexels);
	}
	else
	{
		BC7LeastSquaresRGB(psParams->uiTexels, puiSelectors, psParams->psSelectorWeightsX, psLow, psHigh, psParams->psTexels);
	}

	*psLow = BC7Float4Multiply(psLow, (1.0f / 255.0f));
	*psHigh = BC7Float4Multiply(psHigh, (1.0f / 255.0f));
}


//////////////////////////////////////////////////////////////////////////
//
// Encodes one subset (or a whole block) in uiMode: endpoints along the
// texels' principal axis, then refined by least squares, then with more
// effort by nudging the selectors; in modes 1 and 7 also as the texels'
// mean colour.  Returns the least error (bc7enc's
// color_cell_compression).
//
//////////////////////////////////////////////////////////////////////////
uint64 CBC7Encoder::CompressCell(uint32 uiMode, SBC7CellParams* psParams, SBC7CellResults* psResults, SBC7Settings* psSettings)
{
	uint32			cr, cg, cb, ca;
	bool			bAllSame;
	uint32			i;
	SBC7Float4		sMean;
	SBC7Float4		sAxis;
	SBC7Float4		sColour;
	SBC7Float4		sMeanScaled;
	SBC7Float4		sA, sB, sC, sD, sN;
	float32			afCovariance[6];
	SBC7Colour*		psTexel;
	float32			r, g, b;
	float32			vfr, vfg, vfb;
	uint32			uiIteration;
	float32			m;
	float32			fLength;
	float32			l, h;
	SBC7Float4		sQ;
	float32			d;
	SBC7Float4		sB0, sB1, sC0, sC1;
	SBC7Float4		sMinColour;
	SBC7Float4		sMaxColour;
	SBC7Float4		sWhite;
	float32			fa, fb, fc, fd;
	SBC7Float4		xl, xh;
	uint8			auiSelectorsTemp[16];
	uint8			auiSelectorsTemp1[16];
	int32			iMaxSelector;
	uint32			uiMinSelector;
	uint32			uiMaxSelector;
	uint32			uiSelector;
	uint32			uiEffortThreshold;
	int32			Q;
	int32			ly;
	int32			hy;
	SBC7CellResults	sAverageResults;
	uint32			ar, ag, ab, aa;
	uint64			uiAverageError;

	psResults->uiBestError = MAX_UINT64;

	//If mode 1's subset's colours are all the same, they're packed as one colour.
	if (uiMode == 1)
	{
		cr = psParams->psTexels[0].aui[0];
		cg = psParams->psTexels[0].aui[1];
		cb = psParams->psTexels[0].aui[2];

		bAllSame = true;
		for (i = 1; i < psParams->uiTexels; i++)
		{
			if ((cr != psParams->psTexels[i].aui[0]) || (cg != psParams->psTexels[i].aui[1]) || (cb != psParams->psTexels[i].aui[2]))
			{
				bAllSame = false;
				break;
			}
		}

		if (bAllSame)
		{
			return PackMode1OneColour(psParams, psResults, cr, cg, cb, psResults->puiSelectors);
		}
	}
	else if (uiMode == 7)
	{
		cr = psParams->psTexels[0].aui[0];
		cg = psParams->psTexels[0].aui[1];
		cb = psParams->psTexels[0].aui[2];
		ca = psParams->psTexels[0].aui[3];

		bAllSame = true;
		for (i = 1; i < psParams->uiTexels; i++)
		{
			if ((cr != psParams->psTexels[i].aui[0]) || (cg != psParams->psTexels[i].aui[1]) || (cb != psParams->psTexels[i].aui[2]) || (ca != psParams->psTexels[i].aui[3]))
			{
				bAllSame = false;
				break;
			}
		}

		if (bAllSame)
		{
			return PackMode7OneColour(psParams, psResults, cr, cg, cb, ca, psResults->puiSelectors, psParams->uiTexels, psParams->psTexels);
		}
	}

	//The texels' mean colour and principal axis.
	BC7Float4SetScalar(&sMean, 0.0f);

	for (i = 0; i < psParams->uiTexels; i++)
	{
		sColour = BC7Float4FromColour(&psParams->psTexels[i]);
		sMean = BC7Float4Add(&sMean, &sColour);
	}

	sMeanScaled = BC7Float4Multiply(&sMean, 1.0f / (float32)(psParams->uiTexels));

	sMean = BC7Float4Multiply(&sMean, 1.0f / (float32)(psParams->uiTexels * 255.0f));
	BC7Float4SaturateInPlace(&sMean);

	if (psParams->bAlpha)
	{
		//Incremental PCA for red, green, blue and alpha, as it's simple.
		BC7Float4SetScalar(&sAxis, 0.0f);
		for (i = 0; i < psParams->uiTexels; i++)
		{
			sColour = BC7Float4FromColour(&psParams->psTexels[i]);
			sColour = BC7Float4Subtract(&sColour, &sMeanScaled);
			sA = BC7Float4Multiply(&sColour, sColour.af[0]);
			sB = BC7Float4Multiply(&sColour, sColour.af[1]);
			sC = BC7Float4Multiply(&sColour, sColour.af[2]);
			sD = BC7Float4Multiply(&sColour, sColour.af[3]);
			sN = i ? sAxis : sColour;
			BC7Float4NormaliseInPlace(&sN);
			sAxis.af[0] += BC7Float4Dot(&sA, &sN);
			sAxis.af[1] += BC7Float4Dot(&sB, &sN);
			sAxis.af[2] += BC7Float4Dot(&sC, &sN);
			sAxis.af[3] += BC7Float4Dot(&sD, &sN);
		}
		BC7Float4NormaliseInPlace(&sAxis);
	}
	else
	{
		//The covariance and power iteration for red, green and blue, as it needs no normalising a texel.
		for (i = 0; i < 6; i++)
		{
			afCovariance[i] = 0;
		}

		for (i = 0; i < psParams->uiTexels; i++)
		{
			psTexel = &psParams->psTexels[i];
			r = psTexel->aui[0] - sMeanScaled.af[0];
			g = psTexel->aui[1] - sMeanScaled.af[1];
			b = psTexel->aui[2] - sMeanScaled.af[2];
			afCovariance[0] += r*r; afCovariance[1] += r*g; afCovariance[2] += r*b; afCovariance[3] += g*g; afCovariance[4] += g*b; afCovariance[5] += b*b;
		}

		vfr = .9f;
		vfg = 1.0f;
		vfb = .7f;
		for (uiIteration = 0; uiIteration < 3; uiIteration++)
		{
			r = vfr*afCovariance[0] + vfg*afCovariance[1] + vfb*afCovariance[2];
			g = vfr*afCovariance[1] + vfg*afCovariance[3] + vfb*afCovariance[4];
			b = vfr*afCovariance[2] + vfg*afCovariance[4] + vfb*afCovariance[5];

			m = BC7MaxFloat(BC7MaxFloat(fabsf(r), fabsf(g)), fabsf(b));
			if (m > 1e-10f)
			{
				m = 1.0f / m;
				r *= m; g *= m; b *= m;
			}

			vfr = r; vfg = g; vfb = b;
		}

		fLength = vfr*vfr + vfg*vfg + vfb*vfb;
		if (fLength < 1e-10f)
		{
			BC7Float4SetScalar(&sAxis, 0.0f);
		}
		else
		{
			fLength = 1.0f / sqrtf(fLength);
			vfr *= fLength; vfg *= fLength; vfb *= fLength;
			BC7Float4Set(&sAxis, vfr, vfg, vfb, 0);
		}
	}

	if (BC7Float4Dot(&sAxis, &sAxis) < .5f)
	{
		if (psParams->bPerceptual)
		{
			BC7Float4Set(&sAxis, .213f, .715f, .072f, psParams->bAlpha ? .715f : 0);
		}
		else
		{
			BC7Float4Set(&sAxis, 1.0f, 1.0f, 1.0f, psParams->bAlpha ? 1.0f : 0);
		}
		BC7Float4NormaliseInPlace(&sAxis);
	}

	l = 1e+9f;
	h = -1e+9f;

	for (i = 0; i < psParams->uiTexels; i++)
	{
		sColour = BC7Float4FromColour(&psParams->psTexels[i]);

		sQ = BC7Float4Subtract(&sColour, &sMeanScaled);
		d = BC7Float4Dot(&sQ, &sAxis);

		l = BC7MinFloat(l, d);
		h = BC7MaxFloat(h, d);
	}

	l *= (1.0f / 255.0f);
	h *= (1.0f / 255.0f);

	sB0 = BC7Float4Multiply(&sAxis, l);
	sB1 = BC7Float4Multiply(&sAxis, h);
	sC0 = BC7Float4Add(&sMean, &sB0);
	sC1 = BC7Float4Add(&sMean, &sB1);
	sMinColour = BC7Float4Saturate(&sC0);
	sMaxColour = BC7Float4Saturate(&sC1);

	BC7Float4SetScalar(&sWhite, 1.0f);

	if (BC7Float4Dot(&sMinColour, &sWhite) > BC7Float4Dot(&sMaxColour, &sWhite))
	{
		fa = sMinColour.af[0]; fb = sMinColour.af[1]; fc = sMinColour.af[2]; fd = sMinColour.af[3];
		sMinColour.af[0] = sMaxColour.af[0];
		sMinColour.af[1] = sMaxColour.af[1];
		sMinColour.af[2] = sMaxColour.af[2];
		sMinColour.af[3] = sMaxColour.af[3];
		sMaxColour.af[0] = fa;
		sMaxColour.af[1] = fb;
		sMaxColour.af[2] = fc;
		sMaxColour.af[3] = fd;
	}

	//First the solution along the principal axis.
	if (!FindOptimalSolution(uiMode, sMinColour, sMaxColour, psParams, psResults))
	{
		return 0;
	}

	if (psSettings->bLeastSquares)
	{
		//Then the endpoints that fit its selectors best.
		BC7LeastSquares(psParams, psResults->puiSelectors, &xl, &xh);
		if (!FindOptimalSolution(uiMode, xl, xh, psParams, psResults))
		{
			return 0;
		}
	}

	if (psSettings->uiEffort > 0)
	{
		//Effort 1: the selectors varied a little, somewhat as a cluster fit would: the least incremented, then the most
		//decremented, then both.
		memcpy(auiSelectorsTemp, psResults->puiSelectors, psParams->uiTexels);

		iMaxSelector = psParams->uiSelectorWeights - 1;

		uiMinSelector = 16;
		uiMaxSelector = 0;
		for (i = 0; i < psParams->uiTexels; i++)
		{
			uiSelector = auiSelectorsTemp[i];
			uiMinSelector = BC7MinUint(uiMinSelector, uiSelector);
			uiMaxSelector = BC7MaxUint(uiMaxSelector, uiSelector);
		}

		for (i = 0; i < psParams->uiTexels; i++)
		{
			uiSelector = auiSelectorsTemp[i];
			if ((uiSelector == uiMinSelector) && (uiSelector < (psParams->uiSelectorWeights - 1)))
			{
				uiSelector++;
			}
			auiSelectorsTemp1[i] = (uint8)uiSelector;
		}

		BC7LeastSquares(psParams, auiSelectorsTemp1, &xl, &xh);
		if (!FindOptimalSolution(uiMode, xl, xh, psParams, psResults))
		{
			return 0;
		}

		for (i = 0; i < psParams->uiTexels; i++)
		{
			uiSelector = auiSelectorsTemp[i];
			if ((uiSelector == uiMaxSelector) && (uiSelector > 0))
			{
				uiSelector--;
			}
			auiSelectorsTemp1[i] = (uint8)uiSelector;
		}

		BC7LeastSquares(psParams, auiSelectorsTemp1, &xl, &xh);
		if (!FindOptimalSolution(uiMode, xl, xh, psParams, psResults))
		{
			return 0;
		}

		for (i = 0; i < psParams->uiTexels; i++)
		{
			uiSelector = auiSelectorsTemp[i];
			if ((uiSelector == uiMinSelector) && (uiSelector < (psParams->uiSelectorWeights - 1)))
			{
				uiSelector++;
			}
			else if ((uiSelector == uiMaxSelector) && (uiSelector > 0))
			{
				uiSelector--;
			}
			auiSelectorsTemp1[i] = (uint8)uiSelector;
		}

		BC7LeastSquares(psParams, auiSelectorsTemp1, &xl, &xh);
		if (!FindOptimalSolution(uiMode, xl, xh, psParams, psResults))
		{
			return 0;
		}

		//Effort 2 and more: the selectors scaled one way or the other, to make more of extrapolated endpoints.
		uiEffortThreshold = (psParams->uiTexels * 56) >> 4;
		if ((psSettings->uiEffort >= 2) && (psResults->uiBestError > uiEffortThreshold))
		{
			Q = (psSettings->uiEffort >= 4) ? (psSettings->uiEffort - 2) : 1;
			for (ly = -Q; ly <= 1; ly++)
			{
				for (hy = iMaxSelector - 1; hy <= (iMaxSelector + Q); hy++)
				{
					if ((ly == 0) && (hy == iMaxSelector))
					{
						continue;
					}

					for (i = 0; i < psParams->uiTexels; i++)
					{
						auiSelectorsTemp1[i] = (uint8)BC7ClampFloat(floorf((float32)iMaxSelector * ((float32)auiSelectorsTemp[i] - (float32)ly) / ((float32)hy - (float32)ly) + .5f), 0, (float32)iMaxSelector);
					}

					BC7LeastSquares(psParams, auiSelectorsTemp1, &xl, &xh);
					if (!FindOptimalSolution(uiMode, xl, xh, psParams, psResults))
					{
						return 0;
					}
				}
			}
		}
	}

	if (uiMode == 1)
	{
		//The subset as one colour, its mean, from the single colour tables.
		sAverageResults = *psResults;
		ar = (int32)(.5f + sMean.af[0] * 255.0f);
		ag = (int32)(.5f + sMean.af[1] * 255.0f);
		ab = (int32)(.5f + sMean.af[2] * 255.0f);
		uiAverageError = PackMode1OneColour(psParams, &sAverageResults, ar, ag, ab, psResults->puiSelectorsTemp);
		if (uiAverageError < psResults->uiBestError)
		{
			*psResults = sAverageResults;
			memcpy(psResults->puiSelectors, psResults->puiSelectorsTemp, sizeof(psResults->puiSelectors[0]) * psParams->uiTexels);
			psResults->uiBestError = uiAverageError;
		}
	}
	else if (uiMode == 7)
	{
		sAverageResults = *psResults;
		ar = (int32)(.5f + sMean.af[0] * 255.0f);
		ag = (int32)(.5f + sMean.af[1] * 255.0f);
		ab = (int32)(.5f + sMean.af[2] * 255.0f);
		aa = (int32)(.5f + sMean.af[3] * 255.0f);
		uiAverageError = PackMode7OneColour(psParams, &sAverageResults, ar, ag, ab, aa, psResults->puiSelectorsTemp, psParams->uiTexels, psParams->psTexels);
		if (uiAverageError < psResults->uiBestError)
		{
			*psResults = sAverageResults;
			memcpy(psResults->puiSelectors, psResults->puiSelectorsTemp, sizeof(psResults->puiSelectors[0]) * psParams->uiTexels);
			psResults->uiBestError = uiAverageError;
		}
	}

	return psResults->uiBestError;
}


//////////////////////////////////////////////////////////////////////////
//
// An estimate of a subset's error in mode 1: endpoints at the corners of
// its bounding box, each texel's selector by its projection.  It stops
// once past uiBestErrorSoFar.
//
//////////////////////////////////////////////////////////////////////////
static uint64 BC7EstimateMode1(uint32 uiTexels, SBC7Colour* psTexels, bool bPerceptual, uint32* puiWeights, uint64 uiBestErrorSoFar)
{
	uint32		lr, lg, lb;
	uint32		hr, hg, hb;
	uint32		i;
	SBC7Colour*	psTexel;
	SBC7Colour	sLow;
	SBC7Colour	sHigh;
	uint32		N;
	SBC7Colour	asWeighted[8];
	int32		ar, ag, ab;
	int32		aiDots[8];
	int32		aiThresholds[8 - 1];
	uint64		uiTotalError;
	int32		al1[8], acr1[8], acb1[8];
	int32		j;
	SBC7Colour*	psE1;
	int32		d;
	uint32		s;
	int32		l2, cr2, cb2;
	int32		dl, dcr, dcb;
	int32		ie;
	int32		dr, dg, db;

	lr = 255; lg = 255; lb = 255;
	hr = 0; hg = 0; hb = 0;
	for (i = 0; i < uiTexels; i++)
	{
		psTexel = &psTexels[i];
		if (psTexel->aui[0] < lr) lr = psTexel->aui[0];
		if (psTexel->aui[1] < lg) lg = psTexel->aui[1];
		if (psTexel->aui[2] < lb) lb = psTexel->aui[2];
		if (psTexel->aui[0] > hr) hr = psTexel->aui[0];
		if (psTexel->aui[1] > hg) hg = psTexel->aui[1];
		if (psTexel->aui[2] > hb) hb = psTexel->aui[2];
	}

	BC7SetColour(&sLow, lr, lg, lb, 0);
	BC7SetColour(&sHigh, hr, hg, hb, 0);

	N = 8;

	asWeighted[0] = sLow;
	asWeighted[N - 1] = sHigh;
	for (i = 1; i < (N - 1); i++)
	{
		asWeighted[i].aui[0] = (uint8)((sLow.aui[0] * (64 - gauiBC7Weights3[i]) + sHigh.aui[0] * gauiBC7Weights3[i] + 32) >> 6);
		asWeighted[i].aui[1] = (uint8)((sLow.aui[1] * (64 - gauiBC7Weights3[i]) + sHigh.aui[1] * gauiBC7Weights3[i] + 32) >> 6);
		asWeighted[i].aui[2] = (uint8)((sLow.aui[2] * (64 - gauiBC7Weights3[i]) + sHigh.aui[2] * gauiBC7Weights3[i] + 32) >> 6);
	}

	ar = sHigh.aui[0] - sLow.aui[0];
	ag = sHigh.aui[1] - sLow.aui[1];
	ab = sHigh.aui[2] - sLow.aui[2];

	for (i = 0; i < N; i++)
	{
		aiDots[i] = asWeighted[i].aui[0] * ar + asWeighted[i].aui[1] * ag + asWeighted[i].aui[2] * ab;
	}

	for (i = 0; i < (N - 1); i++)
	{
		aiThresholds[i] = (aiDots[i] + aiDots[i + 1] + 1) >> 1;
	}

	uiTotalError = 0;
	if (bPerceptual)
	{
		for (j = 0; j < 8; j++)
		{
			psE1 = &asWeighted[j];
			al1[j] = (int32)psE1->aui[0] * 109 + (int32)psE1->aui[1] * 366 + (int32)psE1->aui[2] * 37;
			acr1[j] = ((int32)psE1->aui[0] << 9) - al1[j];
			acb1[j] = ((int32)psE1->aui[2] << 9) - al1[j];
		}

		for (i = 0; i < uiTexels; i++)
		{
			psTexel = &psTexels[i];

			d = ar * psTexel->aui[0] + ag * psTexel->aui[1] + ab * psTexel->aui[2];

			s = 0;
			if (d >= aiThresholds[6]) s = 7;
			else if (d >= aiThresholds[5]) s = 6;
			else if (d >= aiThresholds[4]) s = 5;
			else if (d >= aiThresholds[3]) s = 4;
			else if (d >= aiThresholds[2]) s = 3;
			else if (d >= aiThresholds[1]) s = 2;
			else if (d >= aiThresholds[0]) s = 1;

			l2 = (int32)psTexel->aui[0] * 109 + (int32)psTexel->aui[1] * 366 + (int32)psTexel->aui[2] * 37;
			cr2 = ((int32)psTexel->aui[0] << 9) - l2;
			cb2 = ((int32)psTexel->aui[2] << 9) - l2;

			dl = (al1[s] - l2) >> 8;
			dcr = (acr1[s] - cr2) >> 8;
			dcb = (acb1[s] - cb2) >> 8;

			ie = (puiWeights[0] * dl * dl) + (puiWeights[1] * dcr * dcr) + (puiWeights[2] * dcb * dcb);

			uiTotalError += ie;
			if (uiTotalError > uiBestErrorSoFar)
			{
				break;
			}
		}
	}
	else
	{
		for (i = 0; i < uiTexels; i++)
		{
			psTexel = &psTexels[i];

			d = ar * psTexel->aui[0] + ag * psTexel->aui[1] + ab * psTexel->aui[2];

			s = 0;
			if (d >= aiThresholds[6]) s = 7;
			else if (d >= aiThresholds[5]) s = 6;
			else if (d >= aiThresholds[4]) s = 5;
			else if (d >= aiThresholds[3]) s = 4;
			else if (d >= aiThresholds[2]) s = 3;
			else if (d >= aiThresholds[1]) s = 2;
			else if (d >= aiThresholds[0]) s = 1;

			psE1 = &asWeighted[s];

			dr = (int32)psE1->aui[0] - (int32)psTexel->aui[0];
			dg = (int32)psE1->aui[1] - (int32)psTexel->aui[1];
			db = (int32)psE1->aui[2] - (int32)psTexel->aui[2];

			uiTotalError += puiWeights[0] * (dr * dr) + puiWeights[1] * (dg * dg) + puiWeights[2] * (db * db);
			if (uiTotalError > uiBestErrorSoFar)
			{
				break;
			}
		}
	}

	return uiTotalError;
}


//////////////////////////////////////////////////////////////////////////
//
// As BC7EstimateMode1, in mode 7 with alpha.
//
//////////////////////////////////////////////////////////////////////////
static uint64 BC7EstimateMode7(uint32 uiTexels, SBC7Colour* psTexels, bool bPerceptual, uint32* puiWeights, uint64 uiBestErrorSoFar)
{
	uint32		lr, lg, lb, la;
	uint32		hr, hg, hb, ha;
	uint32		i;
	SBC7Colour*	psTexel;
	SBC7Colour	sLow;
	SBC7Colour	sHigh;
	uint32		N;
	SBC7Colour	asWeighted[4];
	int32		ar, ag, ab, aa;
	int32		aiDots[4];
	int32		aiThresholds[4 - 1];
	uint64		uiTotalError;
	int32		al1[4], acr1[4], acb1[4];
	int32		j;
	SBC7Colour*	psE1;
	int32		d;
	uint32		s;
	int32		l2, cr2, cb2;
	int32		dl, dcr, dcb, dca;
	int32		ie;
	int32		dr, dg, db, da;

	lr = 255; lg = 255; lb = 255; la = 255;
	hr = 0; hg = 0; hb = 0; ha = 0;
	for (i = 0; i < uiTexels; i++)
	{
		psTexel = &psTexels[i];
		if (psTexel->aui[0] < lr) lr = psTexel->aui[0];
		if (psTexel->aui[1] < lg) lg = psTexel->aui[1];
		if (psTexel->aui[2] < lb) lb = psTexel->aui[2];
		if (psTexel->aui[3] < la) la = psTexel->aui[3];

		if (psTexel->aui[0] > hr) hr = psTexel->aui[0];
		if (psTexel->aui[1] > hg) hg = psTexel->aui[1];
		if (psTexel->aui[2] > hb) hb = psTexel->aui[2];
		if (psTexel->aui[3] > ha) ha = psTexel->aui[3];
	}

	BC7SetColour(&sLow, lr, lg, lb, la);
	BC7SetColour(&sHigh, hr, hg, hb, ha);

	N = 4;

	asWeighted[0] = sLow;
	asWeighted[N - 1] = sHigh;
	for (i = 1; i < (N - 1); i++)
	{
		asWeighted[i].aui[0] = (uint8)((sLow.aui[0] * (64 - gauiBC7Weights2[i]) + sHigh.aui[0] * gauiBC7Weights2[i] + 32) >> 6);
		asWeighted[i].aui[1] = (uint8)((sLow.aui[1] * (64 - gauiBC7Weights2[i]) + sHigh.aui[1] * gauiBC7Weights2[i] + 32) >> 6);
		asWeighted[i].aui[2] = (uint8)((sLow.aui[2] * (64 - gauiBC7Weights2[i]) + sHigh.aui[2] * gauiBC7Weights2[i] + 32) >> 6);
		asWeighted[i].aui[3] = (uint8)((sLow.aui[3] * (64 - gauiBC7Weights2[i]) + sHigh.aui[3] * gauiBC7Weights2[i] + 32) >> 6);
	}

	ar = sHigh.aui[0] - sLow.aui[0];
	ag = sHigh.aui[1] - sLow.aui[1];
	ab = sHigh.aui[2] - sLow.aui[2];
	aa = sHigh.aui[3] - sLow.aui[3];

	for (i = 0; i < N; i++)
	{
		aiDots[i] = asWeighted[i].aui[0] * ar + asWeighted[i].aui[1] * ag + asWeighted[i].aui[2] * ab + asWeighted[i].aui[3] * aa;
	}

	for (i = 0; i < (N - 1); i++)
	{
		aiThresholds[i] = (aiDots[i] + aiDots[i + 1] + 1) >> 1;
	}

	uiTotalError = 0;
	if (bPerceptual)
	{
		for (j = 0; j < 4; j++)
		{
			psE1 = &asWeighted[j];
			al1[j] = (int32)psE1->aui[0] * 109 + (int32)psE1->aui[1] * 366 + (int32)psE1->aui[2] * 37;
			acr1[j] = ((int32)psE1->aui[0] << 9) - al1[j];
			acb1[j] = ((int32)psE1->aui[2] << 9) - al1[j];
		}

		for (i = 0; i < uiTexels; i++)
		{
			psTexel = &psTexels[i];

			d = ar * psTexel->aui[0] + ag * psTexel->aui[1] + ab * psTexel->aui[2] + aa * psTexel->aui[3];

			s = 0;
			if (d >= aiThresholds[2]) s = 3;
			else if (d >= aiThresholds[1]) s = 2;
			else if (d >= aiThresholds[0]) s = 1;

			l2 = (int32)psTexel->aui[0] * 109 + (int32)psTexel->aui[1] * 366 + (int32)psTexel->aui[2] * 37;
			cr2 = ((int32)psTexel->aui[0] << 9) - l2;
			cb2 = ((int32)psTexel->aui[2] << 9) - l2;

			dl = (al1[s] - l2) >> 8;
			dcr = (acr1[s] - cr2) >> 8;
			dcb = (acb1[s] - cb2) >> 8;

			dca = (int32)psTexel->aui[3] - (int32)asWeighted[s].aui[3];

			ie = (puiWeights[0] * dl * dl) + (puiWeights[1] * dcr * dcr) + (puiWeights[2] * dcb * dcb) + (puiWeights[3] * dca * dca);

			uiTotalError += ie;
			if (uiTotalError > uiBestErrorSoFar)
			{
				break;
			}
		}
	}
	else
	{
		for (i = 0; i < uiTexels; i++)
		{
			psTexel = &psTexels[i];

			d = ar * psTexel->aui[0] + ag * psTexel->aui[1] + ab * psTexel->aui[2] + aa * psTexel->aui[3];

			s = 0;
			if (d >= aiThresholds[2]) s = 3;
			else if (d >= aiThresholds[1]) s = 2;
			else if (d >= aiThresholds[0]) s = 1;

			psE1 = &asWeighted[s];

			dr = (int32)psE1->aui[0] - (int32)psTexel->aui[0];
			dg = (int32)psE1->aui[1] - (int32)psTexel->aui[1];
			db = (int32)psE1->aui[2] - (int32)psTexel->aui[2];
			da = (int32)psE1->aui[3] - (int32)psTexel->aui[3];

			uiTotalError += puiWeights[0] * (dr * dr) + puiWeights[1] * (dg * dg) + puiWeights[2] * (db * db) + puiWeights[3] * (da * da);
			if (uiTotalError > uiBestErrorSoFar)
			{
				break;
			}
		}
	}

	return uiTotalError;
}


//////////////////////////////////////////////////////////////////////////
//
// The two subset partition with the least estimated error in mode 1 (or
// 7), trying the most used first.
//
//////////////////////////////////////////////////////////////////////////
static uint32 BC7EstimatePartition(SBC7Colour* psTexels, SBC7Settings* psSettings, uint32* puiWeights, uint32 uiMode)
{
	uint32		uiTotalPartitions;
	uint64		uiBestError;
	uint32		uiBestPartition;
	int32		iBestKeyPartition;
	uint32		uiIteration;
	uint32		uiPartition;
	uint32		uiKeyMask;
	uint8*		puiPartition;
	SBC7Colour	aasSubsetColours[2][16];
	uint32		auiSubsetTexels[2];
	uint32		uiIndex;
	uint64		uiTotalSubsetError;
	uint32		uiSubset;

	uiTotalPartitions = BC7MinUint(psSettings->uiPartitions, BC7_MAX_PARTITIONS);
	if (uiTotalPartitions <= 1)
	{
		return 0;
	}

	uiBestError = MAX_UINT64;
	uiBestPartition = 0;
	iBestKeyPartition = 0;

	for (uiIteration = 0; (uiIteration < uiTotalPartitions) && (uiBestError > 0); uiIteration++)
	{
		uiPartition = gauiBC7PartitionOrder[uiIteration];

		//Whether this partition is worth trying at all, from the best of the first 14.
		if (psSettings->bPartitionFilter)
		{
			if ((uiIteration >= 14) && (uiIteration <= 34))
			{
				uiKeyMask = (uint32)1 << (iBestKeyPartition + 1);
				if ((gauiBC7PartitionPredictors[uiPartition] & uiKeyMask) == 0)
				{
					if (uiIteration == 34)
					{
						break;
					}

					continue;
				}
			}
		}

		puiPartition = (uint8*)&gauiBC7Partition2[uiPartition * 16];

		auiSubsetTexels[0] = 0;
		auiSubsetTexels[1] = 0;
		for (uiIndex = 0; uiIndex < 16; uiIndex++)
		{
			aasSubsetColours[puiPartition[uiIndex]][auiSubsetTexels[puiPartition[uiIndex]]++] = psTexels[uiIndex];
		}

		uiTotalSubsetError = 0;
		for (uiSubset = 0; (uiSubset < 2) && (uiTotalSubsetError < uiBestError); uiSubset++)
		{
			if (uiMode == 7)
			{
				uiTotalSubsetError += BC7EstimateMode7(auiSubsetTexels[uiSubset], &aasSubsetColours[uiSubset][0], psSettings->bPerceptual, puiWeights, uiBestError);
			}
			else
			{
				uiTotalSubsetError += BC7EstimateMode1(auiSubsetTexels[uiSubset], &aasSubsetColours[uiSubset][0], psSettings->bPerceptual, puiWeights, uiBestError);
			}
		}

		if (uiTotalSubsetError < uiBestError)
		{
			uiBestError = uiTotalSubsetError;
			uiBestPartition = uiPartition;
		}

		//If the checkerboard isn't better than every partition before it, the rest won't do well either.
		if ((uiPartition == 34) && (uiBestPartition != 34))
		{
			break;
		}

		if (uiIteration == 13)
		{
			iBestKeyPartition = uiBestPartition;
		}
	}

	return uiBestPartition;
}


//////////////////////////////////////////////////////////////////////////
//
// Writes uiBits bits of uiValue at *puiOffset, the lowest first.
//
//////////////////////////////////////////////////////////////////////////
static void BC7SetBlockBits(uint8* puiBytes, uint32 uiValue, uint32 uiBits, uint32* puiOffset)
{
	uint32	n;

	while (uiBits)
	{
		n = BC7MinUint(8 - (*puiOffset & 7), uiBits);
		puiBytes[*puiOffset >> 3] |= (uint8)(uiValue << (*puiOffset & 7));
		uiValue >>= n;
		uiBits -= n;
		*puiOffset += n;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Writes a block's 128 bits.  Each subset's anchor texel's selector must
// have its top bit clear: if it hasn't, the subset's endpoints swap and
// its selectors flip.
//
//////////////////////////////////////////////////////////////////////////
static void BC7WriteBlock(uint8* puiBlock, SBC7BlockResults* psResults)
{
	uint32			uiMode;
	uint32			uiTotalSubsets;
	uint32			uiTotalPartitions;
	const uint8*	puiPartition;
	uint8			auiColourSelectors[16];
	uint8			auiAlphaSelectors[16];
	SBC7Colour		asLow[3];
	SBC7Colour		asHigh[3];
	uint32			aauiPBits[3][2];
	int32			aiAnchor[3];
	uint32			k;
	uint32			uiAnchorIndex;
	uint32			uiColourIndexBits;
	uint32			uiColourIndices;
	uint32			uiAlphaIndexBits;
	uint32			uiAlphaIndices;
	uint32			i;
	uint32			q;
	uint8			uiTemp;
	SBC7Colour		sTemp;
	uint32			uiTemp32;
	uint32			uiOffset;
	uint32			uiTotalChannels;
	uint32			uiChannel;
	uint32			uiSubset;
	uint32			x;
	uint32			y;
	int32			iIndex;
	uint32			n;
	bool			bSeparateAlpha;

	uiMode = psResults->uiMode;

	uiTotalSubsets = gauiBC7Subsets[uiMode];
	uiTotalPartitions = (uint32)1 << gauiBC7PartitionBits[uiMode];
	bSeparateAlpha = (uiMode == 4) || (uiMode == 5);

	if (uiTotalSubsets == 1)
	{
		puiPartition = &gauiBC7Partition1[0];
	}
	else if (uiTotalSubsets == 2)
	{
		puiPartition = &gauiBC7Partition2[psResults->uiPartition * 16];
	}
	else
	{
		puiPartition = &gauiBC7Partition3[psResults->uiPartition * 16];
	}

	memcpy(auiColourSelectors, psResults->auiSelectors, 16);
	memcpy(auiAlphaSelectors, psResults->auiAlphaSelectors, 16);
	memcpy(asLow, psResults->asLow, sizeof(asLow));
	memcpy(asHigh, psResults->asHigh, sizeof(asHigh));
	memcpy(aauiPBits, psResults->aauiPBits, sizeof(aauiPBits));

	aiAnchor[0] = -1;
	aiAnchor[1] = -1;
	aiAnchor[2] = -1;

	for (k = 0; k < uiTotalSubsets; k++)
	{
		uiAnchorIndex = 0;
		if (k)
		{
			if ((uiTotalSubsets == 3) && (k == 1))
			{
				uiAnchorIndex = gauiBC7AnchorThirdSubset1[psResults->uiPartition];
			}
			else if ((uiTotalSubsets == 3) && (k == 2))
			{
				uiAnchorIndex = gauiBC7AnchorThirdSubset2[psResults->uiPartition];
			}
			else
			{
				uiAnchorIndex = gauiBC7AnchorSecondSubset[psResults->uiPartition];
			}
		}

		aiAnchor[k] = uiAnchorIndex;

		uiColourIndexBits = gauiBC7ColourIndexBits[uiMode] + psResults->uiIndexSelector;
		uiColourIndices = (uint32)1 << uiColourIndexBits;

		if (auiColourSelectors[uiAnchorIndex] & (uiColourIndices >> 1))
		{
			for (i = 0; i < 16; i++)
			{
				if (puiPartition[i] == k)
				{
					auiColourSelectors[i] = (uint8)((uiColourIndices - 1) - auiColourSelectors[i]);
				}
			}

			if (bSeparateAlpha)
			{
				for (q = 0; q < 3; q++)
				{
					uiTemp = asLow[k].aui[q];
					asLow[k].aui[q] = asHigh[k].aui[q];
					asHigh[k].aui[q] = uiTemp;
				}
			}
			else
			{
				sTemp = asLow[k];
				asLow[k] = asHigh[k];
				asHigh[k] = sTemp;
			}

			if (!gauiBC7SharedPBits[uiMode])
			{
				uiTemp32 = aauiPBits[k][0];
				aauiPBits[k][0] = aauiPBits[k][1];
				aauiPBits[k][1] = uiTemp32;
			}
		}

		if (bSeparateAlpha)
		{
			uiAlphaIndexBits = gauiBC7AlphaIndexBits[uiMode] - psResults->uiIndexSelector;
			uiAlphaIndices = (uint32)1 << uiAlphaIndexBits;

			if (auiAlphaSelectors[uiAnchorIndex] & (uiAlphaIndices >> 1))
			{
				for (i = 0; i < 16; i++)
				{
					if (puiPartition[i] == k)
					{
						auiAlphaSelectors[i] = (uint8)((uiAlphaIndices - 1) - auiAlphaSelectors[i]);
					}
				}

				uiTemp = asLow[k].aui[3];
				asLow[k].aui[3] = asHigh[k].aui[3];
				asHigh[k].aui[3] = uiTemp;
			}
		}
	}

	memset(puiBlock, 0, BC7_BLOCK_BYTES);

	uiOffset = 0;
	BC7SetBlockBits(puiBlock, (uint32)1 << uiMode, uiMode + 1, &uiOffset);

	if ((uiMode == 4) || (uiMode == 5))
	{
		BC7SetBlockBits(puiBlock, psResults->uiRotation, 2, &uiOffset);
	}

	if (uiMode == 4)
	{
		BC7SetBlockBits(puiBlock, psResults->uiIndexSelector, 1, &uiOffset);
	}

	if (uiTotalPartitions > 1)
	{
		BC7SetBlockBits(puiBlock, psResults->uiPartition, (uiTotalPartitions == 64) ? 6 : 4, &uiOffset);
	}

	uiTotalChannels = (uiMode >= 4) ? 4 : 3;
	for (uiChannel = 0; uiChannel < uiTotalChannels; uiChannel++)
	{
		for (uiSubset = 0; uiSubset < uiTotalSubsets; uiSubset++)
		{
			BC7SetBlockBits(puiBlock, asLow[uiSubset].aui[uiChannel], (uiChannel == 3) ? gaiBC7AlphaPrecision[uiMode] : gauiBC7ColourPrecision[uiMode], &uiOffset);
			BC7SetBlockBits(puiBlock, asHigh[uiSubset].aui[uiChannel], (uiChannel == 3) ? gaiBC7AlphaPrecision[uiMode] : gauiBC7ColourPrecision[uiMode], &uiOffset);
		}
	}

	if (gauiBC7HasPBits[uiMode])
	{
		for (uiSubset = 0; uiSubset < uiTotalSubsets; uiSubset++)
		{
			BC7SetBlockBits(puiBlock, aauiPBits[uiSubset][0], 1, &uiOffset);
			if (!gauiBC7SharedPBits[uiMode])
			{
				BC7SetBlockBits(puiBlock, aauiPBits[uiSubset][1], 1, &uiOffset);
			}
		}
	}

	for (y = 0; y < 4; y++)
	{
		for (x = 0; x < 4; x++)
		{
			iIndex = x + y * 4;

			n = psResults->uiIndexSelector ? gauiBC7AlphaIndexBits[uiMode] - psResults->uiIndexSelector : gauiBC7ColourIndexBits[uiMode] + psResults->uiIndexSelector;

			if ((iIndex == aiAnchor[0]) || (iIndex == aiAnchor[1]) || (iIndex == aiAnchor[2]))
			{
				n--;
			}

			BC7SetBlockBits(puiBlock, psResults->uiIndexSelector ? auiAlphaSelectors[iIndex] : auiColourSelectors[iIndex], n, &uiOffset);
		}
	}

	if (bSeparateAlpha)
	{
		for (y = 0; y < 4; y++)
		{
			for (x = 0; x < 4; x++)
			{
				iIndex = x + y * 4;

				n = psResults->uiIndexSelector ? gauiBC7ColourIndexBits[uiMode] + psResults->uiIndexSelector : gauiBC7AlphaIndexBits[uiMode] - psResults->uiIndexSelector;

				if ((iIndex == aiAnchor[0]) || (iIndex == aiAnchor[1]) || (iIndex == aiAnchor[2]))
				{
					n--;
				}

				BC7SetBlockBits(puiBlock, psResults->uiIndexSelector ? auiColourSelectors[iIndex] : auiAlphaSelectors[iIndex], n, &uiOffset);
			}
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A block with alpha in mode 5: its colour as one subset of 7 bit
// endpoints, its alpha apart with 8 bit endpoints refined by least
// squares.
//
//////////////////////////////////////////////////////////////////////////
void CBC7Encoder::EncodeAlphaMode5(SBC7Colour* psTexels, SBC7Settings* psSettings, SBC7CellParams* psParams, uint32 uiLowAlpha, uint32 uiHighAlpha, SBC7BlockResults* psResults5, uint64* puiMode5Error, uint64* puiMode5AlphaError)
{
	SBC7CellResults	sResults5;
	uint8			auiSelectorsTemp[16];
	uint32			uiTotalPasses;
	uint32			uiPass;
	int32			aiValues[4];
	int32			w_s1;
	int32			w_s2;
	uint8			auiTrialAlphaSelectors[16];
	uint64			uiTrialAlphaError;
	uint32			i;
	int32			a;
	int32			s;
	int32			iBestError;
	int32			e;
	uint32			uiAlphaError;
	float32			xl;
	float32			xh;
	uint32			uiNewLowAlpha;
	uint32			uiNewHighAlpha;
	uint32			uiTemp;

	psParams->puiSelectorWeights = gauiBC7Weights2;
	psParams->psSelectorWeightsX = (SBC7Float4*)gafBC7Weights2x;
	psParams->uiSelectorWeights = 4;

	psParams->uiCompBits = 7;
	psParams->bPBits = false;
	psParams->bSharedPBit = false;
	psParams->bAlpha = false;

	psParams->bPerceptual = psSettings->bPerceptual;
	psParams->bOpaqueAlpha = psSettings->bOpaqueAlpha;

	psParams->uiTexels = 16;
	psParams->psTexels = psTexels;

	sResults5.puiSelectors = psResults5->auiSelectors;
	sResults5.puiSelectorsTemp = auiSelectorsTemp;

	*puiMode5Error = CompressCell(5, psParams, &sResults5, psSettings);

	psResults5->asLow[0] = sResults5.sLow;
	psResults5->asHigh[0] = sResults5.sHigh;

	if (uiLowAlpha == uiHighAlpha)
	{
		*puiMode5AlphaError = 0;
		psResults5->asLow[0].aui[3] = (uint8)uiLowAlpha;
		psResults5->asHigh[0].aui[3] = (uint8)uiHighAlpha;
		memset(psResults5->auiAlphaSelectors, 0, sizeof(psResults5->auiAlphaSelectors));
	}
	else
	{
		*puiMode5AlphaError = MAX_UINT64;

		uiTotalPasses = (psSettings->uiEffort >= 1) ? 3 : 2;
		for (uiPass = 0; uiPass < uiTotalPasses; uiPass++)
		{
			aiValues[0] = uiLowAlpha;
			aiValues[3] = uiHighAlpha;

			w_s1 = 21;
			w_s2 = 43;
			aiValues[1] = (aiValues[0] * (64 - w_s1) + aiValues[3] * w_s1 + 32) >> 6;
			aiValues[2] = (aiValues[0] * (64 - w_s2) + aiValues[3] * w_s2 + 32) >> 6;

			uiTrialAlphaError = 0;
			for (i = 0; i < 16; i++)
			{
				a = psParams->psTexels[i].aui[3];

				s = 0;
				iBestError = BC7Abs(a - aiValues[0]);
				e = BC7Abs(a - aiValues[1]); if (e < iBestError) { iBestError = e; s = 1; }
				e = BC7Abs(a - aiValues[2]); if (e < iBestError) { iBestError = e; s = 2; }
				e = BC7Abs(a - aiValues[3]); if (e < iBestError) { iBestError = e; s = 3; }

				auiTrialAlphaSelectors[i] = (uint8)s;

				uiAlphaError = (uint32)(iBestError * iBestError) * psParams->auiWeights[3];

				uiTrialAlphaError += uiAlphaError;
			}

			if (uiTrialAlphaError < *puiMode5AlphaError)
			{
				*puiMode5AlphaError = uiTrialAlphaError;
				psResults5->asLow[0].aui[3] = (uint8)uiLowAlpha;
				psResults5->asHigh[0].aui[3] = (uint8)uiHighAlpha;
				memcpy(psResults5->auiAlphaSelectors, auiTrialAlphaSelectors, sizeof(psResults5->auiAlphaSelectors));
			}

			if (uiPass != (uiTotalPasses - 1U))
			{
				BC7LeastSquaresAlpha(16, auiTrialAlphaSelectors, (SBC7Float4*)gafBC7Weights2x, &xl, &xh, psParams->psTexels);

				uiNewLowAlpha = BC7ClampInt((int32)floorf(xl + .5f), 0, 255);
				uiNewHighAlpha = BC7ClampInt((int32)floorf(xh + .5f), 0, 255);
				if (uiNewLowAlpha > uiNewHighAlpha)
				{
					uiTemp = uiNewLowAlpha;
					uiNewLowAlpha = uiNewHighAlpha;
					uiNewHighAlpha = uiTemp;
				}

				if ((uiNewLowAlpha == uiLowAlpha) && (uiNewHighAlpha == uiHighAlpha))
				{
					break;
				}

				uiLowAlpha = uiNewLowAlpha;
				uiHighAlpha = uiNewHighAlpha;
			}
		}

		*puiMode5Error += *puiMode5AlphaError;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A block with a texel not wholly opaque: modes 6, 5 and 7, whichever of
// those allowed has the least error.
//
//////////////////////////////////////////////////////////////////////////
void CBC7Encoder::EncodeAlphaBlock(uint8* puiBlock, SBC7Colour* psTexels, SBC7Settings* psSettings, SBC7CellParams* psParams)
{
	SBC7BlockResults	sResults6;
	SBC7BlockResults	sResults5;
	SBC7BlockResults	sResults7;
	SBC7CellResults		sCellResults6;
	uint64				uiBestError;
	uint32				uiBestMode;
	uint8				auiSelectorsTemp[16];
	uint32				uiLowAlpha;
	uint32				uiHighAlpha;
	uint32				i;
	uint32				a;
	uint64				uiMode5Error;
	uint64				uiMode5AlphaError;
	uint32				uiTrialPartition;
	const uint8*		puiPartition;
	SBC7Colour			aasSubsetColours[2][16];
	uint32				auiSubsetTexels7[2];
	uint8				aauiSubsetTexelIndex7[2][16];
	uint8				aauiSubsetSelectors7[2][16];
	SBC7CellResults		asSubsetResults7[2];
	uint32				uiIndex;
	uint32				p;
	uint64				uiTrialError;
	uint32				uiSubset;
	SBC7CellResults*	psResults;
	uint64				uiError;
	uint64				uiMode7TrialError;

	psParams->puiSelectorWeights = gauiBC7Weights4;
	psParams->psSelectorWeightsX = (SBC7Float4*)gafBC7Weights4x;
	psParams->uiSelectorWeights = 16;
	psParams->uiCompBits = 7;
	psParams->bPBits = true;
	psParams->bSharedPBit = false;
	psParams->bAlpha = true;
	psParams->bPerceptual = psSettings->bPerceptual;
	psParams->bOpaqueAlpha = psSettings->bOpaqueAlpha;
	psParams->uiTexels = 16;
	psParams->psTexels = psTexels;

	memset(&sCellResults6, 0, sizeof(sCellResults6));

	uiBestError = MAX_UINT64;
	uiBestMode = 0;

	if (psSettings->uiModes & (1 << 6))
	{
		sCellResults6.puiSelectors = sResults6.auiSelectors;
		sCellResults6.puiSelectorsTemp = auiSelectorsTemp;

		uiBestError = BC7RoundError(CompressCell(6, psParams, &sCellResults6, psSettings));
		uiBestMode = 6;
	}

	if ((uiBestError > 0) && (psSettings->uiModes & (1 << 5)))
	{
		uiLowAlpha = 255;
		uiHighAlpha = 0;
		for (i = 0; i < 16; i++)
		{
			a = psTexels[i].aui[3];
			uiLowAlpha = BC7MinUint(uiLowAlpha, a);
			uiHighAlpha = BC7MaxUint(uiHighAlpha, a);
		}

		EncodeAlphaMode5(psTexels, psSettings, psParams, uiLowAlpha, uiHighAlpha, &sResults5, &uiMode5Error, &uiMode5AlphaError);

		uiMode5Error = BC7RoundError(uiMode5Error);

		if (uiMode5Error < uiBestError)
		{
			uiBestError = uiMode5Error;
			uiBestMode = 5;
		}
	}

	if ((uiBestError > 0) && (psSettings->uiModes & (1 << 7)))
	{
		uiTrialPartition = BC7EstimatePartition(psTexels, psSettings, psParams->auiWeights, 7);

		psParams->puiSelectorWeights = gauiBC7Weights2;
		psParams->psSelectorWeightsX = (SBC7Float4*)gafBC7Weights2x;
		psParams->uiSelectorWeights = 4;
		psParams->uiCompBits = 5;
		psParams->bPBits = true;
		psParams->bSharedPBit = false;
		psParams->bAlpha = true;

		puiPartition = &gauiBC7Partition2[uiTrialPartition * 16];

		auiSubsetTexels7[0] = 0;
		auiSubsetTexels7[1] = 0;

		for (uiIndex = 0; uiIndex < 16; uiIndex++)
		{
			p = puiPartition[uiIndex];
			aasSubsetColours[p][auiSubsetTexels7[p]] = psTexels[uiIndex];
			aauiSubsetTexelIndex7[p][auiSubsetTexels7[p]] = (uint8)uiIndex;
			auiSubsetTexels7[p]++;
		}

		uiTrialError = 0;
		for (uiSubset = 0; uiSubset < 2; uiSubset++)
		{
			psParams->uiTexels = auiSubsetTexels7[uiSubset];
			psParams->psTexels = &aasSubsetColours[uiSubset][0];

			psResults = &asSubsetResults7[uiSubset];
			psResults->puiSelectors = &aauiSubsetSelectors7[uiSubset][0];
			psResults->puiSelectorsTemp = auiSelectorsTemp;
			uiError = CompressCell(7, psParams, psResults, psSettings);
			uiTrialError += uiError;
			if (BC7RoundError(uiTrialError) > uiBestError)
			{
				break;
			}
		}

		uiMode7TrialError = BC7RoundError(uiTrialError);

		if (uiMode7TrialError < uiBestError)
		{
			//noinspection DeadStore: the best error so far, kept as each mode before keeps it, for a mode tried after this one.
			uiBestError = uiMode7TrialError;
			uiBestMode = 7;
			sResults7.uiMode = 7;
			sResults7.uiPartition = uiTrialPartition;
			sResults7.uiIndexSelector = 0;
			sResults7.uiRotation = 0;
			for (uiSubset = 0; uiSubset < 2; uiSubset++)
			{
				for (i = 0; i < auiSubsetTexels7[uiSubset]; i++)
				{
					sResults7.auiSelectors[aauiSubsetTexelIndex7[uiSubset][i]] = aauiSubsetSelectors7[uiSubset][i];
				}
				sResults7.asLow[uiSubset] = asSubsetResults7[uiSubset].sLow;
				sResults7.asHigh[uiSubset] = asSubsetResults7[uiSubset].sHigh;
				sResults7.aauiPBits[uiSubset][0] = asSubsetResults7[uiSubset].auiPBits[0];
				sResults7.aauiPBits[uiSubset][1] = asSubsetResults7[uiSubset].auiPBits[1];
			}
		}
	}

	if (uiBestMode == 7)
	{
		BC7WriteBlock(puiBlock, &sResults7);
	}
	else if (uiBestMode == 5)
	{
		sResults5.uiMode = 5;
		sResults5.uiPartition = 0;
		sResults5.uiRotation = 0;
		sResults5.uiIndexSelector = 0;

		BC7WriteBlock(puiBlock, &sResults5);
	}
	else if (uiBestMode == 6)
	{
		sResults6.uiMode = 6;
		sResults6.uiPartition = 0;
		sResults6.asLow[0] = sCellResults6.sLow;
		sResults6.asHigh[0] = sCellResults6.sHigh;
		sResults6.aauiPBits[0][0] = sCellResults6.auiPBits[0];
		sResults6.aauiPBits[0][1] = sCellResults6.auiPBits[1];
		sResults6.uiRotation = 0;
		sResults6.uiIndexSelector = 0;

		BC7WriteBlock(puiBlock, &sResults6);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// An opaque block: mode 6, then mode 1 in its best estimated partition
// if that has less error.
//
//////////////////////////////////////////////////////////////////////////
void CBC7Encoder::EncodeOpaqueBlock(uint8* puiBlock, SBC7Colour* psTexels, SBC7Settings* psSettings, SBC7CellParams* psParams)
{
	uint8				auiSelectorsTemp[16];
	SBC7BlockResults	sResults;
	uint64				uiBestError;
	SBC7CellResults		sResults6;
	uint32				uiTrialPartition;
	const uint8*		puiPartition;
	SBC7Colour			aasSubsetColours[2][16];
	uint32				auiSubsetTexels1[2];
	uint8				aauiSubsetTexelIndex1[2][16];
	uint8				aauiSubsetSelectors1[2][16];
	SBC7CellResults		asSubsetResults1[2];
	uint32				uiIndex;
	uint32				p;
	uint64				uiTrialError;
	uint32				uiSubset;
	SBC7CellResults*	psResults;
	uint64				uiError;
	uint64				uiMode1TrialError;
	uint32				i;

	uiBestError = MAX_UINT64;

	psParams->bPerceptual = psSettings->bPerceptual;
	psParams->bOpaqueAlpha = psSettings->bOpaqueAlpha;
	psParams->uiTexels = 16;
	psParams->psTexels = psTexels;
	psParams->bAlpha = false;

	sResults.uiPartition = 0;
	sResults.uiIndexSelector = 0;
	sResults.uiRotation = 0;

	//Mode 6.
	if (psSettings->uiModes & (1 << 6))
	{
		psParams->puiSelectorWeights = gauiBC7Weights4;
		psParams->psSelectorWeightsX = (SBC7Float4*)gafBC7Weights4x;
		psParams->uiSelectorWeights = 16;
		psParams->uiCompBits = 7;
		psParams->bPBits = true;
		psParams->bSharedPBit = false;

		sResults6.puiSelectors = sResults.auiSelectors;
		sResults6.puiSelectorsTemp = auiSelectorsTemp;

		uiBestError = BC7RoundError(CompressCell(6, psParams, &sResults6, psSettings));

		sResults.uiMode = 6;
		sResults.asLow[0] = sResults6.sLow;
		sResults.asHigh[0] = sResults6.sHigh;
		sResults.aauiPBits[0][0] = sResults6.auiPBits[0];
		sResults.aauiPBits[0][1] = sResults6.auiPBits[1];
	}

	//Mode 1.
	if ((uiBestError > 0) && (psSettings->uiPartitions > 0) && (psSettings->uiModes & (1 << 1)))
	{
		uiTrialPartition = BC7EstimatePartition(psTexels, psSettings, psParams->auiWeights, 1);

		psParams->puiSelectorWeights = gauiBC7Weights3;
		psParams->psSelectorWeightsX = (SBC7Float4*)gafBC7Weights3x;
		psParams->uiSelectorWeights = 8;
		psParams->uiCompBits = 6;
		psParams->bPBits = true;
		psParams->bSharedPBit = true;

		puiPartition = &gauiBC7Partition2[uiTrialPartition * 16];

		auiSubsetTexels1[0] = 0;
		auiSubsetTexels1[1] = 0;

		for (uiIndex = 0; uiIndex < 16; uiIndex++)
		{
			p = puiPartition[uiIndex];
			aasSubsetColours[p][auiSubsetTexels1[p]] = psTexels[uiIndex];
			aauiSubsetTexelIndex1[p][auiSubsetTexels1[p]] = (uint8)uiIndex;
			auiSubsetTexels1[p]++;
		}

		uiTrialError = 0;
		for (uiSubset = 0; uiSubset < 2; uiSubset++)
		{
			psParams->uiTexels = auiSubsetTexels1[uiSubset];
			psParams->psTexels = &aasSubsetColours[uiSubset][0];

			psResults = &asSubsetResults1[uiSubset];
			psResults->puiSelectors = &aauiSubsetSelectors1[uiSubset][0];
			psResults->puiSelectorsTemp = auiSelectorsTemp;
			uiError = CompressCell(1, psParams, psResults, psSettings);

			uiTrialError += uiError;
			if (BC7RoundError(uiTrialError) > uiBestError)
			{
				break;
			}
		}

		uiMode1TrialError = BC7RoundError(uiTrialError);
		if (uiMode1TrialError < uiBestError)
		{
			//noinspection DeadStore: the best error so far, kept as each mode before keeps it, for a mode tried after this one.
			uiBestError = uiMode1TrialError;
			sResults.uiMode = 1;
			sResults.uiPartition = uiTrialPartition;
			for (uiSubset = 0; uiSubset < 2; uiSubset++)
			{
				for (i = 0; i < auiSubsetTexels1[uiSubset]; i++)
				{
					sResults.auiSelectors[aauiSubsetTexelIndex1[uiSubset][i]] = aauiSubsetSelectors1[uiSubset][i];
				}
				sResults.asLow[uiSubset] = asSubsetResults1[uiSubset].sLow;
				sResults.asHigh[uiSubset] = asSubsetResults1[uiSubset].sHigh;
				sResults.aauiPBits[uiSubset][0] = asSubsetResults1[uiSubset].auiPBits[0];
			}
		}
	}

	BC7WriteBlock(puiBlock, &sResults);
}


//////////////////////////////////////////////////////////////////////////
//
// Encodes 16 texels, puiRGBA's red, green, blue and alpha bytes a texel
// in rows from the top left (as SupportLib's ARGB32s are in memory), into
// the 16 bytes at puiBlock.  True if a texel's alpha wasn't 255, so the
// alpha modes were used; it's not an error.  Only reads the encoder, so
// several threads may encode with it at once.
//
//////////////////////////////////////////////////////////////////////////
bool CBC7Encoder::Encode(uint8* puiBlock, uint8* puiRGBA, SBC7Settings* psSettings)
{
	SBC7Colour*		psTexels;
	SBC7CellParams	sParams;
	float32			fRedWeight;
	float32			fBlueWeight;
	uint32			i;

	psTexels = (SBC7Colour*)puiRGBA;

	if (psSettings->bPerceptual)
	{
		//ITU-R BT.709's YCbCr.
		fRedWeight = (.5f / (1.0f - .2126f)) * (.5f / (1.0f - .2126f));
		fBlueWeight = (.5f / (1.0f - .0722f)) * (.5f / (1.0f - .0722f));
		sParams.auiWeights[0] = (int32)(psSettings->auiWeights[0] * 4.0f);
		sParams.auiWeights[1] = (int32)(psSettings->auiWeights[1] * 4.0f * fRedWeight);
		sParams.auiWeights[2] = (int32)(psSettings->auiWeights[2] * 4.0f * fBlueWeight);
		sParams.auiWeights[3] = psSettings->auiWeights[3] * 4;
	}
	else
	{
		memcpy(sParams.auiWeights, psSettings->auiWeights, sizeof(sParams.auiWeights));
	}

	for (i = 0; i < 16; i++)
	{
		if (psTexels[i].aui[3] < 255)
		{
			EncodeAlphaBlock(puiBlock, psTexels, psSettings, &sParams);
			return true;
		}
	}
	EncodeOpaqueBlock(puiBlock, psTexels, psSettings, &sParams);
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Encodes an image of iWidth by iHeight texels, 0xAARRGGBB (red in bits
// 16 to 23, as the renderers' texels are), rows from the top, into
// blocks: 4 by 4 texels each, a row of blocks from the left, then the
// next row down; BC7BlocksBytes of them.  A width or height that isn't a
// multiple of 4 has its last blocks filled out by repeating the image's
// last column or row.
//
//////////////////////////////////////////////////////////////////////////
void CBC7Encoder::EncodeTexels(uint8* puiBlocks, uint32* puiTexels, int iWidth, int iHeight, SBC7Settings* psSettings)
{
	int32	iBlocksAcross;
	int32	iBlocksDown;
	int32	iBlockX;
	int32	iBlockY;
	int32	x;
	int32	y;
	int32	iX;
	int32	iY;
	uint32	uiTexel;
	uint8	auiRGBA[BC7_BLOCK_TEXELS * 4];
	uint8*	puiRGBA;
	uint8*	puiBlock;

	iBlocksAcross = (iWidth + 3) / 4;
	iBlocksDown = (iHeight + 3) / 4;
	puiBlock = puiBlocks;
	for (iBlockY = 0; iBlockY < iBlocksDown; iBlockY++)
	{
		for (iBlockX = 0; iBlockX < iBlocksAcross; iBlockX++)
		{
			for (y = 0; y < 4; y++)
			{
				iY = iBlockY * 4 + y;
				if (iY >= iHeight)
				{
					iY = iHeight - 1;
				}
				for (x = 0; x < 4; x++)
				{
					iX = iBlockX * 4 + x;
					if (iX >= iWidth)
					{
						iX = iWidth - 1;
					}
					uiTexel = puiTexels[iY * iWidth + iX];
					puiRGBA = &auiRGBA[(y * 4 + x) * 4];
					puiRGBA[0] = (uint8)(uiTexel >> 16);
					puiRGBA[1] = (uint8)(uiTexel >> 8);
					puiRGBA[2] = (uint8)uiTexel;
					puiRGBA[3] = (uint8)(uiTexel >> 24);
				}
			}
			Encode(puiBlock, auiRGBA, psSettings);
			puiBlock += BC7_BLOCK_BYTES;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The bytes of the blocks of an image iWidth by iHeight texels.
//
//////////////////////////////////////////////////////////////////////////
lsize BC7BlocksBytes(int iWidth, int iHeight)
{
	return (lsize)((iWidth + 3) / 4) * (lsize)((iHeight + 3) / 4) * BC7_BLOCK_BYTES;
}


//////////////////////////////////////////////////////////////////////////
//
// The decoder (bc7enc's bc7decomp.cpp), every mode.
//
//////////////////////////////////////////////////////////////////////////
static inline uint32 BC7Dequantise(uint32 uiValue, uint32 uiPBit, uint32 uiValueBits)
{
	uint32	uiTotalBits;

	uiTotalBits = uiValueBits + 1;
	uiValue = (uiValue << 1) | uiPBit;
	uiValue <<= (8 - uiTotalBits);
	uiValue |= (uiValue >> uiTotalBits);
	return uiValue;
}


static inline uint32 BC7Dequantise(uint32 uiValue, uint32 uiValueBits)
{
	uiValue <<= (8 - uiValueBits);
	uiValue |= (uiValue >> uiValueBits);
	return uiValue;
}


static inline uint32 BC7Interpolate(uint32 l, uint32 h, uint32 w, uint32 uiBits)
{
	switch (uiBits)
	{
	case 2:
		return (l * (64 - gauiBC7Weights2[w]) + h * gauiBC7Weights2[w] + 32) >> 6;
	case 3:
		return (l * (64 - gauiBC7Weights3[w]) + h * gauiBC7Weights3[w] + 32) >> 6;
	case 4:
		return (l * (64 - gauiBC7Weights4[w]) + h * gauiBC7Weights4[w] + 32) >> 6;
	default:
		return 0;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Opens a gap of a zero bit in packed indices where an anchor's index
// has one bit fewer.
//
//////////////////////////////////////////////////////////////////////////
static void BC7InsertWeightZero(uint64* puiIndexBits, uint32 uiBitsPerIndex, uint32 uiOffset)
{
	uint64	uiLowMask;
	uint64	uiHighMask;

	uiLowMask = (((uint64)1) << ((uiBitsPerIndex * (uiOffset + 1)) - 1)) - 1;
	uiHighMask = ~uiLowMask;

	*puiIndexBits = ((*puiIndexBits & uiHighMask) << 1) | (*puiIndexBits & uiLowMask);
}


//////////////////////////////////////////////////////////////////////////
//
// Modes 0 and 2: three subsets.
//
//////////////////////////////////////////////////////////////////////////
static bool BC7DecodeMode0Or2(uint32 uiMode, uint64* puiChunks, SBC7Colour* psTexels)
{
	uint32		uiEndpoints;
	uint32		uiWeightBits;
	uint32		uiWeightMask;
	uint32		uiEndpointBits;
	uint32		uiEndpointMask;
	uint32		uiPBits;
	uint32		uiWeightValues;
	uint32		uiPartitionBits;
	uint32		uiPartitionMask;
	uint64		uiLowChunk;
	uint64		uiHighChunk;
	uint32		uiPartition;
	uint64		auiChannelChunks[3];
	SBC7Colour	asEndpoints[6];
	uint32		c;
	uint64		uiChannelChunk;
	uint32		e;
	uint32		auiPBits[6];
	uint8		uiPBitsChunk;
	uint32		p;
	uint64		uiWeightsChunk;
	uint32		uiAnchor1;
	uint32		uiAnchor2;
	uint32		auiWeights[16];
	uint32		i;
	SBC7Colour	aasBlockColours[3][8];
	uint32		s;

	uiEndpoints = 6;
	uiWeightBits = (uiMode == 0) ? 3 : 2;
	uiWeightMask = ((uint32)1 << uiWeightBits) - 1;
	uiEndpointBits = (uiMode == 0) ? 4 : 5;
	uiEndpointMask = ((uint32)1 << uiEndpointBits) - 1;
	uiPBits = (uiMode == 0) ? 6 : 0;
	uiWeightValues = (uint32)1 << uiWeightBits;
	uiPartitionBits = (uiMode == 0) ? 4 : 6;
	uiPartitionMask = ((uint32)1 << uiPartitionBits) - 1;

	uiLowChunk = puiChunks[0];
	uiHighChunk = puiChunks[1];

	uiPartition = (uint32)((uiLowChunk >> (uiMode + 1)) & uiPartitionMask);

	memset(auiPBits, 0, sizeof(auiPBits));

	if (uiMode == 0)
	{
		auiChannelChunks[0] = uiLowChunk >> 5;
		auiChannelChunks[1] = uiLowChunk >> 29;
		auiChannelChunks[2] = ((uiLowChunk >> 53) | (uiHighChunk << 11));
	}
	else
	{
		auiChannelChunks[0] = uiLowChunk >> 9;
		auiChannelChunks[1] = ((uiLowChunk >> 39) | (uiHighChunk << 25));
		auiChannelChunks[2] = uiHighChunk >> 5;
	}

	for (c = 0; c < 3; c++)
	{
		uiChannelChunk = auiChannelChunks[c];
		for (e = 0; e < uiEndpoints; e++)
		{
			asEndpoints[e].aui[c] = (uint8)(uiChannelChunk & uiEndpointMask);
			uiChannelChunk >>= uiEndpointBits;
		}
	}

	if (uiMode == 0)
	{
		uiPBitsChunk = (uint8)((uiHighChunk >> 13) & 0xff);

		for (p = 0; p < uiPBits; p++)
		{
			auiPBits[p] = (uiPBitsChunk >> p) & 1;
		}
	}

	uiAnchor1 = gauiBC7AnchorThirdSubset1[uiPartition];
	uiAnchor2 = gauiBC7AnchorThirdSubset2[uiPartition];
	uiWeightsChunk = uiHighChunk >> (67 - 16 * uiWeightBits);
	BC7InsertWeightZero(&uiWeightsChunk, uiWeightBits, 0);
	BC7InsertWeightZero(&uiWeightsChunk, uiWeightBits, BC7MinUint(uiAnchor1, uiAnchor2));
	BC7InsertWeightZero(&uiWeightsChunk, uiWeightBits, BC7MaxUint(uiAnchor1, uiAnchor2));

	for (i = 0; i < 16; i++)
	{
		auiWeights[i] = (uint32)(uiWeightsChunk & uiWeightMask);
		uiWeightsChunk >>= uiWeightBits;
	}

	for (e = 0; e < uiEndpoints; e++)
	{
		for (c = 0; c < 4; c++)
		{
			asEndpoints[e].aui[c] = (uint8)((c == 3) ? 255 : (uiPBits ? BC7Dequantise(asEndpoints[e].aui[c], auiPBits[e], uiEndpointBits) : BC7Dequantise(asEndpoints[e].aui[c], uiEndpointBits)));
		}
	}

	for (s = 0; s < 3; s++)
	{
		for (i = 0; i < uiWeightValues; i++)
		{
			for (c = 0; c < 3; c++)
			{
				aasBlockColours[s][i].aui[c] = (uint8)BC7Interpolate(asEndpoints[s * 2 + 0].aui[c], asEndpoints[s * 2 + 1].aui[c], i, uiWeightBits);
			}
			aasBlockColours[s][i].aui[3] = 255;
		}
	}

	for (i = 0; i < 16; i++)
	{
		psTexels[i] = aasBlockColours[gauiBC7Partition3[uiPartition * 16 + i]][auiWeights[i]];
	}

	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Modes 1, 3 and 7: two subsets.
//
//////////////////////////////////////////////////////////////////////////
static bool BC7DecodeMode1Or3Or7(uint32 uiMode, uint64* puiChunks, SBC7Colour* psTexels)
{
	uint32		uiEndpoints;
	uint32		uiChannels;
	uint32		uiWeightBits;
	uint32		uiWeightMask;
	uint32		uiEndpointBits;
	uint32		uiEndpointMask;
	uint32		uiPBits;
	bool		bSharedPBits;
	uint32		uiWeightValues;
	uint64		uiLowChunk;
	uint64		uiHighChunk;
	uint32		uiPartition;
	SBC7Colour	asEndpoints[4];
	uint64		auiChannelChunks[4];
	uint64		uiPChunk;
	uint64		uiWeightChunk;
	uint32		c;
	uint64		uiChannelChunk;
	uint32		e;
	uint32		auiPBits[4];
	uint32		p;
	uint32		auiWeights[16];
	uint32		i;
	SBC7Colour	aasBlockColours[2][8];
	uint32		s;

	uiEndpoints = 4;
	uiChannels = (uiMode == 7) ? 4 : 3;
	uiWeightBits = (uiMode == 1) ? 3 : 2;
	uiWeightMask = ((uint32)1 << uiWeightBits) - 1;
	uiEndpointBits = (uiMode == 7) ? 5 : ((uiMode == 1) ? 6 : 7);
	uiEndpointMask = ((uint32)1 << uiEndpointBits) - 1;
	uiPBits = (uiMode == 1) ? 2 : 4;
	bSharedPBits = (uiMode == 1);
	uiWeightValues = (uint32)1 << uiWeightBits;

	uiLowChunk = puiChunks[0];
	uiHighChunk = puiChunks[1];

	uiPartition = (uint32)((uiLowChunk >> (uiMode + 1)) & 0x3f);

	auiChannelChunks[0] = (uiLowChunk >> (uiMode + 7));
	auiChannelChunks[1] = 0;
	auiChannelChunks[2] = 0;
	auiChannelChunks[3] = 0;
	uiPChunk = 0;
	uiWeightChunk = 0;

	switch (uiMode)
	{
	case 1:
		auiChannelChunks[1] = (uiLowChunk >> 32);
		auiChannelChunks[2] = ((uiLowChunk >> 56) | (uiHighChunk << 8));
		uiPChunk = uiHighChunk >> 16;
		uiWeightChunk = uiHighChunk >> 18;
		break;
	case 3:
		auiChannelChunks[1] = ((uiLowChunk >> 38) | (uiHighChunk << 26));
		auiChannelChunks[2] = uiHighChunk >> 2;
		uiPChunk = uiHighChunk >> 30;
		uiWeightChunk = uiHighChunk >> 34;
		break;
	case 7:
		auiChannelChunks[1] = uiLowChunk >> 34;
		auiChannelChunks[2] = ((uiLowChunk >> 54) | (uiHighChunk << 10));
		auiChannelChunks[3] = uiHighChunk >> 10;
		uiPChunk = (uiHighChunk >> 30);
		uiWeightChunk = (uiHighChunk >> 34);
		break;
	default:
		return false;
	}

	for (c = 0; c < uiChannels; c++)
	{
		uiChannelChunk = auiChannelChunks[c];
		for (e = 0; e < uiEndpoints; e++)
		{
			asEndpoints[e].aui[c] = (uint8)(uiChannelChunk & uiEndpointMask);
			uiChannelChunk >>= uiEndpointBits;
		}
	}

	for (p = 0; p < uiPBits; p++)
	{
		auiPBits[p] = (uint32)((uiPChunk >> p) & 1);
	}

	BC7InsertWeightZero(&uiWeightChunk, uiWeightBits, 0);
	BC7InsertWeightZero(&uiWeightChunk, uiWeightBits, gauiBC7AnchorSecondSubset[uiPartition]);

	for (i = 0; i < 16; i++)
	{
		auiWeights[i] = (uint32)(uiWeightChunk & uiWeightMask);
		uiWeightChunk >>= uiWeightBits;
	}

	for (e = 0; e < uiEndpoints; e++)
	{
		for (c = 0; c < 4; c++)
		{
			asEndpoints[e].aui[c] = (uint8)((uiMode != 7U && c == 3U) ? 255 : BC7Dequantise(asEndpoints[e].aui[c], auiPBits[bSharedPBits ? (e >> 1) : e], uiEndpointBits));
		}
	}

	for (s = 0; s < 2; s++)
	{
		for (i = 0; i < uiWeightValues; i++)
		{
			for (c = 0; c < uiChannels; c++)
			{
				aasBlockColours[s][i].aui[c] = (uint8)BC7Interpolate(asEndpoints[s * 2 + 0].aui[c], asEndpoints[s * 2 + 1].aui[c], i, uiWeightBits);
			}
			if (uiChannels == 3)
			{
				aasBlockColours[s][i].aui[3] = 255;
			}
		}
	}

	for (i = 0; i < 16; i++)
	{
		psTexels[i] = aasBlockColours[gauiBC7Partition2[uiPartition * 16 + i]][auiWeights[i]];
	}

	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Modes 4 and 5: one subset, alpha's indices apart from colour's, and a
// channel that may be swapped with alpha.
//
//////////////////////////////////////////////////////////////////////////
static bool BC7DecodeMode4Or5(uint32 uiMode, uint64* puiChunks, SBC7Colour* psTexels)
{
	uint32		uiEndpoints;
	uint32		uiWeightBits;
	uint32		uiWeightMask;
	uint32		uiAlphaWeightBits;
	uint32		uiAlphaWeightMask;
	uint32		uiEndpointBits;
	uint32		uiEndpointMask;
	uint32		uiAlphaEndpointBits;
	uint32		uiAlphaEndpointMask;
	uint64		uiLowChunk;
	uint64		uiHighChunk;
	uint32		uiRotation;
	uint32		uiIndexMode;
	uint64		uiColourBits;
	SBC7Colour	asEndpoints[2];
	uint32		c;
	uint32		e;
	uint64		uiRGBWeightsChunk;
	uint64		uiAlphaWeightsChunk;
	uint64		uiTemp;
	uint32		auiWeightBits[2];
	uint32		auiWeightMask[2];
	uint32		auiWeights[16];
	uint32		auiAlphaWeights[16];
	uint32		i;
	SBC7Colour	asBlockColours[8];
	uint8		uiSwap;

	uiEndpoints = 2;
	uiWeightBits = 2;
	uiWeightMask = ((uint32)1 << uiWeightBits) - 1;
	uiAlphaWeightBits = (uiMode == 4) ? 3 : 2;
	uiAlphaWeightMask = ((uint32)1 << uiAlphaWeightBits) - 1;
	uiEndpointBits = (uiMode == 4) ? 5 : 7;
	uiEndpointMask = ((uint32)1 << uiEndpointBits) - 1;
	uiAlphaEndpointBits = (uiMode == 4) ? 6 : 8;
	uiAlphaEndpointMask = ((uint32)1 << uiAlphaEndpointBits) - 1;

	uiLowChunk = puiChunks[0];
	uiHighChunk = puiChunks[1];

	uiRotation = (uint32)((uiLowChunk >> (uiMode + 1)) & 0x3);
	uiIndexMode = (uiMode == 4) ? (uint32)((uiLowChunk >> 7) & 1) : 0;

	uiColourBits = uiLowChunk >> 8;

	for (c = 0; c < 3; c++)
	{
		for (e = 0; e < uiEndpoints; e++)
		{
			asEndpoints[e].aui[c] = (uint8)(uiColourBits & uiEndpointMask);
			uiColourBits >>= uiEndpointBits;
		}
	}

	if (uiMode == 4)
	{
		asEndpoints[0].aui[3] = (uint8)(uiColourBits & uiAlphaEndpointMask);
		asEndpoints[1].aui[3] = (uint8)((uiColourBits >> uiAlphaEndpointBits) & uiAlphaEndpointMask);
		uiRGBWeightsChunk = ((uiLowChunk >> 50) | (uiHighChunk << 14));
		uiAlphaWeightsChunk = uiHighChunk >> 17;
	}
	else if (uiMode == 5)
	{
		asEndpoints[0].aui[3] = (uint8)(uiColourBits & uiAlphaEndpointMask);
		asEndpoints[1].aui[3] = (uint8)(((uiLowChunk >> 58) | (uiHighChunk << 6)) & uiAlphaEndpointMask);
		uiRGBWeightsChunk = uiHighChunk >> 2;
		uiAlphaWeightsChunk = uiHighChunk >> 33;
	}
	else
	{
		return false;
	}

	BC7InsertWeightZero(&uiRGBWeightsChunk, uiWeightBits, 0);
	BC7InsertWeightZero(&uiAlphaWeightsChunk, uiAlphaWeightBits, 0);

	auiWeightBits[0] = uiIndexMode ? uiAlphaWeightBits : uiWeightBits;
	auiWeightBits[1] = uiIndexMode ? uiWeightBits : uiAlphaWeightBits;
	auiWeightMask[0] = uiIndexMode ? uiAlphaWeightMask : uiWeightMask;
	auiWeightMask[1] = uiIndexMode ? uiWeightMask : uiAlphaWeightMask;

	if (uiIndexMode)
	{
		uiTemp = uiRGBWeightsChunk;
		uiRGBWeightsChunk = uiAlphaWeightsChunk;
		uiAlphaWeightsChunk = uiTemp;
	}

	for (i = 0; i < 16; i++)
	{
		auiWeights[i] = (uint32)(uiRGBWeightsChunk & auiWeightMask[0]);
		uiRGBWeightsChunk >>= auiWeightBits[0];
	}

	for (i = 0; i < 16; i++)
	{
		auiAlphaWeights[i] = (uint32)(uiAlphaWeightsChunk & auiWeightMask[1]);
		uiAlphaWeightsChunk >>= auiWeightBits[1];
	}

	for (e = 0; e < uiEndpoints; e++)
	{
		for (c = 0; c < 4; c++)
		{
			asEndpoints[e].aui[c] = (uint8)BC7Dequantise(asEndpoints[e].aui[c], (c == 3) ? uiAlphaEndpointBits : uiEndpointBits);
		}
	}

	for (i = 0; i < (1U << auiWeightBits[0]); i++)
	{
		for (c = 0; c < 3; c++)
		{
			asBlockColours[i].aui[c] = (uint8)BC7Interpolate(asEndpoints[0].aui[c], asEndpoints[1].aui[c], i, auiWeightBits[0]);
		}
	}

	for (i = 0; i < (1U << auiWeightBits[1]); i++)
	{
		asBlockColours[i].aui[3] = (uint8)BC7Interpolate(asEndpoints[0].aui[3], asEndpoints[1].aui[3], i, auiWeightBits[1]);
	}

	for (i = 0; i < 16; i++)
	{
		psTexels[i] = asBlockColours[auiWeights[i]];
		psTexels[i].aui[3] = asBlockColours[auiAlphaWeights[i]].aui[3];
		if (uiRotation >= 1)
		{
			uiSwap = psTexels[i].aui[3];
			psTexels[i].aui[3] = psTexels[i].aui[uiRotation - 1];
			psTexels[i].aui[uiRotation - 1] = uiSwap;
		}
	}

	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Mode 6: one subset of 7 bit endpoints with a p bit each, 4 bit
// indices.  Bits 0 to 6 the mode, then red, green, blue and alpha's two
// endpoints, 7 bits each, then the two p bits, then the indices, the
// first (an anchor) of 3 bits.
//
//////////////////////////////////////////////////////////////////////////
static bool BC7DecodeMode6(uint64* puiChunks, SBC7Colour* psTexels)
{
	uint64		uiLow;
	uint64		uiHigh;
	uint32		uiP0;
	uint32		uiP1;
	uint32		r0, g0, b0, a0;
	uint32		r1, g1, b1, a1;
	SBC7Colour	asValues[16];
	uint32		i;
	uint32		w;
	uint32		iw;
	uint32		uiSelector;

	uiLow = puiChunks[0];
	uiHigh = puiChunks[1];

	if ((uiLow & 0x7f) != (1 << 6))
	{
		return false;
	}

	uiP0 = (uint32)(uiLow >> 63);
	uiP1 = (uint32)(uiHigh & 1);
	r0 = (uint32)(((uiLow >> 7) & 0x7f) << 1) | uiP0;
	r1 = (uint32)(((uiLow >> 14) & 0x7f) << 1) | uiP1;
	g0 = (uint32)(((uiLow >> 21) & 0x7f) << 1) | uiP0;
	g1 = (uint32)(((uiLow >> 28) & 0x7f) << 1) | uiP1;
	b0 = (uint32)(((uiLow >> 35) & 0x7f) << 1) | uiP0;
	b1 = (uint32)(((uiLow >> 42) & 0x7f) << 1) | uiP1;
	a0 = (uint32)(((uiLow >> 49) & 0x7f) << 1) | uiP0;
	a1 = (uint32)(((uiLow >> 56) & 0x7f) << 1) | uiP1;

	for (i = 0; i < 16; i++)
	{
		w = gauiBC7Weights4[i];
		iw = 64 - w;
		BC7SetColour(&asValues[i], (r0 * iw + r1 * w + 32) >> 6, (g0 * iw + g1 * w + 32) >> 6, (b0 * iw + b1 * w + 32) >> 6, (a0 * iw + a1 * w + 32) >> 6);
	}

	psTexels[0] = asValues[(uint32)((uiHigh >> 1) & 0x7)];
	for (i = 1; i < 16; i++)
	{
		uiSelector = (uint32)((uiHigh >> (4 * i)) & 0xf);
		psTexels[i] = asValues[uiSelector];
	}

	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// Decodes the BC7 block at puiBlock into 16 texels, puiRGBA's red,
// green, blue and alpha bytes a texel in rows from the top left.  False,
// every byte 0, for the reserved mode (a first byte of 0).
//
//////////////////////////////////////////////////////////////////////////
bool BC7Decode(uint8* puiRGBA, uint8* puiBlock)
{
	SBC7Colour*	psTexels;
	uint32		uiMode;
	uint64		auiChunks[2];
	int32		iChunk;
	int32		iByte;

	psTexels = (SBC7Colour*)puiRGBA;

	uiMode = 0;
	while ((uiMode < 8) && ((puiBlock[0] & (1 << uiMode)) == 0))
	{
		uiMode++;
	}

	for (iChunk = 0; iChunk < 2; iChunk++)
	{
		auiChunks[iChunk] = 0;
		for (iByte = 0; iByte < 8; iByte++)
		{
			auiChunks[iChunk] |= ((uint64)puiBlock[iChunk * 8 + iByte]) << (iByte * 8);
		}
	}

	switch (uiMode)
	{
	case 0:
	case 2:
		return BC7DecodeMode0Or2(uiMode, auiChunks, psTexels);
	case 1:
	case 3:
	case 7:
		return BC7DecodeMode1Or3Or7(uiMode, auiChunks, psTexels);
	case 4:
	case 5:
		return BC7DecodeMode4Or5(uiMode, auiChunks, psTexels);
	case 6:
		return BC7DecodeMode6(auiChunks, psTexels);
	default:
		memset(puiRGBA, 0, BC7_BLOCK_TEXELS * 4);
		return false;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Decodes blocks laid out as CBC7Encoder::EncodeTexels writes them into
// an image of iWidth by iHeight 0xAARRGGBB texels.  Where the width or
// height isn't a multiple of 4, the last blocks' texels past the image
// are left out.
//
//////////////////////////////////////////////////////////////////////////
void BC7DecodeTexels(uint32* puiTexels, uint8* puiBlocks, int iWidth, int iHeight)
{
	int32	iBlocksAcross;
	int32	iBlocksDown;
	int32	iBlockX;
	int32	iBlockY;
	int32	x;
	int32	y;
	int32	iX;
	int32	iY;
	uint8	auiRGBA[BC7_BLOCK_TEXELS * 4];
	uint8*	puiRGBA;
	uint8*	puiBlock;

	iBlocksAcross = (iWidth + 3) / 4;
	iBlocksDown = (iHeight + 3) / 4;
	puiBlock = puiBlocks;
	for (iBlockY = 0; iBlockY < iBlocksDown; iBlockY++)
	{
		for (iBlockX = 0; iBlockX < iBlocksAcross; iBlockX++)
		{
			BC7Decode(auiRGBA, puiBlock);
			puiBlock += BC7_BLOCK_BYTES;
			for (y = 0; y < 4; y++)
			{
				iY = iBlockY * 4 + y;
				if (iY < iHeight)
				{
					for (x = 0; x < 4; x++)
					{
						iX = iBlockX * 4 + x;
						if (iX < iWidth)
						{
							puiRGBA = &auiRGBA[(y * 4 + x) * 4];
							puiTexels[iY * iWidth + iX] = ((uint32)puiRGBA[3] << 24) | ((uint32)puiRGBA[0] << 16) | ((uint32)puiRGBA[1] << 8) | (uint32)puiRGBA[2];
						}
					}
				}
			}
		}
	}
}

