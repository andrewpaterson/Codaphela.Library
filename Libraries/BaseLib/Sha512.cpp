/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela BaseLib

Codaphela BaseLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela BaseLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela BaseLib.  If not, see <http://www.gnu.org/licenses/>.

Microsoft Windows is Copyright Microsoft Corporation

** ------------------------------------------------------------------------ **/
#include <string.h>
#include "Sha512.h"


#define SHA_512_ROUNDS			80
#define SHA_512_WORDS			8
#define SHA_512_LENGTH_SIZE		16		//Bytes of the message's length in bits, at the end of the last block.


//The first 64 bits of the fractions of the square roots of the first 8 primes.
static const uint64	gauiSha512Start[SHA_512_WORDS] =
{
	0x6a09e667f3bcc908ull, 0xbb67ae8584caa73bull, 0x3c6ef372fe94f82bull, 0xa54ff53a5f1d36f1ull,
	0x510e527fade682d1ull, 0x9b05688c2b3e6c1full, 0x1f83d9abfb41bd6bull, 0x5be0cd19137e2179ull,
};


//And of the cube roots of the first 80.
static const uint64	gauiSha512Rounds[SHA_512_ROUNDS] =
{
	0x428a2f98d728ae22ull, 0x7137449123ef65cdull, 0xb5c0fbcfec4d3b2full, 0xe9b5dba58189dbbcull,
	0x3956c25bf348b538ull, 0x59f111f1b605d019ull, 0x923f82a4af194f9bull, 0xab1c5ed5da6d8118ull,
	0xd807aa98a3030242ull, 0x12835b0145706fbeull, 0x243185be4ee4b28cull, 0x550c7dc3d5ffb4e2ull,
	0x72be5d74f27b896full, 0x80deb1fe3b1696b1ull, 0x9bdc06a725c71235ull, 0xc19bf174cf692694ull,
	0xe49b69c19ef14ad2ull, 0xefbe4786384f25e3ull, 0x0fc19dc68b8cd5b5ull, 0x240ca1cc77ac9c65ull,
	0x2de92c6f592b0275ull, 0x4a7484aa6ea6e483ull, 0x5cb0a9dcbd41fbd4ull, 0x76f988da831153b5ull,
	0x983e5152ee66dfabull, 0xa831c66d2db43210ull, 0xb00327c898fb213full, 0xbf597fc7beef0ee4ull,
	0xc6e00bf33da88fc2ull, 0xd5a79147930aa725ull, 0x06ca6351e003826full, 0x142929670a0e6e70ull,
	0x27b70a8546d22ffcull, 0x2e1b21385c26c926ull, 0x4d2c6dfc5ac42aedull, 0x53380d139d95b3dfull,
	0x650a73548baf63deull, 0x766a0abb3c77b2a8ull, 0x81c2c92e47edaee6ull, 0x92722c851482353bull,
	0xa2bfe8a14cf10364ull, 0xa81a664bbc423001ull, 0xc24b8b70d0f89791ull, 0xc76c51a30654be30ull,
	0xd192e819d6ef5218ull, 0xd69906245565a910ull, 0xf40e35855771202aull, 0x106aa07032bbd1b8ull,
	0x19a4c116b8d2d0c8ull, 0x1e376c085141ab53ull, 0x2748774cdf8eeb99ull, 0x34b0bcb5e19b48a8ull,
	0x391c0cb3c5c95a63ull, 0x4ed8aa4ae3418acbull, 0x5b9cca4f7763e373ull, 0x682e6ff3d6b2b8a3ull,
	0x748f82ee5defb2fcull, 0x78a5636f43172f60ull, 0x84c87814a1f0ab72ull, 0x8cc702081a6439ecull,
	0x90befffa23631e28ull, 0xa4506cebde82bde9ull, 0xbef9a3f7b2c67915ull, 0xc67178f2e372532bull,
	0xca273eceea26619cull, 0xd186b8c721c0c207ull, 0xeada7dd6cde0eb1eull, 0xf57d4f7fee6ed178ull,
	0x06f067aa72176fbaull, 0x0a637dc5a2c898a6ull, 0x113f9804bef90daeull, 0x1b710b35131c471bull,
	0x28db77f523047d84ull, 0x32caab7b40c72493ull, 0x3c9ebe0a15c9bebcull, 0x431d67c49c100d4cull,
	0x4cc5d4becb3e42b6ull, 0x597f299cfc657e2aull, 0x5fcb6fab3ad6faecull, 0x6c44198c4a475817ull,
};


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static uint64 Sha512Rotate(uint64 ui, uint16 uiBits)
{
	return (ui >> uiBits) | (ui << (64 - uiBits));
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
static void Sha512Block(uint64* auiHash, const uint8* auiBlock)
{
	uint64	auiWords[SHA_512_ROUNDS];
	uint64	aui[SHA_512_WORDS];
	uint64	uiFirst;
	uint64	uiSecond;
	uint16	i;
	uint16	j;

	for (i = 0; i < 16; i++)
	{
		auiWords[i] = 0;
		for (j = 0; j < 8; j++)
		{
			auiWords[i] = (auiWords[i] << 8) | auiBlock[i * 8 + j];
		}
	}
	for (i = 16; i < SHA_512_ROUNDS; i++)
	{
		uiFirst = Sha512Rotate(auiWords[i - 15], 1) ^ Sha512Rotate(auiWords[i - 15], 8) ^ (auiWords[i - 15] >> 7);
		uiSecond = Sha512Rotate(auiWords[i - 2], 19) ^ Sha512Rotate(auiWords[i - 2], 61) ^ (auiWords[i - 2] >> 6);
		auiWords[i] = auiWords[i - 16] + uiFirst + auiWords[i - 7] + uiSecond;
	}

	memcpy(aui, auiHash, sizeof(aui));
	for (i = 0; i < SHA_512_ROUNDS; i++)
	{
		uiFirst = Sha512Rotate(aui[4], 14) ^ Sha512Rotate(aui[4], 18) ^ Sha512Rotate(aui[4], 41);
		uiFirst += aui[7] + ((aui[4] & aui[5]) ^ (~aui[4] & aui[6])) + gauiSha512Rounds[i] + auiWords[i];
		uiSecond = Sha512Rotate(aui[0], 28) ^ Sha512Rotate(aui[0], 34) ^ Sha512Rotate(aui[0], 39);
		uiSecond += (aui[0] & aui[1]) ^ (aui[0] & aui[2]) ^ (aui[1] & aui[2]);
		for (j = SHA_512_WORDS - 1; j > 0; j--)
		{
			aui[j] = aui[j - 1];
		}
		aui[4] += uiFirst;
		aui[0] = uiFirst + uiSecond;
	}
	for (i = 0; i < SHA_512_WORDS; i++)
	{
		auiHash[i] += aui[i];
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//
//////////////////////////////////////////////////////////////////////////
void Sha512(const void* pvData, size uiLength, uint8* auiDigest)
{
	const uint8*	puiData;
	uint64			auiHash[SHA_512_WORDS];
	uint8			auiLast[SHA_512_BLOCK_SIZE * 2];
	size			uiLeft;
	size			uiEnd;
	size			ui;

	puiData = (const uint8*)pvData;
	memcpy(auiHash, gauiSha512Start, sizeof(auiHash));
	for (uiLeft = uiLength; uiLeft >= SHA_512_BLOCK_SIZE; uiLeft -= SHA_512_BLOCK_SIZE)
	{
		Sha512Block(auiHash, puiData);
		puiData += SHA_512_BLOCK_SIZE;
	}

	//What's left, a bit that's set, zeros, and the length in bits at the end of a block: one more block if it doesn't fit.
	memset(auiLast, 0, sizeof(auiLast));
	if (uiLeft != 0)
	{
		memcpy(auiLast, puiData, uiLeft);
	}
	auiLast[uiLeft] = 0x80;
	uiEnd = (uiLeft + 1 + SHA_512_LENGTH_SIZE <= SHA_512_BLOCK_SIZE) ? SHA_512_BLOCK_SIZE : SHA_512_BLOCK_SIZE * 2;
	for (ui = 0; ui < 8; ui++)
	{
		auiLast[uiEnd - 1 - ui] = (uint8)(((uint64)uiLength << 3) >> (ui * 8));
	}
	auiLast[uiEnd - 9] = (uint8)((uint64)uiLength >> 61);
	for (ui = 0; ui < uiEnd; ui += SHA_512_BLOCK_SIZE)
	{
		Sha512Block(auiHash, &auiLast[ui]);
	}

	for (ui = 0; ui < SHA_512_DIGEST_SIZE; ui++)
	{
		auiDigest[ui] = (uint8)(auiHash[ui / 8] >> (56 - (ui % 8) * 8));
	}
}
