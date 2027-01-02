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
#ifndef __C_P_P_VARIABLE_H__
#define __C_P_P_VARIABLE_H__
#include "BaseLib/Chars.h"
#include "BaseLib/ArrayTemplatePtr.h"


class CCPPSymbol;
struct SCPP65Type;
class CCPPFunction;


enum ECPPStorage
{
	CPPVS_Local,
	CPPVS_Parameter,
	CPPVS_Global,
	CPPVS_Static,		//A static local: data, numbered in the unit by miOffset.
};


class CCPPClass;
class CCPPSyntax;
class CCPPSyntaxInitDeclarator;


//A variable that has been given storage: a global, a static data member, a static local, a parameter or a local.
class CCPPTemplate;
class CCPPTemplateArguments;
class CCPPVariable
{
public:
	CCPPSymbol*		mpcSymbol;
	SCPP65Type*		mpsType;
	ECPPStorage		meStorage;
	int				miOffset;				//Parameters: the index in the function's parameters.  Static locals: the number (the label's S<n>_).  Members of an anonymous union or struct (mpcAnonymous): the offset in it.
	CCPPClass*		mpcClass;				//The class of a static data member.
	CCPPSyntax*		mpcInClassInitialiser;	//static const int k = 5; in the class: what its definition has if it has none.
	CCPPSyntax*		mpcOutsideInitialiser;	//const int S::k = 5; after the class: the member's value in what follows.
	CCPPSyntaxInitDeclarator*	mpcDefinition;	//What defined it, once that is read: extern const S gs; before it has no initialiser.
	CCPPTemplateArguments*	mpcDefinitionBindings;	//What was bound there: a class template's member's definition names the parameters as it likes.
	bool			mbInternal;				//A static global, one in a namespace without a name, or a member of a class or a template's instance that is the unit's own.
	bool			mbCLinkage;				//Declared in extern "C": its label is only its name.
	bool			mbDefined;				//A global's data has been written.
	bool			mbUsed;
	bool			mbMemberChecked;		//A static constexpr member whose initialiser CCPPCheck::CheckStaticMembers has checked.
	bool			mbNeedsData;			//Something the unit writes names its label (mbUsed: a constant worked out may be all that does).
	bool			mbSpecialised;			//An instance's static member with an explicit specialisation that only declares it: the template's definition isn't its.
	bool			mbRestrict;				//A global or parameter pointer declared __restrict.
	bool			mbGuarded;				//A static local initialised the first time its declaration is reached, its guard beside it.
	bool			mbThreadLocal;			//thread_local: static storage (there is one thread), destroyed from the thread's exit list.
	CCPPFunction*	mpcSharedIn;			//A static local of a function every unit may write: labelled for it, its data COMDAT (one object).
	CCPPTemplateArguments*	mpcLocalBindings;	//A static local kept for its function's local classes (CCPPClosures::EnclosingStatic): its function's instance's bindings.
	bool			mbExitNode;				//A guarded static local destroyed when the program ends: its node (Label__ExitNode) is pushed when it is made.
	CCPPClass*		mpcAnonymous;			//The anonymous union or struct declared in a function that this local is a member of.
	CCPPVariable*	mpcAnonymousObject;		//A member of a namespace scope anonymous union: the first member's variable, whose label is the union's object.
	CCPPTemplate*	mpcTemplate;			//A variable template's instance: the template (or explicit specialisation) it is of...
	CCPPTemplateArguments*	mpcBindings;	//...its arguments bound (NULL for a specialisation's)...
	CChars			mszArguments;			//...and mangled, for its label.

	void	Init(CCPPSymbol* pcSymbol, SCPP65Type* psType, ECPPStorage eStorage, int iOffset, bool bCLinkage);
	void	Kill(void);
	void	Refer(void);
};


typedef CArrayTemplatePtr<CCPPVariable>	CArrayCPPVariables;


#endif // __C_P_P_VARIABLE_H__
