#include "BaseLib/LogString.h"
#include "JavaParserLib/JavaTokenParser.h"
#include "JavaParserLib/JavaTokenDefinitions.h"
#include "TestLib/Assert.h"
#include "JavaTokenAssert.h"


//////////////////////////////////////////////////////////////////////////
//
// A failed assert of a token: what was expected, and the token as it
// prints.
//
//////////////////////////////////////////////////////////////////////////
void FailJavaToken(const char* szExpected, CJavaToken* pcToken, size iLine, char* szFile)
{
	CChars	sz;

	sz.Init();
	pcToken->Print(&sz);
	Failed(szExpected, (const char*)sz.Text(), "", iLine, szFile, false);
	sz.Kill();
	BREAK();
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CJavaToken* PrivateAssertKeyword(CJavaTokenDefinitions* pcDefinitions, CJavaToken* pcToken, EJavaTokenKeyword eKeyword, size iLine, char* szFile)
{
	CJavaTokenKeyword*			pcKeyword;
	CJavaTokenKeywordDefinition* pcDefinition;

	AssertNotNull(pcToken);
	if (pcToken)
	{
		AssertTrue(pcToken->IsKeyword());
		if (pcToken->IsKeyword())
		{
			pcKeyword = (CJavaTokenKeyword*)pcToken;
			if (!pcKeyword->Is(eKeyword))
			{
				pcDefinition = pcDefinitions->GetKeyword(eKeyword);
				FailJavaToken((const char*)pcDefinition->GetName(), pcKeyword, iLine, szFile);
			}

		}
		return pcToken->GetNext();
	}

	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CJavaToken* PrivateAssertIdentifier(CJavaTokenDefinitions* pcDefinitions, CJavaToken* pcToken, char* szIdentifier, size iLine, char* szFile)
{
	CJavaTokenIdentifier*			pcIdentifier;

	AssertNotNull(pcToken);
	if (pcToken)
	{
		AssertTrue(pcToken->IsIdentifier());
		if (pcToken->IsIdentifier())
		{
			pcIdentifier = (CJavaTokenIdentifier*)pcToken;
			if (!pcIdentifier->Is(szIdentifier))
			{
				FailJavaToken((const char*)szIdentifier, pcIdentifier, iLine, szFile);
			}
		}
		return pcToken->GetNext();
	}

	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CJavaToken* PrivateAssertSeparator(CJavaTokenDefinitions* pcDefinitions, CJavaToken* pcToken, EJavaTokenSeparator eSeparator, size iLine, char* szFile)
{
	CJavaTokenSeparator*				pcSeparator;
	CJavaTokenSeparatorDefinition*	pcDefinition;

	AssertNotNull(pcToken);
	if (pcToken)
	{
		AssertTrue(pcToken->IsSeparator());
		if (pcToken->IsSeparator())
		{
			pcSeparator = (CJavaTokenSeparator*)pcToken;
			if (!pcSeparator->Is(eSeparator))
			{
				pcDefinition = pcDefinitions->GetSeparator(eSeparator);
				FailJavaToken((const char*)pcDefinition->GetName(), pcSeparator, iLine, szFile);
			}
		}
		return pcToken->GetNext();
	}

	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CJavaToken* PrivateAssertOperator(CJavaTokenDefinitions* pcDefinitions, CJavaToken* pcToken, EJavaTokenOperator eOperator, size iLine, char* szFile)
{
	CJavaTokenOperator*				pcOperator;
	CJavaTokenOperatorDefinition*	pcDefinition;

	AssertNotNull(pcToken);
	if (pcToken)
	{
		pcOperator = (CJavaTokenOperator*)pcToken;
		AssertTrue(pcToken->IsOperator());
		if (pcToken->IsOperator())
		{
			if (!pcOperator->Is(eOperator))
			{
				pcDefinition = pcDefinitions->GetOperator(eOperator);
				FailJavaToken((const char*)pcDefinition->GetName(), pcOperator, iLine, szFile);
			}
		}
		return pcToken->GetNext();
	}

	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CJavaToken* PrivateAssertLiteral(CJavaTokenDefinitions* pcDefinitions, CJavaToken* pcToken, char* szString, size iLine, char* szFile)
{
	CJavaTokenString*	pcString;
	CJavaTokenLiteral*	pcLiteral;

	AssertNotNull(pcToken);
	if (pcToken)
	{
		AssertTrue(pcToken->IsLiteral());
		if (pcToken->IsLiteral())
		{
			pcLiteral = (CJavaTokenLiteral*)pcToken;
			AssertTrue(pcLiteral->IsString());
			if (pcLiteral->IsString())
			{
				pcString = (CJavaTokenString*)pcToken;
				if (!pcString->Is(szString))
				{
					FailJavaToken((const char*)szString, pcString, iLine, szFile);
				}
			}
		}
		return pcToken->GetNext();
	}

	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CJavaToken* PrivateAssertLiteral(CJavaTokenDefinitions* pcDefinitions, CJavaToken* pcToken, int64 lli, size iLine, char* szFile)
{
	CJavaTokenInteger*	pcInteger;
	CJavaTokenLiteral*	pcLiteral;

	AssertNotNull(pcToken);
	if (pcToken)
	{
		AssertTrue(pcToken->IsLiteral());
		if (pcToken->IsLiteral())
		{
			pcLiteral = (CJavaTokenLiteral*)pcToken;
			AssertTrue(pcLiteral->IsInteger());
			if (pcLiteral->IsInteger())
			{
				pcInteger = (CJavaTokenInteger*)pcToken;
				if (!pcInteger->Is(lli))
				{
					FailJavaToken(LongToString(lli), pcInteger, iLine, szFile);
				}
			}
		}
		return pcToken->GetNext();
	}

	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CJavaToken* PrivateAssertLiteral(CJavaTokenDefinitions* pcDefinitions, CJavaToken* pcToken, int32 i, size iLine, char* szFile)
{
	CJavaTokenInteger*	pcInteger;
	CJavaTokenLiteral*	pcLiteral;

	AssertNotNull(pcToken);
	if (pcToken)
	{
		AssertTrue(pcToken->IsLiteral());
		if (pcToken->IsLiteral())
		{
			pcLiteral = (CJavaTokenLiteral*)pcToken;
			AssertTrue(pcLiteral->IsInteger());
			if (pcLiteral->IsInteger())
			{
				pcInteger = (CJavaTokenInteger*)pcToken;
				if (!pcInteger->Is(i))
				{
					FailJavaToken(IntToString(i), pcInteger, iLine, szFile);
				}
			}
		}
		return pcToken->GetNext();
	}

	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CJavaToken* PrivateAssertLiteral(CJavaTokenDefinitions* pcDefinitions, CJavaToken* pcToken, float64 d, size iLine, char* szFile)
{
	CJavaTokenFloat*		pcFloat;
	CJavaTokenLiteral*	pcLiteral;

	AssertNotNull(pcToken);
	if (pcToken)
	{
		AssertTrue(pcToken->IsLiteral());
		if (pcToken->IsLiteral())
		{
			pcLiteral = (CJavaTokenLiteral*)pcToken;
			AssertTrue(pcLiteral->IsFloat());
			if (pcLiteral->IsFloat())
			{
				pcFloat = (CJavaTokenFloat*)pcToken;
				if (!pcFloat->Is(d))
				{
					FailJavaToken(DoubleToString(d), pcFloat, iLine, szFile);
				}
			}
		}
		return pcToken->GetNext();
	}

	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CJavaToken* PrivateAssertLiteral(CJavaTokenDefinitions* pcDefinitions, CJavaToken* pcToken, float32 f, size iLine, char* szFile)
{
	CJavaTokenFloat*		pcFloat;
	CJavaTokenLiteral*	pcLiteral;

	AssertNotNull(pcToken);
	if (pcToken)
	{
		AssertTrue(pcToken->IsLiteral());
		if (pcToken->IsLiteral())
		{
			pcLiteral = (CJavaTokenLiteral*)pcToken;
			AssertTrue(pcLiteral->IsFloat());
			if (pcLiteral->IsFloat())
			{
				pcFloat = (CJavaTokenFloat*)pcToken;
				if (!pcFloat->Is(f))
				{
					FailJavaToken(FloatToString(f), pcFloat, iLine, szFile);
				}
			}
		}
		return pcToken->GetNext();
	}

	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
// A character literal of either width, char8 or char16.
//
//////////////////////////////////////////////////////////////////////////
template<class CHARACTER>
CJavaToken* PrivateAssertCharacter(CJavaToken* pcToken, CHARACTER c, size iLine, char* szFile)
{
	CJavaTokenCharacter*	pcCharacter;
	CJavaTokenLiteral*	pcLiteral;

	AssertNotNull(pcToken);
	if (pcToken)
	{
		AssertTrue(pcToken->IsLiteral());
		if (pcToken->IsLiteral())
		{
			pcLiteral = (CJavaTokenLiteral*)pcToken;
			AssertTrue(pcLiteral->IsCharacter());
			if (pcLiteral->IsCharacter())
			{
				pcCharacter = (CJavaTokenCharacter*)pcToken;
				if (!pcCharacter->Is(c))
				{
					FailJavaToken(CharToString(c), pcCharacter, iLine, szFile);
				}
			}
		}
		return pcToken->GetNext();
	}

	return NULL;
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CJavaToken* PrivateAssertLiteral(CJavaTokenDefinitions* pcDefinitions, CJavaToken* pcToken, char8 c, size iLine, char* szFile)
{
	return PrivateAssertCharacter<char8>(pcToken, c, iLine, szFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CJavaToken* PrivateAssertLiteral(CJavaTokenDefinitions* pcDefinitions, CJavaToken* pcToken, char16 c, size iLine, char* szFile)
{
	return PrivateAssertCharacter<char16>(pcToken, c, iLine, szFile);
}


//////////////////////////////////////////////////////////////////////////
//
//
//////////////////////////////////////////////////////////////////////////
CJavaToken* PrivateAssertLiteral(CJavaTokenDefinitions* pcDefinitions, CJavaToken* pcToken, bool b, size iLine, char* szFile)
{
	CJavaTokenBoolean*	pcBoolean;
	CJavaTokenLiteral*	pcLiteral;

	AssertNotNull(pcToken);
	if (pcToken)
	{
		AssertTrue(pcToken->IsLiteral());
		if (pcToken->IsLiteral())
		{
			pcLiteral = (CJavaTokenLiteral*)pcToken;
			AssertTrue(pcLiteral->IsBoolean());
			if (pcLiteral->IsBoolean())
			{
				pcBoolean = (CJavaTokenBoolean*)pcToken;
				if (!pcBoolean->Is(b))
				{
					FailJavaToken(BoolToString(b), pcBoolean, iLine, szFile);
				}
			}
		}
		return pcToken->GetNext();
	}

	return NULL;
}

