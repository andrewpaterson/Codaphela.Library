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
#ifndef __C_P_P_FRIENDS_H__
#define __C_P_P_FRIENDS_H__
#include "CPPSyntaxes.h"
#include "CPPSymbol.h"
#include "CPPFunction.h"
#include "CPPClass.h"


class CCPPUnit;
class CCPPContext;
class CCPPDiagnostics;
class CCPPTemplate;
class CCPPTemplateArguments;
struct SCPPSubstitution;


//A friend declaration's function, as an instance of its class declares it.
struct SCPPFriend
{
	CCPPSyntaxDeclSpecifiers*		pcSpecifiers;
	CCPPSyntaxDeclarator*			pcDeclarator;
	int64							lliName;		//The function's (CCPPUnit::GetFunctionName).
	CCPPSyntaxTemplateDeclaration*	pcHead;			//Its own template parameters, NULL for a function that isn't a template.
	CCPPSyntaxTemplateDeclaration*	pcClassHead;	//Those of the class it is a member of (template<class T> friend int B<T>::F();), or NULL.
	CCPPSyntaxClassSpecifier*		pcClass;		//The class that declares it a friend...
	CCPPClass*						pcInstance;		//...and which instance of it, NULL where it has none.
	bool							bDefined;		//It is a template defined in the class, asked whether it is another (IsSameTemplate).

	bool	IsMember(void) const;
	bool	HasArguments(void) const;
	bool	MayNameInstance(void) const;
};


//Two declarations whose types are being compared: what they name isn't checked for access then, as whether it may be
//is what is being asked.
struct SCPPComparedDeclarations
{
	CCPPSyntax*					pcFriend;
	CCPPSyntax*					pcOther;		//NULL for a function, whose types are known.
	SCPPComparedDeclarations*	psPrevious;
};


//Which functions a class's friend declarations name (CCPPAccess asks).  A friend is the function the declaration
//declares, or declares again: the one of its name, in its class or namespace, with its parameters, const, volatile,
//& and &&, and not another of the name.  [class.friend] 5, 11
//
//friend int F<int>(int);, and a qualified name that is only a function template's, name one instance of the
//template.  template<class T> friend int F(T); names every instance of the template it declares, and
//template<class T> friend int B<T>::F(); the member of every instance of B.  In a class template each is the one its
//instance's own arguments give.  [temp.friend] 1, 5
class CCPPFriends
{
protected:
	CCPPUnit*					mpcUnit;
	CCPPContext*				mpcContext;
	CCPPDiagnostics*			mpcDiagnostics;
	SCPPComparedDeclarations*	mpsCompared;	//The innermost being compared, or NULL.

public:
	void	Init(CCPPUnit* pcUnit);

	bool	IsSameTemplate(CCPPTemplate* pcFriend, CCPPTemplate* pcTemplate);
	bool	IsFriend(CCPPSyntaxClassSpecifier* pcClass, CCPPClass* pcInstance, CCPPSyntaxDeclSpecifiers* pcSpecifiers, CCPPSyntaxDeclarator* pcDeclarator, CCPPSyntax* pcNode, SCPPSubstitution* psSubstitution, bool bFunction);
	bool	IsCompared(CCPPSyntax* pcNode);

protected:
	static CCPPSyntax*					DeclarationOf(CCPPSyntax* pcDeclarator);
	static CCPPSyntaxDeclSpecifiers*	SpecifiersOf(CCPPSyntaxDeclarator* pcDeclarator);
	static CCPPSyntaxDeclarator*		DeclaredAround(CCPPSyntax* pcNode);
	static CCPPFunction*				FunctionAround(CCPPFunction* pcFunction);

	bool					InitFriend(SCPPFriend* psFriend, CCPPSyntaxClassSpecifier* pcClass, CCPPSyntaxDeclSpecifiers* pcSpecifiers, CCPPSyntaxDeclarator* pcDeclarator);
	bool					HasName(SCPPFriend* psFriend, CCPPSyntaxDeclarator* pcDeclared, CCPPFunction* pcFunction, SCPPSubstitution* psSubstitution);
	bool					IsInstanceFriend(SCPPFriend* psFriend, CCPPSyntaxDeclarator* pcDeclared, CCPPFunction* pcFunction, SCPPSubstitution* psSubstitution);
	void					BeginComparing(SCPPFriend* psFriend, CCPPSyntaxDeclarator* pcOther, SCPPComparedDeclarations* psCompared);
	void					EndComparing(void);
	void					EnterFriend(SCPPFriend* psFriend, CCPPTemplateArguments* pcOwn, CCPPClass* pcMemberOf);
	void					LeaveFriend(void);

	bool					NamesDeclared(SCPPFriend* psFriend, CCPPSyntaxDeclarator* pcDeclared);
	bool					NamesFunction(SCPPFriend* psFriend, CCPPFunction* pcFunction);
	bool					NamesInstance(SCPPFriend* psFriend, CCPPTemplate* pcTemplate, CChars* pszArguments, CCPPFunction* pcFunction);
	bool					NamesOneInstance(SCPPFriend* psFriend, CCPPTemplate* pcTemplate, CChars* pszArguments);
	bool					IsWrittenAs(SCPPFriend* psFriend, CCPPTemplate* pcTemplate);
	bool					NamesTemplate(SCPPFriend* psFriend, CCPPTemplate* pcTemplate, CCPPFunction* pcFunction);
	bool					SameTemplateType(SCPPFriend* psFriend, CCPPTemplate* pcTemplate, CCPPTemplateArguments* pcArguments, CCPPClass* pcClass);
	CCPPTemplateArguments*	SubstitutedArguments(void);
	void					AddValueTypes(CCPPSyntaxTemplateDeclaration* pcHead, CArrayCPP65Types* papsTypes);
	bool					SameTypes(CArrayCPP65Types* papsFirst, CArrayCPP65Types* papsSecond);
	bool					NamesMemberOf(SCPPFriend* psFriend, CCPPClass* pcClass);
	bool					IsOfNamespace(SCPPFriend* psFriend, CCPPTemplate* pcTemplate);
	CCPPSymbol*				ClassSymbol(CCPPSyntaxDeclarator* pcDeclarator);
};


#endif // __C_P_P_FRIENDS_H__
