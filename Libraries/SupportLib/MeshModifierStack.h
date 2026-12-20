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
#ifndef __MESH_MODIFIER_STACK_H__
#define __MESH_MODIFIER_STACK_H__
#include "BaseLib/ArrayInt.h"
#include "BaseLib/StringHelper.h"
#include "StandardLib/Array.h"
#include "StandardLib/Objects.h"
#include "MeshModifier.h"


#define MESH_MODIFIER_STACK_ALL		-1		//SetShown's count for every modifier.
#define MESH_MODIFIER_ENABLED		1		//A modifier's flags: it's on (SetEnabled),
#define MESH_MODIFIER_ALWAYS_SHOWN	2		//and it runs though it's past SetShown's count (SetAlwaysShown).


//The stack holds a source mesh and GetOutput runs it up through the modifiers: Source | Modifier 0 | Modifier 1 | etc...
//The source isn't changed until Flatten makes the output the new source.  With no source it starts from an empty mesh.
//A CMeshEditor's stack has its mesh as its source.
//
//NumChanges goes up whenever what the modifiers do changes: one is added, Touch says one's settings changed, or they're
//removed or flattened.  ClearOutput only lets the output go, to be made again the same.
//
//SetOutput gives it an output made elsewhere, as its modifiers would make it of its source: on another thread, from
//copies of them, so that the thread which draws needn't wait for it (HCP65-Sculpt's CSculptBaker).  It counts as a
//change, and is kept as GetOutput's until the next one or ClearOutput, after which GetOutput makes its own.
//
//A modifier can be inserted anywhere, removed and moved, and turned off and on (SetEnabled): one that is off stays in the
//stack and is passed over.  The flags are the stack's, one for each modifier, so a modifier in several stacks (an
//instanced one) is on or off in each as it's set there.  SetShown makes the output of the first so many modifiers only, as
//3ds Max's "Show end result" off does, for whoever draws it; MESH_MODIFIER_STACK_ALL, the default, makes it of them all.
//A modifier SetAlwaysShown says is always shown runs though it's past the count, if it's on: one that finishes the mesh
//for whoever draws it whatever is shown of the rest (HCP65-Sculpt's unwrap and bake).  The count is kept as it is when
//modifiers are inserted, removed or moved: whoever set it sets it again.  Each of these is a change, and the flags and the
//count are saved with the stack, the flags as each modifier's bits (MESH_MODIFIER_ENABLED, MESH_MODIFIER_ALWAYS_SHOWN).
//Flatten makes the output shown the new source.
class CMeshEditor;
class CMeshModifierStack : public CObject
{
CONSTRUCTABLE(CMeshModifierStack);
DESTRUCTABLE(CMeshModifierStack);
protected:
	CArray<CMeshModifier>	maModifiers;  //Mesh | Modifier 0 | Modifier 1 | etc...
	CArrayInt				maiEnabled;  //Each modifier's flags, at the same index: MESH_MODIFIER_ENABLED and MESH_MODIFIER_ALWAYS_SHOWN.
	int32					miShown;  //How many modifiers the output is made of, MESH_MODIFIER_STACK_ALL for all.
	Ptr<CMesh>				mpSource;
	Ptr<CMesh>				mpOutput;
	size					muiChanges;

public:
	void	Init(Ptr<CMesh> pSource = NULL);
	void	Free(void) override;
	void	Class(void) override;

	bool	Load(CObjectReader* pcFile) override;
	bool	Save(CObjectWriter* pcFile) override;

	void	ReInit(void);

	void	AddModifier(Ptr<CMeshModifier> pModifier);
	//noinspection UnusedLibraryFunction: used by SceneViewLib's CModifierStackPanel, which the analysed solutions don't build.
	bool	InsertModifier(int iIndex, Ptr<CMeshModifier> pModifier);  //Before the modifier at iIndex, or at the end.
	//noinspection UnusedLibraryFunction: used by SceneViewLib's CModifierStackPanel, which the analysed solutions don't build.
	bool	RemoveModifier(int iIndex);
	//noinspection UnusedLibraryFunction: used by SceneViewLib's CModifierStackPanel, which the analysed solutions don't build.
	bool	MoveModifier(int iFrom, int iTo);  //iTo is where it ends up.
	void	SetEnabled(int iIndex, bool bEnabled);
	bool	IsEnabled(int iIndex);
	//noinspection UnusedLibraryFunction: used by SceneViewLib's CModifierStackPanel, which the analysed solutions don't build.
	void	SetAlwaysShown(int iIndex, bool bAlways);
	//noinspection UnusedLibraryFunction: TestMeshModifierStack calls it, which the analysed solutions don't build.
	bool	IsAlwaysShown(int iIndex);
	int		IndexOf(Ptr<CMeshModifier> pModifier);  //-1 if it isn't in the stack.
	//noinspection UnusedLibraryFunction: used by SceneViewLib's CModifierStackPanel, which the analysed solutions don't build.
	void	SetShown(int iNumShown);
	int		GetShown(void) const;
	template<class M, typename ... Args>
	Ptr<M>	AddModifier(Args&& ... args);  //Made as the stack is (Lifetime()), the arguments its Init's.
	template<class M>
	Ptr<M>	GetModifier(void);  //The first of its class, or NULL.
	Ptr<CMeshModifier>	GetModifier(int iIndex);  //In the stack's order, from 0.
	int		NumModifiers(void);


	Ptr<CMesh>	GetSource(void) const;
	Ptr<CMesh>	GetOutput(void);  //Kept until a modifier is added or Touch is called.
	void		SetOutput(Ptr<CMesh> pOutput);  //The output, made elsewhere as the modifiers make it: a change.
	void		Touch(void);  //Call this when a modifier's settings have changed.
	void		ClearOutput(void);
	void		Flatten(void);  //The output becomes the new source and the modifiers are removed.
	size		NumChanges(void) const;

protected:
	void		Changed(void);
	bool		HasFlag(int iIndex, int iFlag);
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M, typename ... Args>
Ptr<M> CMeshModifierStack::AddModifier(Args&& ... args)
{
	Ptr<M>	pModifier;

	pModifier = OLMalloc<M>(Lifetime(), args ...);
	AddModifier(pModifier);
	return pModifier;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
template<class M>
Ptr<M> CMeshModifierStack::GetModifier(void)
{
	Ptr<CMeshModifier>	pModifier;
	size				i;

	for (i = 0; i < maModifiers.NumElements(); i++)
	{
		pModifier = maModifiers.Get(i);
		if (StringCompare(pModifier->ClassName(), M::StaticClassName()) == 0)
		{
			return (M*)&pModifier;
		}
	}
	return NULL;
}


#endif // __MESH_MODIFIER_STACK_H__

