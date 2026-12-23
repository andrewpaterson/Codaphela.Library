## [`CCalculatorParser`]

Parses text into a calculator's expressions and variable definitions.  It is initialised on a [`CCalculator`], whose
symbols say what the operators look like, and reads through a [`CTextParser`].  Each Parse reads one expression, or
one definition (a name, the assignment symbol and an expression), and returns it as objects made with [`NewMalloc`]
that the caller owns: it kills and frees the object ([`SafeKill`]) or gives it to the calculator
([`CCalculator::Add`]).

What it reads:

- Numbers: hexadecimal with "0x", or decimal with an optional fraction and an optional "L" or "l" after it.  There is
  no exponent form.
- Names: whatever the text parser takes as an identifier.  A caller can give the text parser an identifier parser of
  its own first, as GerberLib and a test do for names like "$1".
- Operators: the symbols of the calculator's [`CCalculatorSymbols`].
- Parentheses round an expression.

It doesn't decide how operators group.  Expression reads operators and operands into a flat list in the order of the
text and gives it to [`CCalculator::BuildExpression`], which folds it into a tree by precedence.

Parse(szText) parses a string.  Parse(pcParser) reads from the caller's text parser where it stands and leaves it
just after what was read, so the caller can read what separates one expression from the next and call again: a test
reads statements separated by ";" this way, and GerberLib an aperture macro's parameters.

Either way, text after the expression is left unread and is not an error: "1 + 2 )" parses as "(1 + 2)".

An error is set in the calculator ([`CCalculator::SetError`]) and Parse returns NULL.  While the calculator has an
error every Parse returns NULL, so [`CCalculator::ClearError`] comes before the next one.

What goes wrong:

- A name followed by "==" doesn't parse with the default symbols.  Parse takes the first "=" as the assignment
  symbol and then can't read an expression from "= 1": "x == 1" is "Cannot evaluate expression", though "1 == x"
  parses.  This is a bug.
- A name that is the whole text doesn't parse: "x" and "x " are "Cannot evaluate expression", though "x;", "(x)"
  and "1 + x" parse.  After a name at the start Parse looks for the assignment symbol, the text parser reports the
  end of the text as an error ([`CTextParser::GetExactCharacterSequence`]), and Parse treats it as one.  This is a
  bug.
- A hexadecimal number keeps only its low 32 bits, as a signed number: "0xFFFFFFFF" is -1 and "0x100000001" is 1.
- With white space not skipped, an expression ends at the first space: "1 + 2" parses as "1".

### [`CCalculatorParser::mpcCalculator`]

The calculator parsed for: its symbols, its variables and its error text.  Init sets it and Kill sets it to NULL.

### [`CCalculatorParser::mpcParser`]

The text parser being read from.  Parse sets it; Parse(szText) sets it back to NULL when it has finished, and
Parse(pcParser) leaves it pointing at the caller's.

### [`CCalculatorParser::mbSkipWhitespace`]

Whether white space is skipped before each operator, number, name and parenthesis.  Init copies it from the
calculator ([`CCalculator::IsSkipWhitespace`]).  A definition and each binary expression print spaces round their
operator when it is set.

### [`CCalculatorParser::Init`]

Initialises the parser for pcCalculator, taking from it whether to skip white space.

### [`CCalculatorParser::Kill`]

Sets the calculator and the text parser to NULL.  The parser holds nothing to free.

### [`CCalculatorParser::Parse`]

Reads one expression or one variable definition.  Parse(szText) makes a [`CTextParser`] over szText, parses from it
and kills it.  Parse(pcParser, bErrorOnBadExpression) reads from pcParser, in these steps:

1. It validates the calculator's symbols ([`CCalculatorSymbols::ValidateSymbols`]).
2. It tries to read a name (Identifier) and then the assignment symbol.  With both, what follows is a definition's
   expression.  With a name and no assignment symbol it frees the name and goes back to before it.  If looking for the
   symbol is an error, which the end of the text is, it sets "Cannot evaluate expression" and returns NULL.
3. It reads an expression (Expression).  If there is none it returns NULL, setting "Cannot evaluate expression" and
   the text parser's whole text if bErrorOnBadExpression is true.
4. It takes the parentheses nodes out of the tree ([`CCalculator::CleanExpression`]).
5. For a definition it makes a [`CCalcVariableDefinition`] from the name and the expression and returns that;
   otherwise it returns the expression.

The class's section lists what this gets wrong.

- `bErrorOnBadExpression`: false when finding no expression isn't an error to the caller, as at the end of a list
  of them; errors found inside an expression are set either way, so the caller checks [`CCalculator::HasError`].
- Returns: a [`CCalcExpression`] or a [`CCalcVariableDefinition`], which [`CCalcObject::IsExpression`] and
  [`CCalcObject::IsVariableDefinition`] tell apart; NULL if nothing was read or an error was set.

### [`CCalculatorParser::Expression`]

Reads a run of operators and operands and has it built into one expression.  It repeats: read every operator that
comes next (Operator), then one operand (Operand), adding each to a [`CCalcObjectArray`].  When no operand follows,
the run has ended, and it gives the list to [`CCalculator::BuildExpression`] and returns the tree.

It returns NULL and frees everything it read when:

- no operand was read at all, which sets no error ("" and "-");
- the calculator has an error after an operand is read, as empty parentheses or a failed expression inside
  parentheses set;
- the build fails, which sets an error, as for "1 +".

Parse and Parentheses call it, so it calls itself through Operand for each pair of parentheses.

- Returns: the expression's tree, or NULL.

### [`CCalculatorParser::Operand`]

Reads one operand: an expression in parentheses (Parentheses), else a number (Value), else a name (Identifier).

- Returns: the operand, or NULL if none of the three is next.

### [`CCalculatorParser::Operator`]

Reads one operator.  It tries the symbol of each operator in use, from [`CO_Increment`] to
[`CO_NumExplicitOperators`] in the enum's order, and for the first that matches the text it returns a new
[`CCalcOperator`] set to that operator.  The signs and the assignment come after those in the enum and are never
read here.  If none matches, or the text has ended, it goes back to where it started.

- Returns: the operator, or NULL.

### [`CCalculatorParser::Parentheses`]

Reads "(", an expression (Expression) and ")", and returns the expression in a new [`CCalcParentheses`].

"()" sets the error "Empty parentheses [()] in expression." in the calculator.  A missing ")", or nothing that
parses inside, sets no error here: it frees what it read and goes back to before the "(", and "(1 + 2" ends as
Parse's "Cannot evaluate expression".

- Returns: the parentheses, or NULL.

### [`CCalculatorParser::Value`]

Reads a number and returns it in a new [`CCalcConstExpression`].  It tries a hexadecimal number first
([`CTextParser::GetHexadecimal`]), then a decimal one ([`CTextParser::GetNumber`]), after which it reads past an "L"
or "l" if one comes straight after the digits.

The hexadecimal value is cast to a signed 32 bit integer on its way into the number, so its higher bits are lost; a
comment in the code says it should take 64.

- Returns: the number's expression, or NULL if no number is next.

### [`CCalculatorParser::Identifier`]

Reads a name and returns it in a new [`CCalcVariable`] that looks itself up in the calculator's variables.  It reads
the name twice with [`CTextParser::GetIdentifier`], once for its length and once into a buffer of that size.

- Returns: the variable, or NULL if no name is next.
