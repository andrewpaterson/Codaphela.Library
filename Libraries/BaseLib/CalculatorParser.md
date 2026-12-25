## [`CCalculatorParser`]

Parses text into a calculator's expressions and variable definitions.  It is initialised on a [`CCalculator`], whose
symbols say what the operators look like, and reads through a [`CTextParser`].  Each Parse reads one expression, or
one definition (a name, the assignment symbol and an expression), and returns it as objects made with [`NewMalloc`]
that the caller owns: it kills and frees the object ([`SafeKill`]) or gives it to the calculator
([`CCalculator::Add`]).

What it reads:

- Numbers: hexadecimal with "0x", or decimal with an optional fraction and an optional "L" or "l" after it.  A
  fraction can have no digits: "5." is 5.  There is no exponent form.  There is no hexadecimal either if an operator's
  symbol starts with an x: with "x" as multiply, as GerberLib has it, "0x2" is 0 times 2.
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

An expression can have [`CALCULATOR_MAX_OPERATORS`] operators and pairs of parentheses together: 1,024, or 64 on the
W65C816.  Each can make the tree a level deeper, and evaluating, printing and killing it a call deeper, so the limit
keeps a long text from overflowing the stack.  One more is the error "Expression has more than [1024] operators and
parentheses.".

What to watch for:

- A hexadecimal number is 64 bits and signed: "0xFFFFFFFFFFFFFFFF" is -1.  One of more than 16 digits is the error
  "Hexadecimal number has more than [16] digits.".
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

### [`CCalculatorParser::muiNumOperators`]

How many operators and pairs of parentheses the current Parse has read.  Parse sets it to 0 and CountOperator adds to
it.

### [`CCalculatorParser::Init`]

Initialises the parser for pcCalculator, taking from it whether to skip white space.

### [`CCalculatorParser::Kill`]

Sets the calculator and the text parser to NULL.  The parser holds nothing to free.

### [`CCalculatorParser::Parse`]

Reads one expression or one variable definition.  Parse(szText) makes a [`CTextParser`] over szText, parses from it
and kills it.  Parse(pcParser, bErrorOnBadExpression) reads from pcParser, in these steps:

1. It validates the calculator's symbols ([`CCalculatorSymbols::ValidateSymbols`]).
2. It tries to read a name (Identifier) and then the assignment symbol (Assignment).  With both, what follows is a
   definition's expression.  With a name and no assignment symbol it frees the name and goes back to before it.
3. It reads an expression (Expression).  If there is none it returns NULL, setting "Cannot evaluate expression" and
   the text parser's whole text if bErrorOnBadExpression is true.
4. It takes the parentheses nodes out of the tree ([`CCalculator::CleanExpression`]).
5. For a definition it makes a [`CCalcVariableDefinition`] from the name and the expression and returns that;
   otherwise it returns the expression.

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
- there are too many operators, which sets an error (CountOperator);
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

- `bOperandNext`: whether an operand is next, where a symbol that is a letter may be a name's (IsNameNotOperator).

- Returns: the operator, or NULL.

### [`CCalculatorParser::IsNameNotOperator`]

Whether an operator's symbol is to be read as a name where an operand is next: it starts with a letter or an
underscore and the operator can't go before an operand.  With `x` as multiply, the second x of `2 x x1` starts the
name x1.

### [`CCalculatorParser::Parentheses`]

Reads "(", an expression (Expression) and ")", and returns the expression in a new [`CCalcParentheses`].

"()" sets the error "Empty parentheses [()] in expression." in the calculator.  A missing ")", or nothing that
parses inside, sets no error here: it frees what it read and goes back to before the "(", and "(1 + 2" ends as
Parse's "Cannot evaluate expression".

- Returns: the parentheses, or NULL.

### [`CCalculatorParser::ReadsHexadecimal`]

Whether "0x" starts a hexadecimal number.  It doesn't if the symbol of one of the calculator's operators starts with
an "x" or an "X", as "0x2" would then have two meanings: GerberLib's multiply is "x".

### [`CCalculatorParser::Value`]

Reads a number and returns it in a new [`CCalcConstExpression`].  It tries a hexadecimal number first
(ReadsHexadecimal, [`CTextParser::GetHexadecimal`]), then a decimal one ([`CTextParser::GetNumber`]), then one that
ends in its point (NumberEndingInPoint), after which it reads past an "L" or "l" if one comes straight after the
digits.

The hexadecimal value goes into the number as a signed 64 bit integer.  More than 16 digits set the calculator's error,
and Value reads past the rest of them.

- Returns: the number's expression, or NULL if no number is next.

### [`CCalculatorParser::Identifier`]

Reads a name and returns it in a new [`CCalcVariable`] that looks itself up in the calculator's variables.  It reads
the name twice with [`CTextParser::GetIdentifier`], once for its length and once into a buffer of that size.

- Returns: the variable, or NULL if no name is next.

### [`CCalculatorParser::Assignment`]

Steps over the assignment symbol if it is next.  A longer operator that starts with the symbol isn't it: with the
default symbols the "=" of "x == 1" is part of "==".  If the calculator's symbols have no assignment it is never next.

- Returns: true if it stepped over the symbol; the position is where it was if not.

### [`CCalculatorParser::NumberEndingInPoint`]

Reads a decimal number whose point has no digits after it, as "5.", which [`CTextParser::GetNumber`] doesn't take.

- Returns: [`TRITRUE`]; [`TRIFALSE`] if there is no such number, with the position where it was.

### [`CCalculatorParser::CountOperator`]

Counts one more operator or pair of parentheses.  Past [`CALCULATOR_MAX_OPERATORS`] it sets an error in the
calculator.

- Returns: false if that was one too many.
