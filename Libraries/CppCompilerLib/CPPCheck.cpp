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
#include "BaseLib/ArrayInt64.h"
#include "BaseLib/StringHelper.h"
#include "BaseLib/FileUtil.h"
#include "SourceFile.h"
#include "CPPSyntaxTree.h"
#include "CPPSemanticPass.h"
#include "CTIdentifier.h"
#include "CTReservedWord.h"
#include "CPPTokenMarks.h"
#include "CPPUnit.h"
#include "CPPConstants.h"
#include "CPPCheck.h"
#include "CPPSyntaxEnums.h"


//Finds the types a unit's declarations name that nothing declares (CCPPCheck::ReportUndeclaredTypes).
class CCPPUndeclaredTypeFinder : public CCPPSyntaxChildVisitor
{
public:
	CCPPUnit*	mpcUnit;
	int			miTemplates;	//How many template declarations the node is in.

	void	Visit(CCPPSyntax* pcChild) override
	{
		bool	bTemplate;

		bTemplate = (pcChild->GetKind() == CPPS_TemplateDeclaration);
		miTemplates += bTemplate ? 1 : 0;
		if ((pcChild->GetKind() == CPPS_NamedTypeSpecifier) && (miTemplates == 0))
		{
			mpcUnit->GetCheck()->UndeclaredType((CCPPSyntaxNamedTypeSpecifier*)pcChild);
		}
		pcChild->VisitFields(this);
		miTemplates -= bTemplate ? 1 : 0;
	}
};


//Checks each of a node's children (CCPPCheck::CheckChildren).
class CCPP65CheckChildren : public CCPPSyntaxChildVisitor
{
public:
	CCPPUnit*	mpcUnit;

	void	Visit(CCPPSyntax* pcChild) override	{ mpcUnit->GetCheck()->CheckNode(pcChild); }
};


//Checks the lambdas in each of a node's children (CCPPCheck::CheckLambdas).
class CCPP65CheckLambdas : public CCPPSyntaxChildVisitor
{
public:
	CCPPUnit*	mpcUnit;

	void	Visit(CCPPSyntax* pcChild) override	{ mpcUnit->GetCheck()->CheckLambdas(pcChild); }
};


//Finds the classes that are names for a template's instance, and then each place such an instance is written out
//(CCPPCheck::ReportNamedInstances).  Each starts with a marked token, and a node that has none of them among its
//tokens is not entered: nothing under it can be one.
class CCPPNamedInstanceFinder : public CCPPSyntaxChildVisitor
{
public:
	CCPPUnit*				mpcUnit;
	CArrayCPPNameClasses*	mpapcClasses;
	CCPPTokenMarks*			mpcMarks;		//The tokens that start what is being found.
	bool					mbClasses;		//Finding the classes, not the instances.
	int						miTemplates;	//How many template declarations the node is in,
	int						miInitializers;	//and how many constructors' initialisers.
	uint64					muiVisited;		//The nodes looked at.

	void	Visit(CCPPSyntax* pcChild) override
	{
		bool	bTemplate;
		bool	bInitializer;

		if (!mpcMarks->Any(pcChild->miFirstToken, pcChild->miLastToken))
		{
			return;
		}
		muiVisited++;
		bTemplate = (pcChild->GetKind() == CPPS_TemplateDeclaration);
		bInitializer = (pcChild->GetKind() == CPPS_MemberInitializer);
		miTemplates += bTemplate ? 1 : 0;
		miInitializers += bInitializer ? 1 : 0;
		if (mbClasses && (pcChild->GetKind() == CPPS_ClassSpecifier) && (miTemplates == 0) && mpcUnit->GetCheck()->IsNameClass((CCPPSyntaxClassSpecifier*)pcChild))
		{
			mpapcClasses->Add((CCPPSyntaxClassSpecifier*)pcChild);
		}
		if (!mbClasses && (pcChild->GetKind() == CPPS_NameComponent) && (miTemplates == 0) && (miInitializers == 0))
		{
			mpcUnit->GetCheck()->NamedInstance((CCPPSyntaxNameComponent*)pcChild, mpapcClasses);
		}
		pcChild->VisitFields(this);
		miInitializers -= bInitializer ? 1 : 0;
		miTemplates -= bTemplate ? 1 : 0;
	}
};


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPCheck::Init(CCPPUnit* pcUnit)
{
	mpcUnit = pcUnit;
	mpcDiagnostics = pcUnit->GetDiagnostics();
	mpcTokeniser = pcUnit->GetTokeniser();
	mpcContext = pcUnit->GetContext();
	mpcTree = pcUnit->GetTree();
	mpcTypeChecker = pcUnit->GetTypeChecker();
	mpcTypes = pcUnit->GetTypes();
	mpcFolder = pcUnit->GetFolder();
	mpcBinder = pcUnit->GetBinder();
	mpcConstants = pcUnit->GetConstants();
	mpcStrings = pcUnit->GetStrings();
	mpcClosures = pcUnit->GetClosures();
	mbRemember = false;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPCheck::Kill(void)
{
	mpcClosures = NULL;
	mpcStrings = NULL;
	mpcConstants = NULL;
	mpcBinder = NULL;
	mpcFolder = NULL;
	mpcTypes = NULL;
	mpcTypeChecker = NULL;
	mpcTree = NULL;
	mpcContext = NULL;
	mpcTokeniser = NULL;
	mpcDiagnostics = NULL;
	mpcUnit = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Works out the types of the unit's expressions without generating any
// code, for pcPass, which is told what names resolved to.  Every class the
// unit defines is completed and every function it defines is checked
// (inline ones, member functions defined in their classes and template
// instances too), each statement on its own: one that can't be typed is
// an error and the others are still checked.  Returns false if anything
// couldn't be (GetErrors).
//
// A declaration is only wrong to the compiler when what it declares is
// used, so a type nothing declares in one that nothing uses ("int
// Use(CLater* pc);" in a class, "CNever* Make(void);") was no error: a
// check says so at the end (ReportUndeclaredTypes), as a C++ compiler
// would where the name is written.
//
// A template nothing instantiates is checked in its own words too, its
// parameters standing for themselves, by a kept check and by a pass that
// asks for it (SetTemplatesAsThemselves: the IDE's index, which then has
// what such a template's body names).
//
// With bRemember the pass is also told the type of each expression and
// what changes the place of one (Typed, PlaceTyped and Changed), for a
// check that is kept (CCPPSemanticPass::Check).
//
//////////////////////////////////////////////////////////////////////////
bool CCPPCheck::Check(CCPPSemanticPass* pcPass, bool bRemember)
{
	CCPPSyntaxTranslationUnit*	pcRoot;

	mpcUnit->SetSemanticPass(pcPass);
	mbRemember = bRemember;
	pcRoot = mpcTree->GetRoot();
	if (pcRoot)
	{
		mpcUnit->Declarations(&pcRoot->macpDeclarations);
		CheckClasses(&pcRoot->macpDeclarations);
	}
	do
	{
		if (mbRemember || pcPass->IsTemplatesAsThemselves())
		{
			CheckTemplatesAsThemselves();
		}
	}
	while (CheckDefinitions() | CheckDefaultInitialisers() | CheckDefaultArguments(false) | CheckStaticMembers() | CheckInstanceData() | CheckLoaded());
	mpcDiagnostics->ReportDeferred();
	ReportUndeclaredTypes();
	ReportNamedInstances();
	mpcUnit->CheckContext();
	mpcUnit->SetSemanticPass(NULL);
	mbRemember = false;
	return mpcDiagnostics->GetErrors()->NumErrors() == 0;
}


//////////////////////////////////////////////////////////////////////////
//
// An error for each type a declaration names that nothing declares,
// whether or not what it declares is used.  Not in a template (a name
// there may be one only an instance has), and not in the compiler's own
// headers, which are skimmed.
//
//////////////////////////////////////////////////////////////////////////
void CCPPCheck::ReportUndeclaredTypes(void)
{
	CCPPUndeclaredTypeFinder	cFinder;

	if (mpcTree->GetRoot())
	{
		cFinder.mpcUnit = mpcUnit;
		cFinder.miTemplates = 0;
		mpcTree->GetRoot()->VisitFields(&cFinder);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A type named by one plain name that the parser found nothing for: an
// error at the name, unless there is one there already (what it declares
// was used).  A name with a scope before it is left: its scope may be one
// the parser can't look in.
//
//////////////////////////////////////////////////////////////////////////
void CCPPCheck::UndeclaredType(CCPPSyntaxNamedTypeSpecifier* pcNamed)
{
	SPreprocessedToken*	psSource;
	CCPPToken*			pcToken;
	size				i;
	int					iToken;

	if (!pcNamed->mpcName || pcNamed->mpcName->mpcSymbol || !pcNamed->mpcName->IsSimple())
	{
		return;
	}
	iToken = pcNamed->mpcName->miFirstToken;
	pcToken = (iToken >= 0) ? mpcTokeniser->Get((size)iToken) : NULL;
	psSource = pcToken ? mpcTokeniser->GetSource(pcToken) : NULL;
	if (!psSource || (psSource->pcFile && psSource->pcFile->IsSystemFile()))
	{
		return;
	}
	for (i = 0; i < mpcDiagnostics->GetErrors()->NumErrors(); i++)
	{
		if (mpcDiagnostics->GetErrors()->GetToken(i) == iToken)
		{
			return;
		}
	}
	mpcDiagnostics->ErrorAt(iToken, "This type is not declared");
}


//////////////////////////////////////////////////////////////////////////
//
// Checks the functions waiting to be generated, then every function with
// a definition not checked yet.  Checking can declare more (a template's
// instances, a class's members), so it is done until it returns false.
// A member of a class template's instance that nothing calls isn't
// instantiated in C++, so what is wrong in it isn't an error: it is
// checked quietly, only for its names.  An instance a checked call
// evaluates is queued (CCPP65TypeChecker::Call) and checked as any
// function is, its local classes' members with it (IsLocalOfInstance).
//
//////////////////////////////////////////////////////////////////////////
bool CCPPCheck::CheckDefinitions(void)
{
	CCPPFunction*	pcFunction;
	size			i;
	bool			bChecked;

	bChecked = mpcUnit->GenerateQueued();
	for (i = 0; i < mpcUnit->GetFunctions()->NumElements(); i++)
	{
		pcFunction = mpcUnit->GetFunctions()->GetPtr(i);
		if (pcFunction->mpcDefinition && !pcFunction->mbGenerated && !pcFunction->mbImplicit)
		{
			if (pcFunction->mpcBindings && !pcFunction->mbQueued && !IsLocalOfInstance(pcFunction))
			{
				mpcDiagnostics->BeginQuiet();
				mpcUnit->GenerateFunction(pcFunction);
				mpcDiagnostics->EndQuiet();
			}
			else
			{
				mpcUnit->GenerateFunction(pcFunction);
			}
			bChecked = true;
		}
	}
	return bChecked;
}


//////////////////////////////////////////////////////////////////////////
//
// Completes every class the declarations define (in namespaces, extern
// "C" and other classes too), so their member functions are declared and
// those defined in the class are checked, whether or not the unit uses
// them.
//
//////////////////////////////////////////////////////////////////////////
void CCPPCheck::CheckClasses(CArraySyntax* papcDeclarations)
{
	size							i;
	CCPPSyntax*						pcDeclaration;
	CCPPSyntaxSimpleDeclaration*	pcSimple;
	CCPPSyntaxClassSpecifier*		pcClassSpecifier;
	CCPPSymbol*						pcSymbol;
	CCPPClass*						pcClass;

	for (i = 0; i < papcDeclarations->NumElements(); i++)
	{
		pcDeclaration = papcDeclarations->GetPtr(i);
		switch (pcDeclaration->GetKind())
		{
		case CPPS_SimpleDeclaration:
			pcSimple = (CCPPSyntaxSimpleDeclaration*)pcDeclaration;
			if (!pcSimple->mpcSpecifiers || !pcSimple->mpcSpecifiers->mpcType || (pcSimple->mpcSpecifiers->mpcType->GetKind() != CPPS_ClassSpecifier))
			{
				break;
			}
			pcClassSpecifier = (CCPPSyntaxClassSpecifier*)pcSimple->mpcSpecifiers->mpcType;
			pcSymbol = pcClassSpecifier->mpcSymbol;
			if (pcSymbol && (pcSymbol->meKind == CPPSK_Class))
			{
				pcClass = mpcUnit->GetClasses()->GetClass(pcSymbol, pcClassSpecifier);
				mpcUnit->GetClasses()->CompleteClass(pcClass, pcClassSpecifier);
				//And the classes defined in it, whose member functions are checked as its are.  [class.nest]
				CheckClasses(&pcClassSpecifier->macpMembers);
			}
			break;
		case CPPS_LinkageSpecification:
			CheckClasses(&((CCPPSyntaxLinkageSpecification*)pcDeclaration)->macpDeclarations);
			break;
		case CPPS_Namespace:
			CheckClasses(&((CCPPSyntaxNamespace*)pcDeclaration)->macpDeclarations);
			break;
		default:
			break;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The header declarations parsed since they were last asked for, which the
// parser had left unparsed (CCPPParser::SetHeaderIndex) and what has been
// checked used: those not declared since are, and their classes completed, as those
// parsed at the start were, for the rounds that follow to check.  False if
// there were none.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPCheck::CheckLoaded(void)
{
	CArraySyntax	apcLoaded;

	mpcUnit->DeclareLoaded();
	if (mpcUnit->GetLoadedDeclarations()->IsEmpty())
	{
		return false;
	}
	//Checking them can have more declared.
	apcLoaded = *mpcUnit->GetLoadedDeclarations();
	mpcUnit->GetLoadedDeclarations()->Init();
	CheckClasses(&apcLoaded);
	apcLoaded.Kill();
	return true;
}


//////////////////////////////////////////////////////////////////////////
//
// A function's parameters and locals are given their types, then each
// of its member initialisers and statements is checked.  A local that
// isn't supported is an error; the rest of the function is still checked.
//
//////////////////////////////////////////////////////////////////////////
void CCPPCheck::CheckFunction(CCPPFunction* pcFunction)
{
	CCPPSyntaxFunctionDefinition*	pcDefinition;
	CArraySyntax*					papcInitialisers;
	size							i;

	pcDefinition = pcFunction->mpcDefinition;
	CheckConstructorInitialisers(pcFunction);
	if (!pcDefinition || pcFunction->mbImplicit)
	{
		return;
	}

	mpcUnit->EnterFunction(pcFunction);
	mpcUnit->AddParameters(pcFunction);
	mpcUnit->GetFunctionDeclarer()->CheckAbstractSignature(pcFunction, pcDefinition->mpcDeclarator);
	mpcUnit->GetFunctionDeclarer()->CheckMemberInitialisers(pcFunction);
	mpcUnit->GetFunctionDeclarer()->CheckPartsDestroyed(pcFunction);
	mpcUnit->AllocateLocals(pcDefinition->mpcBody);
	mpcUnit->GetExceptions()->CheckTryJumps(pcDefinition->mpcBody);
	papcInitialisers = mpcUnit->GetPacks()->ExpandArguments(&pcDefinition->macpMemberInitializers);
	for (i = 0; papcInitialisers && (i < papcInitialisers->NumElements()); i++)
	{
		CheckMemberInitializer((CCPPSyntaxMemberInitializer*)papcInitialisers->GetPtr(i));
	}
	CheckNode(pcDefinition->mpcBody);
	mpcUnit->LeaveFunction();
}


//////////////////////////////////////////////////////////////////////////
//
// A member initializer, as the initialiser of an object of the member's or
// the base's type; its list's pack expansions are expanded as the
// constructor expands them: Base(t...) in an instance is Base(a, b).  If it
// can't be typed, what is in it is on its own.  [class.base.init] 7
//
//////////////////////////////////////////////////////////////////////////
void CCPPCheck::CheckMemberInitializer(CCPPSyntaxMemberInitializer* pcInitializer)
{
	CCPPSyntax*		pcList;
	CArraySyntax*	papcElements;
	SCPP65Type*		psType;
	size			i;

	CheckNode(pcInitializer->mpcName);
	pcList = pcInitializer->mpcInitializer;
	if (!pcList || ((pcList->GetKind() != CPPS_ParenthesisedInitializer) && (pcList->GetKind() != CPPS_InitializerList)))
	{
		CheckNode(pcList);
		return;
	}
	psType = MemberInitializerType(pcInitializer);
	if (psType && mpcTypeChecker->Construct(psType, NULL, pcList, pcInitializer))
	{
		CheckLambdas(pcList);
		return;
	}
	if (psType)
	{
		mpcDiagnostics->BeginQuiet();
	}
	papcElements = mpcUnit->GetPacks()->ListElements(pcList);
	for (i = 0; i < papcElements->NumElements(); i++)
	{
		CheckNode(papcElements->GetPtr(i));
	}
	if (psType)
	{
		mpcDiagnostics->EndQuiet();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The type of the member or the base a constructor's member initializer
// names, NULL if it names neither.
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPCheck::MemberInitializerType(CCPPSyntaxMemberInitializer* pcInitializer)
{
	CCPPClass*	pcClass;
	SCPPField*	psField;
	int			iOffset;

	pcClass = mpcClosures->OuterFunction() ? mpcClosures->OuterFunction()->mpcClass : NULL;
	psField = (pcClass && pcInitializer->mpcName->IsSimple()) ? pcClass->FindField(mpcUnit->GetComponentName(pcInitializer->mpcName->GetLast()), &iOffset) : NULL;
	if (psField)
	{
		return psField->psType;
	}
	pcClass = mpcUnit->GetNames()->GetNameClass(pcInitializer->mpcName, pcInitializer);
	return pcClass ? pcClass->mpsType : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The functions defined in the unit's own source file (not a header) that
// nothing called, so weren't written: an inline member function, say.
// Their bodies are checked as written functions' are, as what is wrong in
// a definition is wrong whether or not it is called.  A template's member
// isn't: it is checked as each instance is made, but for a local class's
// (IsLocalOfInstance).  [intro.compliance] 2
//
//////////////////////////////////////////////////////////////////////////
void CCPPCheck::CheckUncalledFunctions(void)
{
	CCPPFunction*	pcFunction;
	CCPPClass*		pcClass;
	size			i;

	if (mpcUnit->GetSemanticPass())
	{
		return;
	}

	//The classes defined there are laid out (their members declared and checked) though nothing uses them.
	for (i = 0; i < mpcUnit->GetClasses()->GetClassList()->NumElements(); i++)
	{
		pcClass = mpcUnit->GetClasses()->GetClassList()->GetPtr(i);
		if (pcClass->IsComplete() || pcClass->IsBeingMade() || !pcClass->mpcSpecifier || pcClass->mpcTemplate || pcClass->mpcBindings)
		{
			continue;
		}
		if (IsInSourceFile(pcClass->mpcSpecifier))
		{
			mpcUnit->GetClasses()->CompleteClass(pcClass, pcClass->mpcSpecifier);
		}
	}
	mpcUnit->GenerateQueued();

	for (i = 0; i < mpcUnit->GetFunctions()->NumElements(); i++)
	{
		pcFunction = mpcUnit->GetFunctions()->GetPtr(i);
		if (!pcFunction->mpcDefinition || pcFunction->mbGenerated || pcFunction->mbImplicit || pcFunction->mbDeleted || pcFunction->mpcTemplate ||
			(pcFunction->mpcDefinition->meBody == CPPFB_Default) || (pcFunction->mpcDefinition->meBody == CPPFB_Delete) || !pcFunction->mpcDefinition->mpcBody)
		{
			continue;
		}
		if (pcFunction->mpcClass && (pcFunction->mpcClass->mpcTemplate || pcFunction->mpcClass->mpsLambda))
		{
			//(A closure's functions are its lambda's: written where the lambda is.)
			continue;
		}
		if ((pcFunction->mpcBindings || (pcFunction->mpcClass && pcFunction->mpcClass->mpcBindings)) && !IsLocalOfInstance(pcFunction))
		{
			continue;
		}
		if (!IsInSourceFile(pcFunction->mpcDefinition))
		{
			continue;
		}
		pcFunction->mbGenerated = true;
		mpcContext->EnterBindings(pcFunction->mpcBindings);
		CheckFunction(pcFunction);
		mpcContext->LeaveBindings();
	}
	CheckDefaultInitialisers();
	CheckDefaultArguments(false);
	CheckStaticMembers();
}


//////////////////////////////////////////////////////////////////////////
//
// The default arguments of the unit's functions: each is checked once,
// whether or not a call takes it, as one that can't be converted to its
// parameter is wrong where it is written.  A template's instance's aren't:
// one of those is made only where a call takes it, and is checked there.
// bLocal: only those of the classes defined in the function being checked,
// which may name its locals where they aren't evaluated; else all but such.
// True if any was checked, as checking one can make a class whole.
// [dcl.fct.default] 5, [temp.inst] 12
//
//////////////////////////////////////////////////////////////////////////
bool CCPPCheck::CheckDefaultArguments(bool bLocal)
{
	CCPPFunction*	pcFunction;
	size			i;
	size			j;
	bool			bChecked;

	bChecked = false;
	for (i = 0; i < mpcUnit->GetFunctions()->NumElements(); i++)
	{
		pcFunction = mpcUnit->GetFunctions()->GetPtr(i);
		if (pcFunction->mbDefaultsChecked || pcFunction->mpcInherited || ((LocalFunction(pcFunction) != NULL) != bLocal) || IsOfInstance(pcFunction))
		{
			continue;
		}
		pcFunction->mbDefaultsChecked = true;
		for (j = 0; j < pcFunction->mapcDefaults.NumElements(); j++)
		{
			if (pcFunction->mapcDefaults.GetPtr(j))
			{
				CheckDefaultArgument(&pcFunction->mapsParameters, &pcFunction->mapcDefaults, j);
				bChecked = true;
			}
		}
	}
	return bChecked;
}


//////////////////////////////////////////////////////////////////////////
//
// The static constexpr members of the unit's classes that nothing outside
// their classes defines, each checked once: its initialiser is a constant,
// whether or not the member is used.  A number's was checked where it is
// declared (CCPPClasses::CheckInClassInitialiser), and an instance's is
// only where it is used.  True if any was checked.  [class.static.data] 3,
// [dcl.constexpr] 9, [temp.inst] 3
//
//////////////////////////////////////////////////////////////////////////
bool CCPPCheck::CheckStaticMembers(void)
{
	CCPPVariable*	pcVariable;
	CCPPClass*		pcClass;
	size			i;
	bool			bChecked;

	bChecked = false;
	for (i = 0; i < mpcUnit->GetGlobalVariables()->NumElements(); i++)
	{
		pcVariable = mpcUnit->GetGlobalVariables()->GetPtr(i);
		pcClass = pcVariable->mpcClass;
		if (pcVariable->mbMemberChecked || pcVariable->mbDefined || !pcClass || pcClass->mpcTemplate || pcClass->mpcEnclosing || !pcClass->IsComplete() || pcVariable->mpsType->IsInteger() || pcVariable->mpsType->IsFloat() || !mpcUnit->GetGlobals()->IsConstexprMember(pcVariable))
		{
			continue;
		}
		pcVariable->mbMemberChecked = true;
		mpcUnit->GetConstants()->CheckVariable(pcVariable, pcVariable->mpcSymbol->mpcDeclaration);
		bChecked = true;
	}
	return bChecked;
}


//////////////////////////////////////////////////////////////////////////
//
// The definitions of the class template instances' static members and the
// variable templates' instances that what is checked evaluates (Evaluated),
// each checked once as a build defines it: one nothing uses isn't
// instantiated, so what is wrong in it isn't an error.  True if any was
// checked.  [temp.inst] 2, 3
//
//////////////////////////////////////////////////////////////////////////
bool CCPPCheck::CheckInstanceData(void)
{
	bool	bResult;

	bResult = true;
	return mpcUnit->GetInstantiator()->DefineInstanceStatics(&bResult) | mpcUnit->GetInstantiator()->DefineVariableInstances(&bResult);
}


//////////////////////////////////////////////////////////////////////////
//
// The default argument of the parameter uiParameter, as a call that takes
// it would give it, but that it has no this.  [dcl.fct.default] 5, 9
//
//////////////////////////////////////////////////////////////////////////
void CCPPCheck::CheckDefaultArgument(CArrayCPP65Types* papsParameters, CArraySyntax* papcDefaults, size uiParameter)
{
	CCPPSyntax*	pcDefault;

	pcDefault = papcDefaults->GetPtr(uiParameter);
	mpcContext->EnterNoThis();
	if (mpcTypeChecker->DefaultArgument(papsParameters, papcDefaults, uiParameter, pcDefault))
	{
		CheckLambdas(pcDefault);
	}
	else
	{
		mpcDiagnostics->BeginQuiet();
		CheckNode(pcDefault);
		mpcDiagnostics->EndQuiet();
	}
	mpcContext->LeaveNoThis();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the function is an instance of a function template, or is written
// in one or in a class template's instance: a member of it, or of a class
// nested in it or local to it, or a lambda's.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPCheck::IsOfInstance(CCPPFunction* pcFunction)
{
	CCPPClass*	pcClass;

	while (pcFunction)
	{
		if (pcFunction->mpcTemplate || pcFunction->mpcBindings)
		{
			return true;
		}
		pcClass = pcFunction->mpcClass;
		while (pcClass && pcClass->mpcEnclosing && !pcClass->mpcTemplate && !pcClass->mpcBindings)
		{
			pcClass = pcClass->mpcEnclosing;
		}
		if (pcClass && (pcClass->mpcTemplate || pcClass->mpcBindings))
		{
			return true;
		}
		pcFunction = pcClass ? pcClass->mpcLocalFunction : NULL;
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the function is a member of a local class of a function that is
// written (or checked as one that is): a function template's instance, a
// member of a class template's instance, or a member of such a local class
// itself.  The instance's body has the class's definition in it, so its
// member functions are made with it, called or not.  (A class nested in the
// local class isn't looked in, as g++ doesn't.)  [temp.inst] 1, 3
//
//////////////////////////////////////////////////////////////////////////
bool CCPPCheck::IsLocalOfInstance(CCPPFunction* pcFunction)
{
	CCPPFunction*	pcOuter;

	pcOuter = (pcFunction->mpcClass && !pcFunction->mpcClass->mpcTemplate && !pcFunction->mpcClass->mpcEnclosing) ? pcFunction->mpcClass->mpcLocalFunction : NULL;
	if (!pcOuter)
	{
		return false;
	}
	return !mpcUnit->GetSemanticPass() || !pcOuter->mpcBindings || pcOuter->mbCalled || IsLocalOfInstance(pcOuter);
}


//////////////////////////////////////////////////////////////////////////
//
// The default member initialisers of the classes that are whole: each is
// checked once, whether or not a constructor uses it, as what is wrong in
// one is wrong where it is written.  A class template's instance's aren't:
// one of those is made only where a constructor uses it, and is checked
// there (the IR front end's in a build, CheckConstructorInitialisers in
// the IDE's check).  True if any was checked, as checking one can make a
// class whole.  [class.mem] 4, 5, [temp.inst] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPCheck::CheckDefaultInitialisers(void)
{
	CCPPClass*	pcClass;
	SCPPField*	psField;
	size		i;
	size		j;
	bool		bChecked;

	bChecked = false;
	for (i = 0; i < mpcUnit->GetClasses()->GetClassList()->NumElements(); i++)
	{
		pcClass = mpcUnit->GetClasses()->GetClassList()->GetPtr(i);
		if (!pcClass->IsComplete() || pcClass->mpcTemplate || pcClass->mpcBindings || pcClass->mpsLambda)
		{
			continue;
		}
		for (j = 0; j < pcClass->macFields.NumElements(); j++)
		{
			psField = pcClass->macFields.Get(j);
			if (psField->pcInitialiser && !psField->bInitialiserChecked)
			{
				CheckDefaultInitialiser(pcClass, psField);
				bChecked = true;
			}
		}
	}
	return bChecked;
}


//////////////////////////////////////////////////////////////////////////
//
// A constructor of a class template's instance that is checked, one the
// compiler writes too: the default member initialisers of the members it
// doesn't name are made for it, and checked here, once each, with the
// instance's arguments (the function's, which are in use).  Not a copy
// or move constructor the compiler writes, and not a delegating
// constructor: they use none.  The IDE's check only: a build's
// constructors are written, the initialisers with them.
// [temp.inst] 1, [class.base.init] 6, 8
//
//////////////////////////////////////////////////////////////////////////
void CCPPCheck::CheckConstructorInitialisers(CCPPFunction* pcFunction)
{
	CArraySyntax*					papcInitialisers;
	CCPPSyntaxMemberInitializer*	pcMember;
	CCPPClass*						pcClass;
	SCPPField*						psField;
	size							i;
	size							j;
	bool							bNamed;

	pcClass = pcFunction->mpcClass;
	if (!mpcUnit->GetSemanticPass() || (pcFunction->meKind != CPPFK_Constructor) || !pcClass || !pcClass->mpcBindings || !pcClass->IsComplete())
	{
		return;
	}
	if (pcFunction->mbImplicit ? ((pcFunction->mapsParameters.NumElements() != 0) && !pcFunction->mpcInherited) : (!pcFunction->mpcDefinition || (pcFunction->mpcDefinition->meBody != CPPFB_Body)))
	{
		return;
	}
	papcInitialisers = pcFunction->mbImplicit ? NULL : mpcUnit->GetPacks()->ExpandArguments(&pcFunction->mpcDefinition->macpMemberInitializers);
	for (i = 0; papcInitialisers && (i < papcInitialisers->NumElements()); i++)
	{
		pcMember = (CCPPSyntaxMemberInitializer*)papcInitialisers->GetPtr(i);
		if ((pcMember->GetKind() != CPPS_MemberInitializer) || (mpcUnit->GetNames()->GetNameClass(pcMember->mpcName, pcMember) == pcClass))
		{
			return;
		}
	}
	for (i = 0; i < pcClass->macFields.NumElements(); i++)
	{
		psField = pcClass->macFields.Get(i);
		bNamed = false;
		for (j = 0; papcInitialisers && !bNamed && (j < papcInitialisers->NumElements()); j++)
		{
			pcMember = (CCPPSyntaxMemberInitializer*)papcInitialisers->GetPtr(j);
			bNamed = (pcMember->mpcName->mpcSymbol == psField->pcSymbol) || (mpcUnit->GetComponentName(pcMember->mpcName->GetLast()) == psField->lliName);
		}
		if (psField->pcInitialiser && !psField->bInitialiserChecked && !bNamed)
		{
			CheckDefaultInitialiser(pcClass, psField);
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A member's default initialiser, as the initialiser of an object of the
// member's type: it is written in the class, so this is the class's
// object, and it names the other members and the member functions.  If it
// can't be typed, its expressions are typed on their own.
// [class.mem] 5, [expr.prim.general] 4
//
//////////////////////////////////////////////////////////////////////////
void CCPPCheck::CheckDefaultInitialiser(CCPPClass* pcClass, SCPPField* psField)
{
	CCPPSyntax*	pcInitialiser;
	bool		bResult;

	pcInitialiser = psField->pcInitialiser;
	psField->bInitialiserChecked = true;
	mpcContext->EnterObject(pcClass);
	bResult = mpcUnit->GetExceptions()->CheckFieldExceptions(psField, pcInitialiser, true) && mpcTypeChecker->Construct(psField->psType, NULL, pcInitialiser, pcInitialiser);
	if (bResult)
	{
		CheckLambdas(pcInitialiser);
	}
	else
	{
		mpcDiagnostics->BeginQuiet();
		CheckNode(pcInitialiser);
		mpcDiagnostics->EndQuiet();
	}
	mpcContext->LeaveObject();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether pcNode is written in a source file (the unit's own, as a rule)
// and not in a header.  What a source file declares is checked there
// whether or not it is used; what a header declares is checked in the
// units that use it, as every unit that includes it has it.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPCheck::IsInSourceFile(CCPPSyntax* pcNode)
{
	CCPPToken*			pcToken;
	SPreprocessedToken*	psSource;

	pcToken = (pcNode->miFirstToken >= 0) ? mpcTokeniser->Get((size)pcNode->miFirstToken) : NULL;
	psSource = pcToken ? mpcTokeniser->GetSource(pcToken) : NULL;
	return psSource && psSource->pcFile && IsSourceFileName(psSource->pcFile->FullName());
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a file's name is a source file's, not a header's.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPCheck::IsSourceFileName(const char* szName)
{
	const char*	szDot;

	szDot = FindPathExtension(szName);
	return szDot && ((StringCompare(szDot, ".cpp") == 0) || (StringCompare(szDot, ".c") == 0) || (StringCompare(szDot, ".cc") == 0) || (StringCompare(szDot, ".cxx") == 0));
}


//////////////////////////////////////////////////////////////////////////
//
// The expressions in a statement (or in anything else in a function):
// each is typed, and each local is initialised.  Classes and enums
// declared in a function aren't looked into.
//
//////////////////////////////////////////////////////////////////////////
void CCPPCheck::CheckNode(CCPPSyntax* pcNode)
{
	CCPPSyntax*	pcValue;
	SCPP65Type*	psValue;
	SCPP65Type*	psReturn;
	SCPPBinding	sTemplate;

	if (!pcNode)
	{
		return;
	}
	if (IsCheckedExpression(pcNode))
	{
		if (pcNode->mpcParent && (pcNode->mpcParent->GetKind() == CPPS_NameComponent) && mpcBinder->FunctionNameOf(pcNode))
		{
			//A<f>: the overload of f is the template's parameter's, said where the argument was bound to it.
			//[temp.arg.nontype] 5
			mpcDiagnostics->BeginQuiet();
			mpcTypeChecker->Value(pcNode);
			mpcDiagnostics->EndQuiet();
			return;
		}
		if ((pcNode->GetKind() == CPPS_IdExpression) && pcNode->mpcParent && (pcNode->mpcParent->GetKind() == CPPS_NameComponent) &&
			mpcUnit->GetArgumentBinder()->NamedTemplate(&sTemplate, ((CCPPSyntaxIdExpression*)pcNode)->mpcName))
		{
			//In<O<T>::template A>: a template, checked where it was bound to the parameter.  [temp.arg.template] 1
			return;
		}
		CheckExpression(pcNode);
		return;
	}
	switch (pcNode->GetKind())
	{
	case CPPS_InitDeclarator:
		if (pcNode->mpcParent && (pcNode->mpcParent->GetKind() == CPPS_SimpleDeclaration))
		{
			CheckLocal((CCPPSyntaxInitDeclarator*)pcNode);
			return;
		}
		break;
	case CPPS_SwitchStatement:
		CheckChildren(pcNode);
		psValue = SwitchType((CCPPSyntaxSwitchStatement*)pcNode);
		CheckSwitch((CCPPSyntaxSwitchStatement*)pcNode, psValue);
		CheckSwitchValues((CCPPSyntaxSwitchStatement*)pcNode, psValue);
		return;
	case CPPS_BreakStatement:
	case CPPS_ContinueStatement:
		CheckJump(pcNode, pcNode->GetKind() == CPPS_ContinueStatement);
		return;
	case CPPS_GotoStatement:
		CheckGoto((CCPPSyntaxGotoStatement*)pcNode);
		return;
	case CPPS_TryStatement:
		//A try block (and a function-try-block) is refused where the program is built without exceptions, as throw is.
		if (!mpcUnit->GetOptions()->mbExceptions)
		{
			mpcDiagnostics->ReportOnce(pcNode, CPP_EXCEPTIONS_OFF_TRY);
		}
		break;
	case CPPS_ReturnStatement:
		//An overloaded function's name returned as a pointer to (or a reference to) a function is the overload of
		//that type, chosen by the function's return type.  [over.over] 1
		pcValue = ((CCPPSyntaxReturnStatement*)pcNode)->mpcValue;
		psValue = (pcValue && mpcContext->GetFunction() && mpcContext->GetFunction()->mpsReturn) ? mpcContext->GetFunction()->mpsReturn : NULL;
		psValue = (psValue && psValue->IsReference() && psValue->psBase->IsFunction()) ? mpcTypes->Pointer(psValue->psBase) : psValue;
		if (psValue && mpcBinder->FunctionNameFor(pcValue, psValue))
		{
			if (!mpcContext->GetFunction()->mpsReturn->IsReference())
			{
				mpcTypeChecker->ImplicitConvert(mpcTypeChecker->ValueFor(pcValue, psValue, false), psValue, pcValue, pcValue);
			}
			CheckReturn(mpcContext->GetFunction(), (CCPPSyntaxReturnStatement*)pcNode);
			return;
		}

		//What is returned becomes the function's type as an initialiser would, without a cast (an enum class's
		//value isn't another's, int* isn't int S::*); a reference keeps its enum.  [stmt.return] 2
		CheckChildren(pcNode);
		if (mpcContext->GetFunction())
		{
			CheckHandlerReturn(mpcContext->GetFunction(), pcNode);
			CheckReturn(mpcContext->GetFunction(), (CCPPSyntaxReturnStatement*)pcNode);
		}
		pcValue = ((CCPPSyntaxReturnStatement*)pcNode)->mpcValue;
		psValue = (pcValue && mpcContext->GetFunction() && mpcContext->GetFunction()->mpsReturn) ? mpcTypeChecker->TypeOf(pcValue) : NULL;
		psReturn = psValue ? mpcContext->GetFunction()->mpsReturn : NULL;
		if (psValue && psValue->WithoutReference()->IsClass() && (psReturn != &mpcTypes->msUndeduced))
		{
			ReachesReturnedConversion(psReturn, pcValue);
		}
		if (psValue && !psValue->IsClass() && !psReturn->IsClass() && !psReturn->IsVoid() && (psReturn != &mpcTypes->msUndeduced))
		{
			if (psReturn->IsReference())
			{
				mpcTypeChecker->KeepsEnum(psValue, psReturn, pcValue);
			}
			else
			{
				mpcTypeChecker->ImplicitConvert(psValue, psReturn, pcValue, pcValue);
				WarnInitialiser(psReturn, pcValue);
			}
		}
		return;
	case CPPS_IfStatement:
	case CPPS_WhileStatement:
	case CPPS_DoStatement:
	case CPPS_ForStatement:
		//What a statement tests is a condition: an enum class's value isn't one, and an object is one by its conversion
		//to bool, which may be explicit (the type checker's Condition, as the IR front end's).  [stmt.select] 4, [conv] 4
		CheckChildren(pcNode);
		switch (pcNode->GetKind())
		{
		case CPPS_IfStatement:		pcValue = ((CCPPSyntaxIfStatement*)pcNode)->mpcCondition;		break;
		case CPPS_WhileStatement:	pcValue = ((CCPPSyntaxWhileStatement*)pcNode)->mpcCondition;	break;
		case CPPS_DoStatement:		pcValue = ((CCPPSyntaxDoStatement*)pcNode)->mpcCondition;		break;
		default:					pcValue = ((CCPPSyntaxForStatement*)pcNode)->mpcCondition;		break;
		}
		psValue = (pcValue && IsCheckedExpression(pcValue)) ? mpcTypeChecker->TypeOf(pcValue) : NULL;
		if (psValue && psValue->IsScopedEnum())
		{
			mpcTypeChecker->Truth(psValue, pcValue);
		}
		else if (psValue && psValue->WithoutReference()->IsClass())
		{
			mpcTypeChecker->Condition(pcValue);
		}
		if ((pcNode->GetKind() == CPPS_ForStatement) && mpcUnit->GetWarner()->IsChecked())
		{
			mpcUnit->GetWarner()->LoopCounterWidth((CCPPSyntaxForStatement*)pcNode);
		}
		psValue = ConditionVariableType(pcValue);
		if (psValue && psValue->IsArray())
		{
			//[stmt.select] 2
			mpcDiagnostics->ReportError(pcValue, "A condition's variable isn't an array");
		}
		return;
	case CPPS_EnumSpecifier:
		mpcUnit->GetEnums()->CheckEnumerators(pcNode);
		return;
	case CPPS_StaticAssert:
		mpcUnit->StaticAssert((CCPPSyntaxStaticAssert*)pcNode);
		return;
	case CPPS_DecltypeSpecifier:
		//decltype(T::m): its operand isn't evaluated, so it may be a member with no object.  [expr.prim.general] 13
		pcValue = ((CCPPSyntaxDecltypeSpecifier*)pcNode)->mpcOperand;
		if (pcValue && IsCheckedExpression(pcValue))
		{
			mpcUnit->GetDeclarators()->DecltypeType(pcValue);
			return;
		}
		break;
	case CPPS_CaseStatement:
		//A case or default label is in a switch's statement.  [stmt.label] 2
		CheckCaseInSwitch(pcNode);
		break;
	case CPPS_LambdaExpression:
		//A lambda alone (return's value, say): typed, then its body checked in its own scope (CheckLambda), not walked
		//as the function's statements.
		if (mpcTypeChecker->Value(pcNode))
		{
			CheckLambdas(pcNode);
		}
		return;
	case CPPS_DeclarationStatement:
		//A namespace or a function defined in a block (a lambda's definition is no declaration statement).
		if (!CheckBlockDeclaration(((CCPPSyntaxDeclarationStatement*)pcNode)->mpcDeclaration) || !mpcUnit->CheckDeclaredTypes(((CCPPSyntaxDeclarationStatement*)pcNode)->mpcDeclaration, false))
		{
			return;
		}
		CheckLocalClass(((CCPPSyntaxDeclarationStatement*)pcNode)->mpcDeclaration);
		break;
	case CPPS_ClassSpecifier:
	case CPPS_LazyDeclaration:
	case CPPS_SkippedStatement:
	case CPPS_SkippedDeclaration:
		return;
	default:
		break;
	}
	CheckChildren(pcNode);
}


//////////////////////////////////////////////////////////////////////////
//
// The type a switch's cases are compared as, for CheckSwitch where the IR
// front end doesn't work it out: the condition's, promoted.  NULL where it
// isn't an integer's (what is wrong with it is said where it is used).
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPCheck::SwitchType(CCPPSyntaxSwitchStatement* pcSwitch)
{
	SCPP65Type*	psType;

	if (!pcSwitch->mpcCondition)
	{
		return NULL;
	}
	mpcDiagnostics->BeginQuiet();
	psType = (pcSwitch->mpcCondition->GetKind() == CPPS_SimpleDeclaration) ? ConditionVariableType(pcSwitch->mpcCondition) : mpcTypeChecker->TypeOf(pcSwitch->mpcCondition);
	mpcDiagnostics->EndQuiet();
	psType = psType ? psType->WithoutReference() : NULL;
	if (psType && psType->IsClass())
	{
		//An object is an integer by its class's one conversion function to one that isn't explicit.  [stmt.switch] 2, [conv] 5
		psType = mpcBinder->ContextualType(pcSwitch->mpcCondition, CPPXT_Integer);
	}
	return (psType && psType->IsInteger()) ? mpcTypes->Promote(psType) : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// What the semantic pass checks of a switch that the IR front end does
// where it writes one: the condition isn't a float or a pointer, and a
// case's value isn't narrowed as the type the condition is compared as
// (psType).  [stmt.switch] 2, [expr.const] 3
//
//////////////////////////////////////////////////////////////////////////
void CCPPCheck::CheckSwitchValues(CCPPSyntaxSwitchStatement* pcSwitch, SCPP65Type* psType)
{
	CArraySyntax				apcCases;
	CCPPSyntaxCaseStatement*	pcCase;
	SCPP65Type*					psCondition;
	int64						lliValue;
	size						i;
	bool						bConstant;

	if (!pcSwitch->mpcCondition)
	{
		return;
	}
	mpcDiagnostics->BeginQuiet();
	psCondition = (pcSwitch->mpcCondition->GetKind() == CPPS_SimpleDeclaration) ? ConditionVariableType(pcSwitch->mpcCondition) : mpcTypeChecker->TypeOf(pcSwitch->mpcCondition);
	mpcDiagnostics->EndQuiet();
	psCondition = psCondition ? psCondition->WithoutReference() : NULL;
	if (psCondition && (psCondition->IsFloat() || psCondition->IsPointer()))
	{
		mpcDiagnostics->ReportError(pcSwitch->mpcCondition, "A switch's condition is an integer or an enum");
		return;
	}
	if (!psType)
	{
		return;
	}
	apcCases.Init();
	SwitchCases(pcSwitch->mpcBody, &apcCases);
	for (i = 0; i < apcCases.NumElements(); i++)
	{
		pcCase = (CCPPSyntaxCaseStatement*)apcCases.GetPtr(i);
		mpcDiagnostics->BeginQuiet();
		bConstant = pcCase->mpcValue && mpcFolder->Constant(pcCase->mpcValue, &lliValue);
		mpcDiagnostics->EndQuiet();
		if (bConstant)
		{
			mpcTypeChecker->ConstantNotNarrowed(pcCase->mpcValue, psType);
		}
	}
	apcCases.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A switch's labels: one default; case values that differ as the type the
// condition is compared as (psType: NULL to not compare them); and none
// that jumps past an initialised local into its scope.  An error if not.
// [stmt.switch] 2, [stmt.dcl] 3
//
//////////////////////////////////////////////////////////////////////////
bool CCPPCheck::CheckSwitch(CCPPSyntaxSwitchStatement* pcSwitch, SCPP65Type* psType)
{
	CArraySyntax	apcCases;
	CArrayInt64		alliValues;
	CCPPSyntaxCaseStatement*	pcCase;
	size			i;
	size			uiDefaults;
	int64			lliValue;
	bool			bInScope;
	bool			bResult;

	apcCases.Init();
	alliValues.Init();
	SwitchCases(pcSwitch->mpcBody, &apcCases);
	bResult = true;
	uiDefaults = 0;
	for (i = 0; i < apcCases.NumElements(); i++)
	{
		pcCase = (CCPPSyntaxCaseStatement*)apcCases.GetPtr(i);
		if (!pcCase->mpcValue)
		{
			uiDefaults++;
			if (uiDefaults == 2)
			{
				bResult = mpcDiagnostics->ReportOnce(pcCase, "A switch has one default label");
			}
			continue;
		}
		mpcConstants->ClearReason();
		mpcDiagnostics->BeginQuiet();
		if (!mpcFolder->Constant(pcCase->mpcValue, &lliValue))
		{
			mpcDiagnostics->EndQuiet();
			//A case's value is a constant.  [stmt.switch] 2
			mpcDiagnostics->BeginLoud();
			bResult = mpcFolder->ConstantError(pcCase->mpcValue, "A case's value is a constant");
			mpcDiagnostics->EndLoud();
			continue;
		}
		mpcDiagnostics->EndQuiet();
		if (!psType)
		{
			continue;
		}
		lliValue = mpcFolder->ConstantOfType(psType, lliValue);
		if (alliValues.Contains(&lliValue))
		{
			bResult = mpcDiagnostics->ReportOnce(pcCase, "Two cases of the switch have one value");
		}
		alliValues.Add(lliValue);
	}
	alliValues.Kill();
	apcCases.Kill();

	bInScope = false;
	return SwitchJumps(pcSwitch->mpcBody, &bInScope) && bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// break or continue: an error if no loop (or, for break, switch) holds it
// in the function, lambda or class it is in.  [stmt.break] 1, [stmt.cont] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPCheck::CheckJump(CCPPSyntax* pcJump, bool bContinue)
{
	CCPPSyntax*	pcNode;

	for (pcNode = pcJump->mpcParent; pcNode; pcNode = pcNode->mpcParent)
	{
		if (IsCPPLoop(pcNode->GetKind()))
		{
			return true;
		}
		switch (pcNode->GetKind())
		{
		case CPPS_SwitchStatement:
			if (!bContinue)
			{
				return true;
			}
			break;
		case CPPS_LambdaExpression:
		case CPPS_ClassSpecifier:
		case CPPS_FunctionDefinition:
			return mpcDiagnostics->ReportError(pcJump, bContinue ? "continue outside a loop" : "break outside a loop or switch");
		default:
			break;
		}
	}
	return mpcDiagnostics->ReportError(pcJump, bContinue ? "continue outside a loop" : "break outside a loop or switch");
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a declaration statement's local, pcInit, is one a jump may not
// go past into its scope: initialised, or of a class (or an array of one)
// made or destroyed by code.  [stmt.dcl] 3
//
//////////////////////////////////////////////////////////////////////////
bool CCPPCheck::IsJumpGuardedLocal(CCPPSyntaxSimpleDeclaration* pcDeclaration, CCPPSyntaxInitDeclarator* pcInit)
{
	CCPPVariable*	pcVariable;
	SCPP65Type*		psType;

	if (pcDeclaration->mpcSpecifiers && (pcDeclaration->mpcSpecifiers->muiFlags & (CPPDS_STATIC | CPPDS_EXTERN | CPPDS_TYPEDEF | CPPDS_THREAD_LOCAL)))
	{
		return false;
	}
	if (pcInit->mpcDeclarator->IsFunction())
	{
		return false;
	}
	pcVariable = pcInit->mpcSymbol ? mpcUnit->GetVariable(pcInit->mpcSymbol) : NULL;
	psType = pcVariable ? pcVariable->mpsType : NULL;
	while (psType && psType->IsArray())
	{
		psType = psType->psBase;
	}
	return pcInit->mpcInitializer || (psType && psType->IsClass() && (psType->pcClass->NeedsConstructor() || psType->pcClass->mpcDestructor));
}


//////////////////////////////////////////////////////////////////////////
//
// The locals (IsJumpGuardedLocal) in scope at pcNode: those declared before
// it in each block that holds it, up to pcRoot.
//
//////////////////////////////////////////////////////////////////////////
void CCPPCheck::LocalsInScope(CCPPSyntax* pcNode, CCPPSyntax* pcRoot, CArraySyntax* papcLocals)
{
	CCPPSyntax*						pcChild;
	CCPPSyntax*						pcParent;
	CCPPSyntax*						pcStatement;
	CCPPSyntaxSimpleDeclaration*	pcDeclaration;
	CCPPSyntaxInitDeclarator*		pcInit;
	CArraySyntax*					papcStatements;
	size							i;
	size							j;

	pcChild = pcNode;
	for (pcParent = pcNode->mpcParent; pcParent && (pcChild != pcRoot); pcParent = pcParent->mpcParent)
	{
		if (pcParent->GetKind() == CPPS_CompoundStatement)
		{
			papcStatements = &((CCPPSyntaxCompoundStatement*)pcParent)->macpStatements;
			for (i = 0; (i < papcStatements->NumElements()) && (papcStatements->GetPtr(i) != pcChild); i++)
			{
				pcStatement = papcStatements->GetPtr(i);
				pcDeclaration = (pcStatement->GetKind() == CPPS_DeclarationStatement) ? (CCPPSyntaxSimpleDeclaration*)((CCPPSyntaxDeclarationStatement*)pcStatement)->mpcDeclaration : NULL;
				if (!pcDeclaration || (pcDeclaration->GetKind() != CPPS_SimpleDeclaration))
				{
					continue;
				}
				for (j = 0; j < pcDeclaration->macpDeclarators.NumElements(); j++)
				{
					pcInit = (CCPPSyntaxInitDeclarator*)pcDeclaration->macpDeclarators.GetPtr(j);
					if (IsJumpGuardedLocal(pcDeclaration, pcInit))
					{
						papcLocals->Add(pcInit);
					}
				}
			}
		}
		pcChild = pcParent;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The label statement named as iNameToken's identifier in pcNode (not in a
// lambda or class in it), or NULL.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntax* CCPPCheck::FindLabel(CCPPSyntax* pcNode, int iNameToken)
{
	CCPPSyntax*	pcFound;
	CCPPToken*	pcName;
	CCPPToken*	pcLabel;
	size		i;

	if (!pcNode || (pcNode->GetKind() == CPPS_LambdaExpression) || (pcNode->GetKind() == CPPS_ClassSpecifier))
	{
		return NULL;
	}
	if (pcNode->GetKind() == CPPS_LabelStatement)
	{
		pcName = mpcTokeniser->Get(iNameToken);
		pcLabel = mpcTokeniser->Get(((CCPPSyntaxLabelStatement*)pcNode)->miName);
		if (pcName && pcLabel && pcName->IsIdentifier() && pcLabel->IsIdentifier() && (((CCTIdentifier*)pcName)->miIdentifier == ((CCTIdentifier*)pcLabel)->miIdentifier))
		{
			return pcNode;
		}
	}
	for (i = 0; i < pcNode->NumChildren(); i++)
	{
		pcFound = FindLabel(pcNode->GetChild(i), iNameToken);
		if (pcFound)
		{
			return pcFound;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A goto: an error if it jumps into the scope of a local it goes past the
// making of (one in scope at its label that isn't at the goto).
// [stmt.dcl] 3
//
//////////////////////////////////////////////////////////////////////////
bool CCPPCheck::CheckGoto(CCPPSyntaxGotoStatement* pcGoto)
{
	CCPPSyntax*		pcRoot;
	CCPPSyntax*		pcLabel;
	CArraySyntax	apcAtGoto;
	CArraySyntax	apcAtLabel;
	size			i;
	bool			bResult;

	for (pcRoot = pcGoto->mpcParent; pcRoot && pcRoot->mpcParent; pcRoot = pcRoot->mpcParent)
	{
		if ((pcRoot->mpcParent->GetKind() == CPPS_FunctionDefinition) || (pcRoot->mpcParent->GetKind() == CPPS_LambdaExpression))
		{
			break;
		}
	}
	pcLabel = pcRoot ? FindLabel(pcRoot, pcGoto->miLabel) : NULL;
	if (!pcLabel)
	{
		return true;
	}
	apcAtGoto.Init();
	apcAtLabel.Init();
	LocalsInScope(pcGoto, pcRoot, &apcAtGoto);
	LocalsInScope(pcLabel, pcRoot, &apcAtLabel);
	bResult = true;
	for (i = 0; i < apcAtLabel.NumElements(); i++)
	{
		if (apcAtGoto.Find(apcAtLabel.GetPtr(i)) == ARRAY_ELEMENT_NOT_FOUND)
		{
			bResult = mpcDiagnostics->ReportError(pcGoto, "The goto jumps into the scope of an object it hasn't made: past its declaration, or into its block");
			break;
		}
	}
	apcAtLabel.Kill();
	apcAtGoto.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// The type of the variable a condition declares (if (T x = v)), or NULL if
// it declares none.
//
//////////////////////////////////////////////////////////////////////////
SCPP65Type* CCPPCheck::ConditionVariableType(CCPPSyntax* pcCondition)
{
	CCPPSyntaxSimpleDeclaration*	pcDeclaration;
	CCPPSyntaxInitDeclarator*		pcInit;
	CCPPVariable*					pcVariable;

	if (!pcCondition || (pcCondition->GetKind() != CPPS_SimpleDeclaration))
	{
		return NULL;
	}
	pcDeclaration = (CCPPSyntaxSimpleDeclaration*)pcCondition;
	if (pcDeclaration->macpDeclarators.NumElements() != 1)
	{
		return NULL;
	}
	pcInit = (CCPPSyntaxInitDeclarator*)pcDeclaration->macpDeclarators.GetPtr(0);
	pcVariable = pcInit->mpcSymbol ? mpcUnit->GetVariable(pcInit->mpcSymbol) : NULL;
	return pcVariable ? pcVariable->mpsType : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A case or default label: an error if no switch's statement holds it (in
// the function, lambda or class it is in).  [stmt.label] 2
//
//////////////////////////////////////////////////////////////////////////
bool CCPPCheck::CheckCaseInSwitch(CCPPSyntax* pcCase)
{
	CCPPSyntax*	pcNode;

	for (pcNode = pcCase->mpcParent; pcNode; pcNode = pcNode->mpcParent)
	{
		switch (pcNode->GetKind())
		{
		case CPPS_SwitchStatement:
			return true;
		case CPPS_LambdaExpression:
		case CPPS_ClassSpecifier:
		case CPPS_FunctionDefinition:
			pcNode = NULL;
			break;
		default:
			continue;
		}
		break;
	}
	return mpcDiagnostics->ReportError(pcCase, ((CCPPSyntaxCaseStatement*)pcCase)->mpcValue ? "A case label is only in a switch" : "A default label is only in a switch");
}


//////////////////////////////////////////////////////////////////////////
//
// The function that the class a function is a member of is defined in, that
// class or one it is nested in; NULL for one of no local class's.
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPCheck::LocalFunction(CCPPFunction* pcFunction)
{
	CCPPClass*	pcClass;

	pcClass = pcFunction->mpcClass;
	while (pcClass && pcClass->mpcEnclosing)
	{
		pcClass = pcClass->mpcEnclosing;
	}
	return pcClass ? pcClass->mpcLocalFunction : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// The classes defined in a local class, laid out as it is.
//
//////////////////////////////////////////////////////////////////////////
void CCPPCheck::CompleteNested(CCPPSyntaxClassSpecifier* pcSpecifier)
{
	CCPPSyntaxDeclSpecifiers*	pcSpecifiers;
	CCPPSyntaxClassSpecifier*	pcNested;
	CCPPClass*					pcClass;
	CCPPSyntax*					pcMember;
	size						i;

	for (i = 0; i < pcSpecifier->macpMembers.NumElements(); i++)
	{
		pcMember = pcSpecifier->macpMembers.GetPtr(i);
		pcSpecifiers = (pcMember->GetKind() == CPPS_SimpleDeclaration) ? ((CCPPSyntaxSimpleDeclaration*)pcMember)->mpcSpecifiers : NULL;
		if (!pcSpecifiers || !pcSpecifiers->mpcType || (pcSpecifiers->mpcType->GetKind() != CPPS_ClassSpecifier))
		{
			continue;
		}
		pcNested = (CCPPSyntaxClassSpecifier*)pcSpecifiers->mpcType;
		pcClass = pcNested->mpcSymbol ? mpcUnit->GetClasses()->GetClass(pcNested->mpcSymbol, pcNested) : NULL;
		if (pcClass && !pcClass->IsComplete() && !pcClass->IsBeingMade())
		{
			mpcUnit->GetClasses()->CompleteClass(pcClass, pcNested);
		}
		CompleteNested(pcNested);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A class defined in a block: its static_asserts (ClassStaticAsserts) and
// what final and override say of it (CheckVirtSpecifiers) are checked where
// it is defined, as those of a class at namespace scope are.  It is laid out there too, though nothing in the
// block uses it, so its member functions are declared and those nothing
// calls are checked with the unit's others (CheckUncalledFunctions), their
// default arguments here, where the function's locals are known: what
// is wrong in one is wrong whether or not it is called.
// [dcl.dcl] 6, [class.virtual] 4, 5, [class] 3, [class.local] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPCheck::CheckLocalClass(CCPPSyntax* pcDeclaration)
{
	CCPPSyntaxDeclSpecifiers*			pcSpecifiers;
	CCPPSyntaxClassSpecifier*			pcSpecifier;
	CCPPClass*							pcClass;
	bool								bResult;

	pcSpecifiers = (pcDeclaration && (pcDeclaration->GetKind() == CPPS_SimpleDeclaration)) ? ((CCPPSyntaxSimpleDeclaration*)pcDeclaration)->mpcSpecifiers : NULL;
	if (!pcSpecifiers || !pcSpecifiers->mpcType || (pcSpecifiers->mpcType->GetKind() != CPPS_ClassSpecifier))
	{
		return true;
	}
	pcSpecifier = (CCPPSyntaxClassSpecifier*)pcSpecifiers->mpcType;
	mpcDiagnostics->BeginLoud();
	bResult = mpcUnit->ClassStaticAsserts(pcSpecifier);
	bResult &= mpcUnit->GetClasses()->CheckVirtSpecifiers(pcSpecifier);
	pcClass = pcSpecifier->mpcSymbol ? mpcUnit->GetClasses()->GetClass(pcSpecifier->mpcSymbol, pcSpecifier) : NULL;
	if (pcClass && !pcClass->IsComplete() && !pcClass->IsBeingMade())
	{
		bResult &= mpcUnit->GetClasses()->CompleteClass(pcClass, pcSpecifier);
	}
	CompleteNested(pcSpecifier);
	CheckDefaultArguments(true);
	mpcDiagnostics->EndLoud();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// A declaration in a block: an error for one that is only at namespace
// scope (a namespace's, a function's definition).  True for any other.
// [basic.namespace] 1, [dcl.fct.def.general] 2, [class.local] 2
//
//////////////////////////////////////////////////////////////////////////
bool CCPPCheck::CheckBlockDeclaration(CCPPSyntax* pcDeclaration)
{
	if (!pcDeclaration)
	{
		return true;
	}
	switch (pcDeclaration->GetKind())
	{
	case CPPS_Namespace:
		return mpcDiagnostics->ReportError(pcDeclaration, "A namespace is declared outside any function");
	case CPPS_FunctionDefinition:
		return mpcDiagnostics->ReportError(pcDeclaration, "A function is defined outside any function: a local class's member functions are defined in the class");
	default:
		return true;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Why a string literal doesn't initialise an array of psElement: the
// array's elements are its kind of character.  [dcl.init.string] 1
//
//////////////////////////////////////////////////////////////////////////
const char* CCPPCheck::StringArrayError(CCPPSyntax* pcString, SCPP65Type* psElement)
{
	if (!psElement->IsInteger() || (psElement->eKind == CPP65TK_Bool))
	{
		return "A string initialises an array of characters only";
	}
	return (mpcStrings->StringElementBytes(pcString) == 1) ? "A string without a prefix (or u8) initialises an array of char only" : "A wide string initialises an array of its own kind of character only: wchar_t for L, char16_t for u, char32_t for U";
}


//////////////////////////////////////////////////////////////////////////
//
// The case and default labels of a switch, in order (not those of
// switches inside it).
//
//////////////////////////////////////////////////////////////////////////
void CCPPCheck::SwitchCases(CCPPSyntax* pcNode, CArraySyntax* papcCases)
{
	size	i;

	if (!pcNode || (pcNode->GetKind() == CPPS_SwitchStatement) || (pcNode->GetKind() == CPPS_LambdaExpression) || (pcNode->GetKind() == CPPS_ClassSpecifier))
	{
		return;
	}
	if (pcNode->GetKind() == CPPS_CaseStatement)
	{
		papcCases->Add(pcNode);
	}
	for (i = 0; i < pcNode->NumChildren(); i++)
	{
		SwitchCases(pcNode->GetChild(i), papcCases);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether no case label of a switch (in pcNode and what follows) jumps into
// the scope of a local that is initialised, or whose class makes or
// destroys it by code: *pbInScope says one has been passed in the scope the
// walk is in.  A scope's declarations stop at its end; a label's statement
// is in the scope the label is in.  [stmt.dcl] 3
//
//////////////////////////////////////////////////////////////////////////
bool CCPPCheck::SwitchJumps(CCPPSyntax* pcNode, bool* pbInScope)
{
	CCPPSyntaxSimpleDeclaration*	pcDeclaration;
	CCPPSyntaxInitDeclarator*		pcInit;
	CCPPVariable*					pcVariable;
	SCPP65Type*						psType;
	size							i;
	bool							bOuter;
	bool							bResult;

	if (!pcNode || (pcNode->GetKind() == CPPS_SwitchStatement) || (pcNode->GetKind() == CPPS_LambdaExpression) || (pcNode->GetKind() == CPPS_ClassSpecifier))
	{
		return true;
	}
	switch (pcNode->GetKind())
	{
	case CPPS_CaseStatement:
		if (*pbInScope)
		{
			return mpcDiagnostics->ReportOnce(pcNode, "The case label jumps past an initialised local into its scope: put the local in a block of its own");
		}
		return SwitchJumps(((CCPPSyntaxCaseStatement*)pcNode)->mpcStatement, pbInScope);

	case CPPS_LabelStatement:
		return SwitchJumps(((CCPPSyntaxLabelStatement*)pcNode)->mpcStatement, pbInScope);

	case CPPS_DeclarationStatement:
		pcDeclaration = (CCPPSyntaxSimpleDeclaration*)((CCPPSyntaxDeclarationStatement*)pcNode)->mpcDeclaration;
		if (!pcDeclaration || (pcDeclaration->GetKind() != CPPS_SimpleDeclaration) || (pcDeclaration->mpcSpecifiers && (pcDeclaration->mpcSpecifiers->muiFlags & (CPPDS_STATIC | CPPDS_EXTERN | CPPDS_TYPEDEF | CPPDS_THREAD_LOCAL))))
		{
			return true;
		}
		for (i = 0; i < pcDeclaration->macpDeclarators.NumElements(); i++)
		{
			pcInit = (CCPPSyntaxInitDeclarator*)pcDeclaration->macpDeclarators.GetPtr(i);
			if (pcInit->mpcDeclarator->IsFunction())
			{
				continue;
			}
			pcVariable = pcInit->mpcSymbol ? mpcUnit->GetVariable(pcInit->mpcSymbol) : NULL;
			psType = pcVariable ? pcVariable->mpsType : NULL;
			while (psType && psType->IsArray())
			{
				psType = psType->psBase;
			}
			if (pcInit->mpcInitializer || (psType && psType->IsClass() && (psType->pcClass->NeedsConstructor() || psType->pcClass->mpcDestructor)))
			{
				*pbInScope = true;
			}
		}
		return true;

	default:
		bOuter = *pbInScope;
		bResult = true;
		for (i = 0; i < pcNode->NumChildren(); i++)
		{
			bResult &= SwitchJumps(pcNode->GetChild(i), pbInScope);
		}
		*pbInScope = bOuter;
		return bResult;
	}
}


//////////////////////////////////////////////////////////////////////////
//
// What a return statement gives its function: no value (but a void one)
// to a void function, and to an object of a class one its constructor
// that isn't explicit makes (return copy initialises).  An error if not.
// [stmt.return] 2
//
//////////////////////////////////////////////////////////////////////////
bool CCPPCheck::CheckReturn(CCPPFunction* pcFunction, CCPPSyntaxReturnStatement* pcReturn)
{
	SCPP65Type*				psReturn;
	SCPP65Type*				psValue;
	CArraySyntax			apcValue;
	CArraySyntax*			papcArguments;
	CCPPSyntax*				pcFunctionName;
	CCPPBoundConstruction	cBound;
	size					uiErrors;
	bool					bResult;

	psReturn = pcFunction->mpsReturn;
	if (!pcReturn->mpcValue && psReturn && (psReturn != &mpcTypes->msUndeduced) && (pcFunction->meKind == CPPFK_Function) && !psReturn->IsVoid())
	{
		return mpcDiagnostics->ReportOnce(pcReturn, "The function returns a value: return; is for a void function");
	}
	if (!pcReturn->mpcValue || !psReturn || (psReturn == &mpcTypes->msUndeduced) || (pcFunction->meKind != CPPFK_Function))
	{
		return true;
	}
	if (psReturn->IsVoid())
	{
		if (pcReturn->mpcValue->GetKind() == CPPS_InitializerList)
		{
			return mpcDiagnostics->ReportOnce(pcReturn, "A void function returns no value");
		}
		mpcDiagnostics->BeginQuiet();
		psValue = mpcTypeChecker->TypeOf(pcReturn->mpcValue);
		mpcDiagnostics->EndQuiet();
		return !psValue || psValue->IsVoid() || mpcDiagnostics->ReportOnce(pcReturn, "A void function returns no value");
	}
	if (!mpcUnit->GetExceptions()->CheckReturnedExceptions(pcFunction, pcReturn))
	{
		//[except.spec] 5
		return false;
	}
	pcFunctionName = (psReturn->IsReference() && psReturn->psBase->IsFunction()) ? mpcBinder->FunctionNameOf(pcReturn->mpcValue) : NULL;
	if (pcFunctionName && (pcFunctionName->GetWrittenName()->mpcSymbol || (pcFunctionName->GetKind() == CPPS_MemberExpression)))
	{
		mpcDiagnostics->BeginLoud();
		bResult = mpcTypeChecker->BindsFunction(psReturn, pcFunctionName, pcReturn->mpcValue);
		mpcDiagnostics->EndLoud();
		return bResult;
	}
	if (!psReturn->IsClass() || !mpcUnit->GetClasses()->CompleteClass(psReturn->pcClass, pcReturn))
	{
		return true;
	}
	apcValue.Init();
	apcValue.Add(pcReturn->mpcValue);
	papcArguments = &apcValue;
	if (pcReturn->mpcValue->GetKind() == CPPS_InitializerList)
	{
		papcArguments = mpcUnit->GetPacks()->ListElements(pcReturn->mpcValue);
	}
	else
	{
		mpcDiagnostics->BeginQuiet();
		psValue = mpcTypeChecker->TypeOf(pcReturn->mpcValue);
		mpcDiagnostics->EndQuiet();
		psValue = psValue ? psValue->WithoutReference() : NULL;
		if (!psValue)
		{
			//X() of a class whose destructor can't be reached: what is wrong is said aloud, as below.
			uiErrors = mpcDiagnostics->GetErrors()->NumErrors();
			mpcTypeChecker->ReportTypeOf(pcReturn->mpcValue);
			if (mpcDiagnostics->GetErrors()->NumErrors() > uiErrors)
			{
				apcValue.Kill();
				return false;
			}
		}
		if (!psValue || (psValue->IsClass() && mpcUnit->GetClasses()->IsDerived(psValue->pcClass, psReturn->pcClass, NULL)))
		{
			//An object of a derived class is copied as its one base of the type.  [class.mi] 4  A temporary of the class
			//is made where the result is, but the copy it stands for must be one that could be made (said aloud: the
			//front end works quietly).  [class.copy] 31
			apcValue.Kill();
			if (psValue && (psValue->pcClass == psReturn->pcClass) && mpcUnit->GetTypeChecker()->IsMadeObject(pcReturn->mpcValue, psReturn->pcClass))
			{
				mpcDiagnostics->BeginLoud();
				bResult = mpcUnit->GetTypeChecker()->ElidedCopy(psReturn->pcClass, pcReturn->mpcValue, pcReturn);
				mpcDiagnostics->EndLoud();
				return bResult;
			}
			if (psValue && mpcUnit->GetSemanticPass())
			{
				//The result is made from the object as the front end makes it: a local by its move constructor, any other
				//object by its copy constructor, which must be one that can be called there.  [class.copy] 32
				return mpcUnit->GetTypeChecker()->Construct(psReturn->Unqualified(), NULL, pcReturn->mpcValue, pcReturn);
			}
			if (psValue && (mpcBinder->DefaultedCopier(psReturn->pcClass, false, false) || mpcBinder->DefaultedCopier(psReturn->pcClass, false, true)))
			{
				//A build asks it only of a class whose compiler's own copy has an access.  [class.access] 4
				mpcDiagnostics->BeginLoud();
				bResult = mpcUnit->GetTypeChecker()->Construct(psReturn->Unqualified(), NULL, pcReturn->mpcValue, pcReturn);
				mpcDiagnostics->EndLoud();
				return bResult;
			}
			return !psValue || (psValue->pcClass == psReturn->pcClass) || mpcBinder->HasOneBase(psValue->pcClass, psReturn->pcClass, pcReturn);
		}
	}
	bResult = true;
	mpcDiagnostics->BeginQuiet();
	if ((papcArguments->NumElements() > 0) && psReturn->pcClass->mbConstructors && mpcBinder->BindConstruction(psReturn->pcClass, papcArguments, pcReturn, &cBound, false) && (cBound.meHow == CPPBO_Constructor))
	{
		mpcDiagnostics->EndQuiet();
		if (cBound.mpcConstructor->mbExplicit)
		{
			bResult = mpcDiagnostics->ReportOnce(pcReturn, "An explicit constructor isn't used by return: write the class's name before the value");
		}
	}
	else
	{
		mpcDiagnostics->EndQuiet();
	}
	apcValue.Kill();
	return bResult;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether the conversion function that makes an object returned, pcValue,
// what its function returns, psReturn, no class (or what that refers to),
// may be named there.  An error if not.  Asked once the value's type is
// known, so that finding it says nothing new.  [class.access] 4,
// [class.protected] 1
//
//////////////////////////////////////////////////////////////////////////
bool CCPPCheck::ReachesReturnedConversion(SCPP65Type* psReturn, CCPPSyntax* pcValue)
{
	CCPPBoundConversion	cBound;
	bool				bReached;

	if ((pcValue->GetKind() == CPPS_InitializerList) || psReturn->WithoutReference()->IsClass())
	{
		return true;
	}
	mpcBinder->BindConversion(pcValue, psReturn->WithoutReference(), false, &cBound);
	if (cBound.meHow != CPPBV_Function)
	{
		return true;
	}
	mpcDiagnostics->BeginLoud();
	bReached = mpcBinder->CheckConversionAccess(cBound.mpcFunction, cBound.mpcClass, pcValue);
	mpcDiagnostics->EndLoud();
	return bReached;
}


//////////////////////////////////////////////////////////////////////////
//
// A return in a handler of a constructor's function-try-block: there is
// no object to return to, so the handler ends by rethrowing.  A lambda's
// return is its own function's.  [except.handle] 14
//
//////////////////////////////////////////////////////////////////////////
void CCPPCheck::CheckHandlerReturn(CCPPFunction* pcFunction, CCPPSyntax* pcReturn)
{
	CCPPSyntax*	pcParent;

	if (pcFunction->meKind != CPPFK_Constructor)
	{
		return;
	}
	for (pcParent = pcReturn->mpcParent; pcParent && (pcParent->GetKind() != CPPS_LambdaExpression); pcParent = pcParent->mpcParent)
	{
		if ((pcParent->GetKind() == CPPS_CatchHandler) && pcParent->mpcParent && (pcParent->mpcParent->GetKind() == CPPS_TryStatement) && ((CCPPSyntaxTryStatement*)pcParent->mpcParent)->IsFunctionBody())
		{
			mpcDiagnostics->ReportOnce(pcReturn, "A handler of a constructor's function-try-block can't return: it ends by rethrowing");
			return;
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPCheck::CheckChildren(CCPPSyntax* pcNode)
{
	CCPP65CheckChildren	cChildren;

	cChildren.mpcUnit = mpcUnit;
	pcNode->VisitFields(&cChildren);
}


//////////////////////////////////////////////////////////////////////////
//
// An expression is typed as a whole.  If it can't be, it is an error and
// its parts are typed on their own (quietly), so the names in them are
// still resolved: in f(a.Get(), x) with no f that fits, a.Get() still is.
//
//////////////////////////////////////////////////////////////////////////
void CCPPCheck::CheckExpression(CCPPSyntax* pcExpression)
{
	if (mpcTypeChecker->Value(pcExpression))
	{
		CheckLambdas(pcExpression);
		return;
	}
	mpcDiagnostics->BeginQuiet();
	CheckChildren(pcExpression);
	mpcDiagnostics->EndQuiet();
}


//////////////////////////////////////////////////////////////////////////
//
// The bodies of the lambdas in an expression that has been typed: typing
// one makes its closure, and says nothing of what its body does.
//
//////////////////////////////////////////////////////////////////////////
void CCPPCheck::CheckLambdas(CCPPSyntax* pcNode)
{
	CCPP65CheckLambdas	cChildren;

	if (!pcNode)
	{
		return;
	}
	if (pcNode->GetKind() == CPPS_LambdaExpression)
	{
		CheckLambda((CCPPSyntaxLambdaExpression*)pcNode);
		return;
	}
	cChildren.mpcUnit = mpcUnit;
	pcNode->VisitFields(&cChildren);
}


//////////////////////////////////////////////////////////////////////////
//
// A lambda's body is checked as its closure's operator() (a lambda in it
// in its turn), in the function the lambda is in, whether or not anything
// calls it.  A generic lambda's operator() is one for each call's
// arguments, checked when it is called.
//
//////////////////////////////////////////////////////////////////////////
void CCPPCheck::CheckLambda(CCPPSyntaxLambdaExpression* pcLambda)
{
	SCPPLambda*			psLambda;
	CCPPFunction*		pcCall;

	mpcDiagnostics->BeginQuiet();
	psLambda = mpcClosures->GetLambda(pcLambda);
	mpcDiagnostics->EndQuiet();
	pcCall = psLambda ? psLambda->pcCall : NULL;
	if (!pcCall || pcCall->mbGenerated)
	{
		return;
	}
	pcCall->mbGenerated = true;
	mpcUnit->EnterFunction(pcCall);
	mpcUnit->AddParameters(pcCall, pcCall->mpcDeclarator);
	mpcUnit->AllocateLocals(pcLambda->mpcDefinition->mpcBody);
	CheckNode(pcLambda->mpcDefinition->mpcBody);
	mpcUnit->LeaveFunction();
}


//////////////////////////////////////////////////////////////////////////
//
// A local (or static local) variable's initialiser, as the IR front end
// initialises it, and a constexpr local's value worked out as it is there.
// If it can't be, its expressions are typed on their own.
//
//////////////////////////////////////////////////////////////////////////
void CCPPCheck::CheckLocal(CCPPSyntaxInitDeclarator* pcInit)
{
	CCPPVariable*					pcVariable;
	CCPPSyntaxSimpleDeclaration*	pcDeclaration;

	if (pcInit->mpcDeclarator->IsFunction() || (pcInit->mpcSymbol && (pcInit->mpcSymbol->meKind == CPPSK_Function)))
	{
		mpcUnit->GetFunctionDeclarer()->DeclareBlockFunction(((CCPPSyntaxSimpleDeclaration*)pcInit->mpcParent)->mpcSpecifiers, pcInit);
		return;
	}
	mpcUnit->GetExceptions()->CheckPointerExceptions(pcInit);
	pcVariable = pcInit->mpcSymbol ? mpcUnit->GetVariable(pcInit->mpcSymbol) : NULL;
	//alignas on it is a power of two (AlignasAlignment says so).  [dcl.align] 2
	pcDeclaration = (CCPPSyntaxSimpleDeclaration*)pcInit->mpcParent;
	if (pcDeclaration && (pcDeclaration->GetKind() == CPPS_SimpleDeclaration) && pcDeclaration->mpcSpecifiers)
	{
		mpcUnit->GetClasses()->AlignasAlignment(&pcDeclaration->mpcSpecifiers->macpSpecifiers);
	}
	mpcUnit->GetClasses()->AlignasAlignment(&pcInit->mpcDeclarator->macpAttributes);
	if (pcVariable && mpcTypeChecker->CheckDeclared(pcVariable->mpsType, pcInit, pcInit->mpcInitializer))
	{
		WarnInitialiser(pcVariable->mpsType, pcInit->mpcInitializer);
		if (((pcVariable->meStorage == CPPVS_Local) || (pcVariable->meStorage == CPPVS_Static)) && pcDeclaration && (pcDeclaration->GetKind() == CPPS_SimpleDeclaration) && pcDeclaration->mpcSpecifiers && (pcDeclaration->mpcSpecifiers->muiFlags & CPPDS_CONSTEXPR))
		{
			//Its value is worked out as the IR front end works it out (the interpreter), so what isn't a constant is
			//an error here too.  [dcl.constexpr] 9
			mpcUnit->GetTypeChecker()->CheckConstexprLocal(pcVariable, pcInit);
		}
		return;
	}
	if (pcInit->mpcInitializer)
	{
		mpcDiagnostics->BeginQuiet();
		CheckNode(pcInit->mpcInitializer);
		mpcDiagnostics->EndQuiet();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The 16 bit warnings (CCPPWarnings) for a 65 target's initialiser of a
// psType, as the IR front end gives them: = value or (value) to a number.
// A list's are left (a constant that doesn't fit in braces is an error),
// and a reference's and a class's: they are no conversion of a number.  A
// return's value is one too (CheckNode).
//
//////////////////////////////////////////////////////////////////////////
void CCPPCheck::WarnInitialiser(SCPP65Type* psType, CCPPSyntax* pcInitialiser)
{
	CArraySyntax*	papcElements;

	if (!psType || !pcInitialiser || psType->IsReference() || !mpcUnit->GetWarner()->IsChecked())
	{
		return;
	}
	if (pcInitialiser->GetKind() == CPPS_ParenthesisedInitializer)
	{
		papcElements = mpcUnit->GetPacks()->ListElements(pcInitialiser);
		if (papcElements->NumElements() != 1)
		{
			return;
		}
		pcInitialiser = papcElements->GetPtr(0);
	}
	if (psType->IsInteger() && (pcInitialiser->GetKind() != CPPS_InitializerList))
	{
		mpcUnit->GetWarner()->ConversionOverflow(pcInitialiser, psType);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The expressions the type checker types (not initialiser lists, which
// are only typed for what they initialise).
//
//////////////////////////////////////////////////////////////////////////
bool CCPPCheck::IsCheckedExpression(CCPPSyntax* pcNode)
{
	ECPPSyntax	eKind;

	eKind = pcNode->GetKind();
	if ((eKind == CPPS_InitializerList) || (eKind == CPPS_ParenthesisedInitializer))
	{
		return false;
	}
	return (eKind >= CPPS_LiteralExpression) && (eKind <= CPPS_NoexceptExpression);
}


//////////////////////////////////////////////////////////////////////////
//
// The type checker found which function pcName calls (or names): the
// semantic pass is told, when checking.
//
//////////////////////////////////////////////////////////////////////////
void CCPPCheck::Resolved(CCPPSyntaxName* pcName, CCPPFunction* pcFunction)
{
	CCPPSyntaxName*	pcDeclared;
	CCPPSymbol*		pcSymbol;

	if (!pcName || !pcName->GetLast() || !pcFunction)
	{
		return;
	}
	pcSymbol = NULL;
	if (pcFunction->mpcDeclarator)
	{
		pcDeclared = pcFunction->mpcDeclarator->GetName();
		pcSymbol = pcDeclared ? pcDeclared->mpcSymbol : NULL;
	}
	if (!pcSymbol)
	{
		pcSymbol = pcName->mpcSymbol;
	}
	mpcUnit->GetObserver()->Resolved(pcName->GetLast()->miName, pcSymbol, pcFunction->mpcDeclarator);
}


//////////////////////////////////////////////////////////////////////////
//
// The type checker found the member (a field or a static member) pcName
// names.
//
//////////////////////////////////////////////////////////////////////////
void CCPPCheck::Resolved(CCPPSyntaxName* pcName, CCPPSymbol* pcSymbol)
{
	if (!pcName || !pcName->GetLast())
	{
		return;
	}
	mpcUnit->GetObserver()->Resolved(pcName->GetLast()->miName, pcSymbol, NULL);
}


//////////////////////////////////////////////////////////////////////////
//
// The type checker found the variable an expression names.  When checking,
// one that is evaluated is used, as it is in a build that writes its label:
// a template's is then instantiated, and checked (CheckInstanceData).
// [temp.inst] 2
//
//////////////////////////////////////////////////////////////////////////
void CCPPCheck::Evaluated(CCPPVariable* pcVariable)
{
	if (mpcUnit->GetSemanticPass() && !mpcContext->IsQuiet() && !mpcContext->IsUnevaluated())
	{
		pcVariable->Refer();
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A kept check has every template the unit declares as itself too
// (Refactorings.txt in the IDE, T3): a class template's instance with its
// parameters standing for themselves is completed, so its member
// functions are declared, those defined outside it with them; and a
// function template's, and a member template's of a class that isn't an
// instance (or is one as itself), is declared.  CheckDefinitions then
// checks their bodies, quietly: what is in a body that only a template
// argument would have (pv->Init(), a > b) can't be typed, which is no
// error, and the rest is typed in the template's own words, M* and
// CArray<M>&.  Completing a class can declare more templates (its member
// templates), so it is done before each round of definitions.
//
// An explicit specialisation has no parameters and is what it is; a
// partial specialisation is left (its instance as itself would need the
// pattern's arguments).
//
//////////////////////////////////////////////////////////////////////////
void CCPPCheck::CheckTemplatesAsThemselves(void)
{
	CCPPTemplate*	pcTemplate;
	CCPPClass*		pcClass;
	size			i;

	for (i = 0; i < mpcUnit->GetTemplates()->NumElements(); i++)
	{
		pcTemplate = mpcUnit->GetTemplates()->GetPtr(i);
		if (pcTemplate->mbAsItself)
		{
			continue;
		}
		pcTemplate->mbAsItself = true;
		if (!pcTemplate->mpcDeclaration || (pcTemplate->mpcDeclaration->macpParameters.NumElements() == 0) || (pcTemplate->mpcPrimary != pcTemplate) || pcTemplate->IsDeclaredClass())
		{
			continue;
		}

		if (pcTemplate->mpcDefinition && (pcTemplate->mpcDefinition->GetKind() == CPPS_ClassSpecifier))
		{
			mpcDiagnostics->BeginQuiet();
			pcClass = mpcUnit->GetInstantiator()->InstantiateClassAsItself(pcTemplate);
			if (pcClass)
			{
				mpcUnit->GetClasses()->CompleteClass(pcClass, pcTemplate->mpcDefinition);
			}
			mpcDiagnostics->EndQuiet();
		}
		else if (!pcTemplate->mbMember || (pcTemplate->mbMemberTemplate && pcTemplate->mpcClass && (!pcTemplate->mpcClass->mpcBindings || pcTemplate->mpcClass->mpcBindings->IsSelf())))
		{
			//A function template, or a member template in a class that isn't another instance.  A class template's
			//members defined outside it are declared with its instance (LayoutClass).
			mpcDiagnostics->BeginQuiet();
			mpcUnit->GetInstantiator()->InstantiateFunctionAsItself(pcTemplate);
			mpcDiagnostics->EndQuiet();
		}
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Whether what is being checked is written as it is checked: it is not
// in a template, or the template's parameters stand for themselves.  In
// an instance with arguments an expression's type is the instance's
// (CFoo*, where the template says M*), which isn't the type of what is
// written.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPCheck::IsCheckedAsWritten(void) const
{
	return !mpcContext->GetBindings() || mpcContext->GetBindings()->IsSelf();
}


//////////////////////////////////////////////////////////////////////////
//
// The type checker typed pcExpression: a kept check's pass is told, if
// it is checked as written.
//
//////////////////////////////////////////////////////////////////////////
void CCPPCheck::Typed(CCPPSyntax* pcExpression, SCPP65Type* psType)
{
	if (mbRemember && IsCheckedAsWritten())
	{
		mpcUnit->GetObserver()->Typed(pcExpression, psType);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The type checker found the type of the place pcExpression is.
//
//////////////////////////////////////////////////////////////////////////
void CCPPCheck::PlaceTyped(CCPPSyntax* pcExpression, SCPP65Type* psType)
{
	if (mbRemember && IsCheckedAsWritten())
	{
		mpcUnit->GetObserver()->PlaceTyped(pcExpression, psType);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The type checker found the place pcExpression is can be changed there
// (CPPPC_): bound to a reference that isn't const, its address taken, or
// a member function that isn't const called on it.
//
//////////////////////////////////////////////////////////////////////////
void CCPPCheck::Changed(CCPPSyntax* pcExpression, uint8 uiChanges)
{
	if (mbRemember)
	{
		mpcUnit->GetObserver()->Changed(pcExpression, uiChanges);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The function pcDeclarator declares or defines, NULL if the unit has
// none: not an instance of a template, which the template's declarator
// is shared by.
//
//////////////////////////////////////////////////////////////////////////
CCPPFunction* CCPPCheck::FindDeclaredFunction(CCPPSyntaxDeclarator* pcDeclarator)
{
	CCPPFunction*	pcFunction;
	size			i;

	for (i = 0; pcDeclarator && (i < mpcUnit->GetFunctions()->NumElements()); i++)
	{
		pcFunction = mpcUnit->GetFunctions()->GetPtr(i);
		if (pcFunction->mpcBindings || pcFunction->mpcTemplate)
		{
			continue;
		}
		if ((pcFunction->mpcDeclarator == pcDeclarator) || (pcFunction->mpcDefinition && (pcFunction->mpcDefinition->mpcDeclarator == pcDeclarator)))
		{
			return pcFunction;
		}
	}
	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A class can be the name of a template's instance: "class CTank :
// public CTankTemplate<CGauge> {};", where a typedef would be another
// name for the same type, is a type of its own that can be declared
// ahead of its definition.  Nothing says a class is one; it is one if a
// template's instance is its only base and it has nothing of its own but
// constructors (which hand what they are given to the instance's).
//
// Where such a class is declared, writing the instance out
// ("CTankTemplate<CGauge>* pcTank") names another type than the one the
// rest of the code uses: a warning says to use the name.  Not in the
// class's own list of bases or its constructors' initialisers, which
// have to name the instance; not in a template; not above the class; and
// not for an instance written another way than the class's base is (a
// typedef of its argument, say), which isn't looked for.  A class in a
// header whose declarations nothing has named yet isn't parsed, and so
// isn't found.
//
// The tree is not walked whole, which cost a tenth of a compile: a class
// starts with its class key and an instance with the identifier the
// class's base starts with, those tokens are marked, and only the nodes
// that have one are entered (CCPPTokenMarks).
//
//////////////////////////////////////////////////////////////////////////
void CCPPCheck::ReportNamedInstances(void)
{
	CCPPNamedInstanceFinder	cFinder;
	CArrayCPPNameClasses	apcClasses;
	CCPPTokenMarks			cMarks;

	if (!mpcTree->GetRoot())
	{
		return;
	}
	apcClasses.Init();
	cFinder.mpcUnit = mpcUnit;
	cFinder.mpapcClasses = &apcClasses;
	cFinder.mpcMarks = &cMarks;
	cFinder.miTemplates = 0;
	cFinder.miInitializers = 0;
	cFinder.muiVisited = 0;
	cFinder.mbClasses = true;
	MarkClassKeys(&cMarks);
	mpcTree->GetRoot()->VisitFields(&cFinder);
	cMarks.Kill();
	if (apcClasses.NumElements() > 0)
	{
		cFinder.mbClasses = false;
		MarkNameClassBases(&cMarks, &apcClasses);
		mpcTree->GetRoot()->VisitFields(&cFinder);
		cMarks.Kill();
	}
	mpcUnit->GetStatistics()->Count(CPPCC_NamedInstanceNodes, cFinder.muiVisited);
	apcClasses.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Marks the unit's class keys (class, struct, union): a class's definition
// has one among its tokens.
//
//////////////////////////////////////////////////////////////////////////
void CCPPCheck::MarkClassKeys(CCPPTokenMarks* pcMarks)
{
	CCPPToken*			pcToken;
	CCTReservedWord*	pcWord;
	size				uiTokens;
	size				i;

	uiTokens = mpcTokeniser->NumTokens();
	pcMarks->Init(uiTokens);
	for (i = 0; i < uiTokens; i++)
	{
		pcToken = mpcTokeniser->Get(i);
		pcWord = (pcToken && pcToken->IsReservedWord()) ? (CCTReservedWord*)pcToken : NULL;
		pcMarks->Next(pcWord && IsCPPClassKey(pcWord->GetToken()));
	}
}


//////////////////////////////////////////////////////////////////////////
//
// Marks the tokens that an instance one of the classes is the name of can
// start with: the identifier the class's base starts with (CTankTemplate,
// or the namespace it is qualified by), as NamedInstance takes an instance
// to be written as the base is from its first token.  Every token is
// marked if a base starts with anything but an identifier.
//
//////////////////////////////////////////////////////////////////////////
void CCPPCheck::MarkNameClassBases(CCPPTokenMarks* pcMarks, CArrayCPPNameClasses* papcClasses)
{
	CArrayInt32		aiStarts;
	CCPPSyntaxName*	pcBase;
	CCPPToken*		pcToken;
	int32*			paiStarts;
	int32			iIdentifier;
	size			uiTokens;
	size			uiLow;
	size			uiHigh;
	size			uiMiddle;
	size			i;
	bool			bAll;

	uiTokens = mpcTokeniser->NumTokens();
	aiStarts.Init();
	bAll = false;
	for (i = 0; i < papcClasses->NumElements(); i++)
	{
		pcBase = ((CCPPSyntaxBaseSpecifier*)papcClasses->GetPtr(i)->macpBases.GetPtr(0))->mpcName;
		pcToken = ((pcBase->miFirstToken >= 0) && ((size)pcBase->miFirstToken < uiTokens)) ? mpcTokeniser->Get((size)pcBase->miFirstToken) : NULL;
		if (pcToken && pcToken->IsIdentifier())
		{
			aiStarts.AddIfUnique(((CCTIdentifier*)pcToken)->miIdentifier);
		}
		else
		{
			bAll = true;
		}
	}
	aiStarts.QuickSort();
	paiStarts = aiStarts.GetData();

	pcMarks->Init(uiTokens);
	for (i = 0; i < uiTokens; i++)
	{
		pcToken = mpcTokeniser->Get(i);
		uiLow = 0;
		uiHigh = (!bAll && pcToken && pcToken->IsIdentifier()) ? aiStarts.NumElements() : 0;
		iIdentifier = (uiHigh > 0) ? ((CCTIdentifier*)pcToken)->miIdentifier : 0;
		while (uiLow < uiHigh)
		{
			uiMiddle = (uiLow + uiHigh) / 2;
			if (paiStarts[uiMiddle] < iIdentifier)
			{
				uiLow = uiMiddle + 1;
			}
			else
			{
				uiHigh = uiMiddle;
			}
		}
		pcMarks->Next(bAll || ((uiLow < aiStarts.NumElements()) && pcToken && pcToken->IsIdentifier() && (paiStarts[uiLow] == ((CCTIdentifier*)pcToken)->miIdentifier)));
	}
	aiStarts.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// Whether a class is the name of a template's instance: it has a name,
// one base that is written with template arguments, and no members but
// constructors (declared or defined), with the access they are given.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPCheck::IsNameClass(CCPPSyntaxClassSpecifier* pcClass)
{
	CCPPSyntaxBaseSpecifier*	pcBase;
	CCPPSyntax*					pcMember;
	CCPPSyntaxDeclarator*		pcDeclarator;
	CCPPSyntaxNameComponent*	pcName;
	CChars						szClass;
	CChars						szMember;
	size						i;
	bool						bConstructor;

	if (!pcClass->mpcName || !pcClass->mpcName->GetLast() || (pcClass->macpBases.NumElements() != 1))
	{
		return false;
	}
	pcBase = (CCPPSyntaxBaseSpecifier*)pcClass->macpBases.GetPtr(0);
	if ((pcBase->GetKind() != CPPS_BaseSpecifier) || !pcBase->mpcName || !pcBase->mpcName->GetLast() || !pcBase->mpcName->GetLast()->mbTemplateArguments)
	{
		return false;
	}
	szClass.Init();
	AppendTokensText(pcClass->mpcName->GetLast()->miName, pcClass->mpcName->GetLast()->miName, &szClass);
	bConstructor = true;
	for (i = 0; bConstructor && (i < pcClass->macpMembers.NumElements()); i++)
	{
		pcMember = pcClass->macpMembers.GetPtr(i);
		pcDeclarator = NULL;
		if (pcMember->GetKind() == CPPS_AccessSpecifier)
		{
			continue;
		}
		if (pcMember->GetKind() == CPPS_FunctionDefinition)
		{
			pcDeclarator = ((CCPPSyntaxFunctionDefinition*)pcMember)->mpcDeclarator;
		}
		else if ((pcMember->GetKind() == CPPS_SimpleDeclaration) && (((CCPPSyntaxSimpleDeclaration*)pcMember)->macpDeclarators.NumElements() == 1) &&
				 (((CCPPSyntaxSimpleDeclaration*)pcMember)->macpDeclarators.GetPtr(0)->GetKind() == CPPS_InitDeclarator))
		{
			pcDeclarator = ((CCPPSyntaxInitDeclarator*)((CCPPSyntaxSimpleDeclaration*)pcMember)->macpDeclarators.GetPtr(0))->mpcDeclarator;
		}
		pcName = (pcDeclarator && pcDeclarator->mpcName) ? pcDeclarator->mpcName->GetLast() : NULL;
		bConstructor = pcName && (pcName->meKind == CPPNC_Identifier) && (pcDeclarator->macpPrefix.NumElements() == 0) && (pcDeclarator->macpSuffixes.NumElements() > 0);
		if (bConstructor)
		{
			szMember.Init();
			AppendTokensText(pcName->miName, pcName->miName, &szMember);
			bConstructor = szMember.Equals(szClass.Text());
			szMember.Kill();
		}
	}
	szClass.Kill();
	return bConstructor;
}


//////////////////////////////////////////////////////////////////////////
//
// A name's component written with template arguments: a warning if it is
// a template's instance that a class declared above it is the name of.
// It is the instance if it is written as the class's base is, from the
// start of its name to the end of its arguments.
//
//////////////////////////////////////////////////////////////////////////
void CCPPCheck::NamedInstance(CCPPSyntaxNameComponent* pcComponent, CArrayCPPNameClasses* papcClasses)
{
	CCPPSyntaxClassSpecifier*	pcClass;
	CCPPSyntaxName*				pcBase;
	CCPPSyntaxName*				pcName;
	SPreprocessedToken*			psSource;
	CChars						szInstance;
	CChars						szBase;
	CChars						szMessage;
	size						i;

	if (!pcComponent->mbTemplateArguments || !pcComponent->mpcParent || (pcComponent->mpcParent->GetKind() != CPPS_Name) || (pcComponent->miFirstToken < 0))
	{
		return;
	}
	pcName = (CCPPSyntaxName*)pcComponent->mpcParent;
	psSource = mpcTokeniser->GetSource(mpcTokeniser->Get((size)pcName->miFirstToken));
	if (!psSource || (psSource->pcFile && psSource->pcFile->IsSystemFile()))
	{
		return;
	}
	szInstance.Init();
	AppendTokensText(pcName->miFirstToken, pcComponent->miLastToken, &szInstance);
	for (i = 0; i < papcClasses->NumElements(); i++)
	{
		pcClass = papcClasses->GetPtr(i);
		pcBase = ((CCPPSyntaxBaseSpecifier*)pcClass->macpBases.GetPtr(0))->mpcName;
		if ((pcBase == pcName) || (pcClass->miLastToken > pcName->miFirstToken))
		{
			continue;
		}
		szBase.Init();
		AppendTokensText(pcBase->miFirstToken, pcBase->miLastToken, &szBase);
		if (szBase.Equals(szInstance.Text()))
		{
			szMessage.Init(szInstance);
			szMessage.Append(" has the name ");
			AppendTokensText(pcClass->mpcName->GetLast()->miName, pcClass->mpcName->GetLast()->miName, &szMessage);
			szMessage.Append(": use the name, which is a type of its own");
			mpcDiagnostics->Warning(pcName, szMessage.Text());
			szMessage.Kill();
			szBase.Kill();
			break;
		}
		szBase.Kill();
	}
	szInstance.Kill();
}


//////////////////////////////////////////////////////////////////////////
//
// A run of tokens as they are written, with nothing between them:
// "CTankTemplate<CGauge>" however it was spaced.
//
//////////////////////////////////////////////////////////////////////////
void CCPPCheck::AppendTokensText(int iFirstToken, int iLastToken, CChars* pszDest)
{
	SPreprocessedToken*	psSource;
	int					i;

	for (i = iFirstToken; (i >= 0) && (i <= iLastToken) && ((size)i < mpcTokeniser->NumTokens()); i++)
	{
		psSource = mpcTokeniser->GetSource(mpcTokeniser->Get((size)i));
		if (psSource && psSource->szText)
		{
			pszDest->Append(psSource->szText, psSource->uiLength);
		}
	}
}

