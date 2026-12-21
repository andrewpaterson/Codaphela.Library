/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela RenderLib

Codaphela RenderLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela RenderLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela RenderLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __PARTICLE_QUADS_H__
#define __PARTICLE_QUADS_H__
#include "BaseLib/Float32Vec2.h"
#include "BaseLib/Float32Vec3.h"
#include "SupportLib/ColourARGB32.h"
#include "StandardLib/Pointer.h"
#include "SupportLib/Material.h"
#include "SupportLib/Mesh.h"
#include "SupportLib/SceneParticles.h"


//A particle with no radius in its set's file is this wide each way from its middle.
#define PARTICLE_DEFAULT_RADIUS		0.01f

//The side of the images MakeParticleMaterial makes.
#define PARTICLE_IMAGE_SIZE			32


//Particles as both renderers draw them: each a square facing the eye, its half side the particle's radius, two triangles in pcMesh,
//which is empty (OPMalloc'd for them).  psRight and psUp are the eye's right and up, units, so the squares are drawn front on.  Each
//square's corners are the particle's colour times its intensity (white and one for those its set hasn't), and its UVs the whole
//of pMaterial's diffuse image, the top of the image at the top of the square, or the particle's cell of it (mafCells).  Its faces are of pMaterial, which a renderer
//draws as its opacity says: an additive one adds them (stars, sparks), others blend them by their alpha.  The renderers draw
//them unlit: their colour is their own.
//
//A particle is never smaller across than fMinPerDepth times how far in front of psEye it is (along psForward, a unit), so one
//smaller than a pixel still covers one: a frame gives what a pixel and a half is at a depth of one (0 for none).
//
//Particle i's square is the mesh's corners 4i to 4i + 3.  MakeParticleCorners puts them where MakeParticleQuads would for another
//eye, into asCorners (four for each particle), so a renderer can keep what it made from the mesh and move only its corners: the
//colours, UVs and faces depend on the particles alone.  MakeParticleLooks puts each corner's colour and UV where MakeParticleQuads
//would, into auiColours and asUVs (four for each particle, either NULL for none), for particles whose colours or cells changed.
void			MakeParticleQuads(CMesh* pcMesh, CSceneParticles* pcParticles, SFloat32Vec3* psRight, SFloat32Vec3* psUp, Ptr<CMaterial> pMaterial, SFloat32Vec3* psEye, SFloat32Vec3* psForward, float32 fMinPerDepth);
void			MakeParticleCorners(SFloat32Vec3* asCorners, CSceneParticles* pcParticles, SFloat32Vec3* psRight, SFloat32Vec3* psUp, SFloat32Vec3* psEye, SFloat32Vec3* psForward, float32 fMinPerDepth);
void			MakeParticleLooks(ARGB32* auiColours, SFloat32Vec2* asUVs, CSceneParticles* pcParticles);
float32			ParticleMinPerDepth(float32 fFOV, int32 iWidth);

//What particles are drawn with: bGlow, a soft white glow fading to black at its edge, added to what's behind (MO_Additive), as
//Goober's stars are; or a plain white disc, blended by its alpha (MO_Translucent), for particles with no material.  Made by code,
//PARTICLE_IMAGE_SIZE texels square.
Ptr<CMaterial>	MakeParticleMaterial(ELifetime eLifetime, bool bGlow);


#endif // __PARTICLE_QUADS_H__

