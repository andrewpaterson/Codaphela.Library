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
#include "BaseLib/SystemAllocator.h"
#include "CPPSyntaxes.h"
#include "CPPSymbol.h"


//The name of each kind of node, indexed by ECPPSyntax, for TypePrint.
#define CPP_SYNTAX_NAME(N)	#N,
char* gaszSyntaxKindNames[] =
{
	CPP_SYNTAX_KINDS(CPP_SYNTAX_NAME)
};
#undef CPP_SYNTAX_NAME


//////////////////////////////////////////////////////////////////////////
//
// What a node's own arrays are made with: its tree's (an arena when the
// tree is given one, CCPPSyntaxTree::Init).  Init the node first.
//
//////////////////////////////////////////////////////////////////////////
CMallocator* CCPPSyntax::NodeArrayMallocator(void)
{
	if (mpcTree)
	{
		return mpcTree->GetNodeArrayMallocator();
	}
	return &gcSystemAllocator;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPSyntax::Init(CCPPSyntaxTree* pcTree, CCPPSyntax* pcParent)
{
	mpcTree = pcTree;
	mpcParent = pcParent;
	miFirstToken = -1;
	miLastToken = -1;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPSyntax::Kill(void)
{
	mpcTree = NULL;
	mpcParent = NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
char* CCPPSyntax::GetType(void)
{
	//The kind's name.  One table instead of an override in every node class.
	return gaszSyntaxKindNames[GetKind()];
}


//Counts a node's children (CCPPSyntax::NumChildren): one for each Child field (even if NULL), and the nodes in each
//Children field.
class CCPPSyntaxChildCounter : public CCPPSyntaxFields
{
public:
	size	muiChildren;

	void	NodeField(CCPPSyntax** ppcNode) override		{ muiChildren++; }
	void	NodesField(CArraySyntax* papcNodes) override	{ muiChildren += papcNodes->NumElements(); }
};


//Type prints a node's children (CCPPSyntax::TypePrint).
class CCPPSyntaxTypePrinter : public CCPPSyntaxChildVisitor
{
public:
	CChars*	mpszDest;
	int		miDepth;

	void	Visit(CCPPSyntax* pcChild) override	{ pcChild->TypePrint(mpszDest, miDepth); }
};


//Finds a node's child by index (CCPPSyntax::GetChild), counting as CCPPSyntaxChildCounter does.
class CCPPSyntaxChildFinder : public CCPPSyntaxFields
{
public:
	size		muiIndex;		//The children still to pass.
	bool		mbFound;
	CCPPSyntax*	mpcChild;

	void	NodeField(CCPPSyntax** ppcNode) override
	{
		if (!mbFound)
		{
			if (muiIndex == 0)
			{
				mpcChild = *ppcNode;
				mbFound = true;
			}
			else
			{
				muiIndex--;
			}
		}
	}

	void	NodesField(CArraySyntax* papcNodes) override
	{
		if (!mbFound)
		{
			if (muiIndex < papcNodes->NumElements())
			{
				mpcChild = papcNodes->GetPtr(muiIndex);
				mbFound = true;
			}
			else
			{
				muiIndex -= papcNodes->NumElements();
			}
		}
	}
};


//////////////////////////////////////////////////////////////////////////
//
// Gives the node's fields to pcFields, in the order they are declared.
// A node with no fields of its own gives none.
//
//////////////////////////////////////////////////////////////////////////
void CCPPSyntax::VisitFields(CCPPSyntaxFields* pcFields)
{
}


//////////////////////////////////////////////////////////////////////////
//
// The node's children, from its fields: each Child field is one (even if
// it is NULL), and each Children field is as many as it holds.
//
//////////////////////////////////////////////////////////////////////////
size CCPPSyntax::NumChildren(void)
{
	CCPPSyntaxChildCounter	cCounter;

	cCounter.muiChildren = 0;
	VisitFields(&cCounter);
	return cCounter.muiChildren;
}


//////////////////////////////////////////////////////////////////////////
//
// The node's iIndex'th child (NULL if its field is NULL, or there are
// fewer children).
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntax* CCPPSyntax::GetChild(size iIndex)
{
	CCPPSyntaxChildFinder	cFinder;

	cFinder.muiIndex = iIndex;
	cFinder.mbFound = false;
	cFinder.mpcChild = NULL;
	VisitFields(&cFinder);
	return cFinder.mpcChild;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPSyntax::TypePrint(CChars* pszDest, int iDepth)
{
	CCPPSyntaxTypePrinter	cChildren;

	pszDest->Append(' ', iDepth * 2);
	pszDest->Append(GetType());
	pszDest->Append(" [");
	pszDest->Append(miFirstToken);
	pszDest->Append(", ");
	pszDest->Append(miLastToken);
	pszDest->Append("]\n");

	cChildren.mpszDest = pszDest;
	cChildren.miDepth = iDepth + 1;
	VisitFields(&cChildren);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPSyntax::SetTokens(int iFirstToken, int iLastToken)
{
	miFirstToken = iFirstToken;
	miLastToken = iLastToken;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPSyntax::Dump(void)
{
	CChars	sz;

	sz.Init();
	PrettyPrint(&sz, 0);
	sz.DumpKill();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPSyntax::Indent(CChars* pszDest, int iDepth)
{
	pszDest->Append('\t', iDepth);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPSyntax::AppendToken(CChars* pszDest, int iToken)
{
	CCPPTokeniser*	pcTokeniser;
	CCPPToken*		pcToken;

	pcTokeniser = mpcTree->GetTokeniser();
	pcToken = pcTokeniser->Get(iToken);
	if (pcToken)
	{
		pcToken->Append(pszDest, pcTokeniser);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPSyntax::AppendTokens(CChars* pszDest, int iFirstToken, int iLastToken)
{
	CCPPTokeniser*		pcTokeniser;
	CCPPToken*			pcToken;
	SPreprocessedToken*	psSource;
	SPreprocessedToken*	psPrevious;
	int					i;

	//The tokens with a space where the source had space, or where they would run together.
	pcTokeniser = mpcTree->GetTokeniser();
	psPrevious = NULL;
	for (i = iFirstToken; i <= iLastToken; i++)
	{
		pcToken = pcTokeniser->Get(i);
		if (!pcToken)
		{
			break;
		}
		psSource = pcTokeniser->GetSource(pcToken);
		if (psPrevious && (psSource->HasLeadingSpace() || psSource->IsStartOfLine() || PreprocessedTokensNeedSpace(psPrevious, psSource)))
		{
			pszDest->Append(' ');
		}
		pcToken->Append(pszDest, pcTokeniser);
		psPrevious = psSource;
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPSyntax::PrintKeyword(CChars* pszDest, ECppTokens eToken)
{
	pszDest->Append(mpcTree->GetTokeniser()->GetReservedWord(eToken));
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPSyntax::PrintNode(CChars* pszDest, CCPPSyntax* pcNode, int iDepth)
{
	if (pcNode)
	{
		pcNode->PrettyPrint(pszDest, iDepth);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPSyntax::PrintList(CChars* pszDest, CArraySyntax* papcNodes, char* szSeparator, int iDepth)
{
	size	i;

	for (i = 0; i < papcNodes->NumElements(); i++)
	{
		if (i > 0)
		{
			pszDest->Append(szSeparator);
		}
		papcNodes->GetPtr(i)->PrettyPrint(pszDest, iDepth);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPSyntax::PrintDeclarations(CChars* pszDest, CArraySyntax* papcNodes, int iDepth)
{
	size	i;

	for (i = 0; i < papcNodes->NumElements(); i++)
	{
		papcNodes->GetPtr(i)->PrettyPrint(pszDest, iDepth);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// The declarations in braces, on lines of their own, with no new line after
// the last.
//
//////////////////////////////////////////////////////////////////////////
void CCPPSyntax::PrintDeclarationBlock(CChars* pszDest, CArraySyntax* papcNodes, int iDepth)
{
	pszDest->AppendNewLine();
	Indent(pszDest, iDepth);
	pszDest->Append("{\n");
	PrintDeclarations(pszDest, papcNodes, iDepth + 1);
	Indent(pszDest, iDepth);
	pszDest->Append('}');
}


//////////////////////////////////////////////////////////////////////////
//
// The attributes, if there are any, after a space.
//
//////////////////////////////////////////////////////////////////////////
void CCPPSyntax::PrintAttributes(CChars* pszDest, CArraySyntax* papcAttributes, int iDepth)
{
	if (papcAttributes->NumElements() > 0)
	{
		pszDest->Append(' ');
		PrintList(pszDest, papcAttributes, " ", iDepth);
	}
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPSyntax::PrintStatements(CChars* pszDest, CArraySyntax* papcNodes, int iDepth)
{
	PrintDeclarations(pszDest, papcNodes, iDepth);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPSyntax::PrintCondition(CChars* pszDest, CCPPSyntax* pcCondition)
{
	//A condition is an expression or a declaration, as in if (int x = f()).  [stmt.select]
	PrintNode(pszDest, pcCondition, 0);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
void CCPPSyntax::PrintSubStatement(CChars* pszDest, CCPPSyntax* pcStatement, int iDepth)
{
	if (!pcStatement)
	{
		return;
	}
	if (pcStatement->GetKind() == CPPS_CompoundStatement)
	{
		pcStatement->PrettyPrint(pszDest, iDepth);
	}
	else
	{
		pcStatement->PrettyPrint(pszDest, iDepth + 1);
	}
}


//////////////////////////////////////////////////////////////////////////
//
// A statement that is a keyword, a condition in brackets and a body.
//
//////////////////////////////////////////////////////////////////////////
void CCPPSyntax::PrintConditionStatement(CChars* pszDest, const char* szKeyword, CCPPSyntax* pcCondition, CCPPSyntax* pcBody, int iDepth)
{
	Indent(pszDest, iDepth);
	pszDest->Append(szKeyword);
	pszDest->Append(" (");
	PrintCondition(pszDest, pcCondition);
	pszDest->Append(")\n");
	PrintSubStatement(pszDest, pcBody, iDepth);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether this is object.*member or pointer->*member.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPSyntax::IsMemberPointerOperator(void)
{
	ECppTokens	eOperator;

	if (GetKind() != CPPS_BinaryExpression)
	{
		return false;
	}
	eOperator = ((CCPPSyntaxBinaryExpression*)this)->meOperator;
	return (eOperator == CT_MemberFunctionPointerIndirection) || (eOperator == CT_MemberByPointerFunctionPointerIndirection);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether this is a function's name: the function itself, an lvalue,
// where it isn't converted to a pointer to it.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPSyntax::NamesFunction(void)
{
	CCPPSymbol*	pcSymbol;

	if (GetKind() != CPPS_IdExpression)
	{
		return false;
	}
	pcSymbol = ((CCPPSyntaxIdExpression*)this)->mpcName->mpcSymbol;
	return pcSymbol && (pcSymbol->meKind == CPPSK_Function);
}


//////////////////////////////////////////////////////////////////////////
//
// Whether it is written as what an object is named by: a name, a member of
// an object or an element of an array.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPSyntax::NamesObject(void)
{
	return (GetKind() == CPPS_IdExpression) || (GetKind() == CPPS_MemberExpression) || (GetKind() == CPPS_SubscriptExpression);
}


//////////////////////////////////////////////////////////////////////////
//
// The name in a name used as an expression, or in object.name or
// pointer->name.  NULL for any other expression.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxName* CCPPSyntax::GetWrittenName(void)
{
	if (GetKind() == CPPS_IdExpression)
	{
		return ((CCPPSyntaxIdExpression*)this)->mpcName;
	}
	return (GetKind() == CPPS_MemberExpression) ? ((CCPPSyntaxMemberExpression*)this)->mpcName : NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether this is the operand of a decltype, or the right of a comma that
// is (in brackets or not): what decltype asks only the type of, so a call
// there makes no temporary.  [expr.call] 11, [dcl.type.simple] 5
//
//////////////////////////////////////////////////////////////////////////
bool CCPPSyntax::IsDecltypeOperand(void)
{
	CCPPSyntax*	pcNode;
	CCPPSyntax*	pcParent;

	pcNode = this;
	for (pcParent = mpcParent; pcParent; pcNode = pcParent, pcParent = pcParent->mpcParent)
	{
		switch (pcParent->GetKind())
		{
		case CPPS_DecltypeSpecifier:
			return ((CCPPSyntaxDecltypeSpecifier*)pcParent)->mpcOperand == pcNode;
		case CPPS_ParenthesisedExpression:
			break;
		case CPPS_BinaryExpression:
			if ((((CCPPSyntaxBinaryExpression*)pcParent)->meOperator != CT_Comma) || (((CCPPSyntaxBinaryExpression*)pcParent)->mpcRight != pcNode))
			{
				return false;
			}
			break;
		default:
			return false;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// Whether this is written in an operand that isn't evaluated, of sizeof,
// decltype, noexcept or typeid, in the function (or lambda) it is in.
//
//////////////////////////////////////////////////////////////////////////
bool CCPPSyntax::IsInUnevaluatedOperand(void)
{
	CCPPSyntax*	pcParent;

	for (pcParent = mpcParent; pcParent; pcParent = pcParent->mpcParent)
	{
		switch (pcParent->GetKind())
		{
		case CPPS_SizeofExpression:
		case CPPS_DecltypeSpecifier:
		case CPPS_NoexceptExpression:
		case CPPS_TypeidExpression:
			return true;
		case CPPS_FunctionDefinition:
		case CPPS_LambdaExpression:
			return false;
		default:
			break;
		}
	}
	return false;
}


//////////////////////////////////////////////////////////////////////////
//
// The parameter whose default argument this is written in (not in the
// body of a lambda written there, which is a function of its own), or NULL.
//
//////////////////////////////////////////////////////////////////////////
CCPPSyntaxParameter* CCPPSyntax::DefaultArgumentOf(void)
{
	CCPPSyntax*	pcNode;
	CCPPSyntax*	pcParent;

	pcNode = this;
	for (pcParent = mpcParent; pcParent; pcNode = pcParent, pcParent = pcParent->mpcParent)
	{
		switch (pcParent->GetKind())
		{
		case CPPS_Parameter:
			return (((CCPPSyntaxParameter*)pcParent)->mpcDefault == pcNode) ? (CCPPSyntaxParameter*)pcParent : NULL;
		case CPPS_FunctionDefinition:
		case CPPS_LambdaExpression:
			return NULL;
		default:
			break;
		}
	}
	return NULL;
}


//Walks a node's descendants for a name that is a template parameter.
class CCPPTemplateParameterFinder : public CCPPSyntaxChildVisitor
{
public:
	bool	mbFound;

	CCPPTemplateParameterFinder(void) { mbFound = false; }
	void	Visit(CCPPSyntax* pcChild) override
	{
		if (!mbFound)
		{
			pcChild->VisitFields(this);
		}
	}
	void	SymbolField(CCPPSymbol** ppcSymbol) override
	{
		mbFound |= *ppcSymbol && (*ppcSymbol)->IsTemplateParameter();
	}
};


//////////////////////////////////////////////////////////////////////////
//
// Whether the node names a template parameter anywhere in it: a base class
// named so is a dependent base.  [temp.dep.type]
//
//////////////////////////////////////////////////////////////////////////
bool CCPPSyntax::NamesTemplateParameter(void)
{
	CCPPTemplateParameterFinder	cFinder;

	VisitFields(&cFinder);
	return cFinder.mbFound;
}

