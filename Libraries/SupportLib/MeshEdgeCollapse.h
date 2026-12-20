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
#ifndef __MESH_EDGE_COLLAPSE_H__
#define __MESH_EDGE_COLLAPSE_H__
#include "MeshModifier.h"


//Makes a mesh simpler by joining the two ends of an edge, the one that changes its shape least first, for as long as that
//keeps its corners within fMaxError of the planes of the faces they came from.  It is quadric edge collapse (Garland and
//Heckbert 1997, with their planes along open edges from 1998) with probabilistic quadrics (Trettner and Kobbelt 2020), so
//a flat area has a best position as readily as a curved one.
//
//fMaxError isn't a limit on how far a surface moves, as the middle of a large new face can be further from what was there
//than its corners are.  Only connected corners join, so parts that don't touch stay apart; a closed part keeps at least
//four faces, and an open one, such as a flap, at least one.  Corners that are only near each other aren't connected:
//use CMeshWeldCorners first on what's exported from CAD.  A face keeps its colour, name and material.  An edge between
//faces of different colours or materials stays where it is, as an open edge does.
//
//UVs and corner normals belong to face corners.  Where the faces either side of an edge have a different UV in any
//layer, or a different normal, at either end, the edge is a seam: it stays where it is, and they keep theirs.  They're
//compared by value, exactly, so values that differ only by rounding are a seam (put them on a grid first with
//CMeshQuantise); no UVs and a flat normal are values too.  A corner with no seam at it can join another at a new place,
//and its faces get the UVs and normal there, mixed from the face it's on, the normal a unit long.  A corner on a seam
//joins only along it, and a corner with none only into one across no seam, where the corner it joins is, its faces
//taking that corner's UVs and normal on their side.  A corner where seams meet or end stays.  A join that would turn a
//UV triangle over isn't made, nor one that would leave a corner's normal facing away from its face when it didn't
//before, as the face would be lit from behind.
//
//fUVWeight and fNormalWeight let UVs and normals choose where two corners with no seam join, and what they get there
//(Hoppe 1999): each such corner's quadric also holds, for its faces, how far a UV or normal is from what the face makes of
//it at a place, and the place and values that cost least are found together.  Each is first put in the mesh's units (a
//UV by how long the mesh's edges are against their lengths in UV, a normal by an edge's average length), so a weight
//means the same on any mesh; 0.3 and 1 are where to start.  With those, a sphere of 32 by 16 simplified with fMaxError a
//tenth of its radius keeps its UVs half as far from its true mapping on average and 13 times nearer at the worst, and its
//normals 6 times nearer (TestMeshEdgeCollapseAttributesSphere); with a small fMaxError they change little.
//Their error adds to a join's cost, so joins that move UVs least go first, but fMaxError limits the shape alone: a join
//the shape allows is made where the shape alone costs least if the attributes' place is too far.  0 leaves them out, and
//a corner's UVs and normal are then mixed where it goes.
//
//A corner that joins another where it is keeps its weights; one at a new place gets the weights there, those of the face
//it's on mixed as the face mixes them.  A join is made only if, where each of the two corners was, the weights the faces
//made at the join give there differ by no more than fMaxWeightChange from that corner's: the sum, over every matrix either
//uses, of the difference between its weights (0 for the same weights, 2 for none in common).  So a joint keeps the corners
//that make it bend, and the corners either side of it stay where they are.
class CMeshEdgeCollapse : public CMeshModifier
{
CONSTRUCTABLE(CMeshEdgeCollapse);
DESTRUCTABLE(CMeshEdgeCollapse);
protected:
	float32		mfMaxError;  //In the mesh's own units.
	float32		mfMaxWeightChange;
	float32		mfUVWeight;
	float32		mfNormalWeight;

public:
	void		Init(float32 fMaxError, float32 fMaxWeightChange, float32 fUVWeight, float32 fNormalWeight);
	void		Class(void) override;

	Ptr<CMesh>	Modify(ELifetime eLifetime, Ptr<CMesh> pMesh) override;

	float32		GetMaxError(void) const;
	float32		GetMaxWeightChange(void) const;
	float32		GetUVWeight(void) const;
	float32		GetNormalWeight(void) const;

protected:
	const SMeshModifierParameter*	GetParameters(int32* piNumParameters) override;
	float64							ReadParameter(int32 iIndex) override;
	void							WriteParameter(int32 iIndex, float64 fValue) override;
};


#endif // __MESH_EDGE_COLLAPSE_H__
