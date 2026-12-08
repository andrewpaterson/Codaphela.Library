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

** ------------------------------------------------------------------------ **/
#ifndef __SCENE_PARTICLES_H__
#define __SCENE_PARTICLES_H__
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/Chars.h"
#include "StandardLib/Object.h"
#include "StandardLib/Pointer.h"
#include "Material.h"


typedef CArrayLargeTemplate<float32>	CArrayParticleFloat;  //Large: can pass 64KB with a 16 bit size (W65C816).


//Points, as a field of stars is.  mafPositions and mafColours have three floats for each of them.  Any but mafPositions can be empty.
//Each is drawn as a square facing the eye, its half side its radius, of its material's diffuse image tinted by its colour times
//its intensity, blended as the material's opacity says (MO_Additive adds).  With no material it's a plain white disc.
//
//mafCells has four floats for each: the part of the image the square shows, its left u, top v, right u and bottom v (v 0 the top of
//the image), so a particle can show one cell of a strip of frames, as an explosion does.  Empty, each shows the whole image.
//
//Particles that age change as the program runs: their positions, colours, intensities and cells can be changed between frames,
//and the renderers draw them as they are then.  mafCells isn't kept in a scene file.
class CSceneParticles : public CObject
{
CONSTRUCTABLE(CSceneParticles);
DESTRUCTABLE(CSceneParticles);
public:
	CChars				mszName;
	CArrayParticleFloat	mafPositions;
	CArrayParticleFloat	mafColours;
	CArrayParticleFloat	mafRadii;
	CArrayParticleFloat	mafIntensities;
	CArrayParticleFloat	mafCells;
	Ptr<CMaterial>		mpMaterial;

	void	Init(void);
	void	Free(void) override;
	void	Class(void) override;

	lsize	NumParticles(void) const;
};


#endif // __SCENE_PARTICLES_H__

