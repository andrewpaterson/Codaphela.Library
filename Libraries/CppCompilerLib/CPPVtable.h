/** ---------------- COPYRIGHT NOTICE, DISCLAIMER, and LICENSE ------------- **

Copyright (c) 2026 Andrew Paterson

This file is part of The Codaphela Project: Codaphela CppCompilerLib

Codaphela CppCompilerLib is free software: you can redistribute it and/or modify
it under the terms of the GNU Lesser General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

Codaphela CppCompilerLib is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License
along with Codaphela CppCompilerLib.  If not, see <http://www.gnu.org/licenses/>.

** ------------------------------------------------------------------------ **/
#ifndef __C_P_P_VTABLE_H__
#define __C_P_P_VTABLE_H__
#include "BaseLib/ArrayInt.h"
#include "BaseLib/ArrayTemplate.h"
#include "BaseLib/ArrayTemplatePtr.h"
#include "CPPFunction.h"


class CCPPClass;


//A secondary vtable: the one for the polymorphic base subobject at iOffset that does not share the class's
//vtable pointer.  It is laid out like pcOwner's vtable.  A function whose object is not that subobject is
//called through a thunk that adds maiAdjust's entry to this first.
struct SCPPSecondaryVtable
{
	int					iOffset;
	CCPPClass*			pcOwner;
	CArrayCPPFunctions	mapcFunctions;
	CArrayInt			maiAdjust;
	CArrayInt			maiVirtualOffsets;	//From the subobject to each of pcOwner's virtual bases, in pcOwner's order.
	CCPPClass*			pcVirtualBase;		//The virtual base the subobject is (or is in), where the complete object puts it, or NULL...
	int					iVirtualBaseOffset;	//...and where that is.
};


typedef CArrayTemplate<SCPPSecondaryVtable>	CArrayCPPSecondaryVtables;


//A vtable as it is written (CCPPVtable::GetEntries): before each part (the class's own, then each secondary vtable) a header of
//two words, the distance from the part's vtable pointer to the object's start and the class's type info, then the
//part's functions.  Before the header, the distances from the part's subobject to each virtual base of its class, the
//first nearest the header.  A vtable pointer points at its part's first function, and the label (_Class__2) at the
//first part's.  A type info (_Class__3 for a class, _3 and the type mangled for any other, CCPPClassData::AppendTypeidLabel) is
//its name (type_info::name, written as the program would write the type) and a word whose low byte is its kind
//(ECPP65TypeInfoKind; the rest of a class's is its size), then for a class an entry per subobject, its class's type info, its offset and its flags, and a
//zero; for a pointer its pointee's type info; for a pointer to a member the member's type's type info and the class's.
//What a handler's match needs beyond that (Libc65's exception.cpp reads it): a pointer's
//and a member pointer's kind word says whether what is pointed to is const or volatile, and a class's entries say how
//to find a subobject of an object that may itself be a base of a bigger one, which the offsets alone (they are an
//object's that is complete) don't when a virtual base is on the way.
#define CPP65_VTABLE_ENTRY_BYTES		4
#define CPP65_VTABLE_HEADER_ENTRIES		2
#define CPP65_VTABLE_TOP_OFFSET			(-CPP65_VTABLE_HEADER_ENTRIES * CPP65_VTABLE_ENTRY_BYTES)	//From a vtable pointer: the distance to the object's start.
#define CPP65_VTABLE_TYPE_INFO_OFFSET	(-CPP65_VTABLE_ENTRY_BYTES)			//From a vtable pointer: the class's type info.
#define CPP65_VTABLE_VIRTUAL_OFFSET(i)	(CPP65_VTABLE_TOP_OFFSET - (1 + (i)) * CPP65_VTABLE_ENTRY_BYTES)	//From a vtable pointer: the distance to the part's class's virtual base i.
#define CPP65_TYPE_INFO_NAME_OFFSET		0										//In a type info: its name, a char*...
#define CPP65_TYPE_INFO_KIND_OFFSET		CPP65_VTABLE_ENTRY_BYTES				//...its kind's word...
#define CPP65_TYPE_INFO_SIZE_SHIFT		8										//...(a class's has its sizeof from this bit up, 0 for one of 16MB or more)...
#define CPP65_TYPE_INFO_ENTRIES_OFFSET	(2 * CPP65_VTABLE_ENTRY_BYTES)			//...then a class's entries, or a pointer's pointee's type info.
#define CPP65_TYPE_INFO_ENTRY_BYTES		(3 * CPP65_VTABLE_ENTRY_BYTES)			//A class's entry: the subobject's class's type info...
#define CPP65_TYPE_INFO_OFFSET_OFFSET	CPP65_VTABLE_ENTRY_BYTES				//...its offset in the object...
#define CPP65_TYPE_INFO_FLAGS_OFFSET	(2 * CPP65_VTABLE_ENTRY_BYTES)			//...and its flags:
#define CPP65_TYPE_INFO_PUBLIC			0x01									//reached from the object through public bases only,
#define CPP65_TYPE_INFO_VIRTUAL			0x02									//a virtual base,
#define CPP65_TYPE_INFO_IN_VIRTUAL_SHIFT	8									//bits 8 to 15: 1 + the index (CCPPClass::GetVirtualBaseIndex) of the virtual base it is, or is in; 0 for none,
#define CPP65_TYPE_INFO_IN_VIRTUAL_MASK		0xFF00
#define CPP65_TYPE_INFO_VTABLE_SHIFT	16										//and in the class's own entry (the first), bits 16 to 31: 1 + where its vtable pointer is; 0 if it has none.
#define CPP65_TYPE_INFO_POINTEE_CONST	0x100									//In a pointer's or member pointer's kind word: what it points to is const,
#define CPP65_TYPE_INFO_POINTEE_VOLATILE	0x200								//volatile.
#define CPP65_VTABLE_LABEL				"2"
#define CPP65_TYPE_INFO_LABEL			"3"

//The routine a dynamic_cast that looks for its answer calls, which a unit that casts writes (CCPP65IRFrontEnd::
//DynamicCastRoutine), and its fourth argument when the object's place in a target can't be known beforehand.
#define CPP65_DYNAMIC_CAST				"R_DynamicCast"
#define CPP65_DYNAMIC_CAST_NO_PLACE		(-1)
#define CPP65_VTT_LABEL					"4"
#define CPP65_CONSTRUCTION_LABEL		"5"


//A type info's kind, its kind word's low byte (CPP65_TYPE_INFO_KIND_OFFSET).  CPP65TIK_NullPointer is std::nullptr_t's.
enum ECPP65TypeInfoKind
{
	CPP65TIK_Fundamental = 1,
	CPP65TIK_NullPointer,
	CPP65TIK_Pointer,
	CPP65TIK_MemberPointer,
	CPP65TIK_Array,
	CPP65TIK_Function,
	CPP65TIK_Enum,
	CPP65TIK_Class,
};


enum ECPPVtableEntry
{
	CPPVE_Header,		//A part's header: iVtablePointer is where the part's vtable pointer is in the object (iInVirtual in pcVirtualBase).
	CPPVE_Function,		//pcFunction, through a thunk that adds iAdjust to this if it isn't 0.
	CPPVE_Offset,		//A distance to a virtual base, iAdjust, before a part's header.
};


struct SCPPVtableEntry
{
	ECPPVtableEntry		eKind;
	int					iVtablePointer;
	CCPPFunction*		pcFunction;
	int					iAdjust;
	CCPPClass*			pcVirtualBase;	//A header of a part in a virtual base: that base (SCPPSecondaryVtable::pcVirtualBase)...
	int					iInVirtual;		//...and where the part's vtable pointer is in it.
};


typedef CArrayTemplate<SCPPVtableEntry>	CArrayCPPVtableEntries;


//A class's virtual functions.  Its own vtable starts as its first base's: a function of the class that overrides
//one takes its place, and its other virtual functions go on the end.  The vtable pointer is the first base's
//where the class shares it, otherwise the class's own (CCPPClassLayout places it).  Each polymorphic base
//subobject that doesn't share that pointer has a secondary vtable.
//
//A construction vtable (LayoutConstruction) is a class's vtable for one of its objects that is a base subobject of
//another class's, which its constructors and destructor store while they run: its parts are the class's, but its
//virtual bases are where the complete object puts them.
class CCPPVtable
{
public:
	CArrayCPPFunctions			mapcFunctions;		//The class's own vtable.
	int							miPointerOffset;	//Where its pointer is in an object, -1 if the class has no vtable of its own.
	CArrayCPPSecondaryVtables	macSecondaries;		//The secondary vtables, written after the class's own.
	CArrayInt					maiVirtualOffsets;	//From the object to each of the class's virtual bases, before the class's own part.
	bool						mbWritten;			//The unit being generated has written it.
	CArrayCPPFunctions			mapcThunks;			//The covariant thunks its entries are (EntryFor), its to free.
	CCPPFunction*				mpcAmbiguous;		//A virtual base's function with two final overriders, neither overriding the other (AddVirtualPart).
	CCPPClass*					mpcComplete;		//A construction vtable: the complete object's class...
	int							miCompleteOffset;	//...and where the subobject is in it.

	void	Init(void);
	void	Kill(void);

	bool	HasPointer(void) const;
	bool	HasVtable(void) const;
	bool	HasFunctions(void);
	int		GetPointerOffset(void);
	bool	HasPure(void);
	CCPPFunction*	FindOverridden(CCPPFunction* pcFunction);

	void	LayoutOwn(CCPPClass* pcClass);
	void	LayoutSecondaries(CCPPClass* pcClass);
	void	LayoutConstruction(CCPPClass* pcClass, CCPPClass* pcComplete, int iOffset);
	void	GetEntries(CArrayCPPVtableEntries* pasEntries);
	void	AddEntries(CArrayCPPVtableEntries* pasEntries, CArrayInt* paiVirtualOffsets, int iVtablePointer, SCPPSecondaryVtable* psVirtual, CArrayCPPFunctions* papcFunctions, CArrayInt* paiAdjust);

protected:
	SCPPSecondaryVtable*	StartSecondary(CCPPClass* pcClass, int iOffset, CCPPClass* pcOwner, CArrayCPPFunctions* papcFunctions, CArrayInt* paiAdjust);
	void					AddSecondary(CCPPClass* pcClass, int iOffset, CCPPClass* pcOwner, CArrayCPPFunctions* papcFunctions, CArrayInt* paiAdjust);
	void	AddVirtualPart(CCPPClass* pcClass, CCPPClass* pcVirtualBase, int iOffset, CCPPClass* pcOwner, CArrayCPPFunctions* papcFunctions, CArrayInt* paiAdjust);
	int		VirtualBaseOffset(CCPPClass* pcClass, CCPPClass* pcVirtualBase);
	void	SetVirtualOffsets(CCPPClass* pcClass, int iOffset, CCPPClass* pcOwner, CArrayInt* paiOffsets);
	static void	AddOverriders(CCPPClass* pcClass, int iOffset, CArrayTemplatePtr<CCPPClass>* papcClasses, CArrayInt* paiOffsets);
	CCPPFunction*	EntryFor(CCPPFunction* pcOverrider, CCPPFunction* pcOverridden);
	static bool	ResultAdjust(SCPP65Type* psFrom, SCPP65Type* psTo, int* piAdjust);
	static bool	BaseOffset(CCPPClass* pcClass, CCPPClass* pcBase, int* piOffset);
};


#endif // __C_P_P_VTABLE_H__
