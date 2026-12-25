## [`CCalcOperator`]

An operator in an expression, which works out a result from its operands.  [`CCalculatorParser::Operator`] makes one
for each operator it reads, and [`CCalculator::BuildExpression`] moves it into the [`CCalcUnaryExpression`] or
[`CCalcBinaryExpression`] built round it, which owns it from then on and calls its Evaluate.

It holds only which operator it is, an [`ECalcOperator`].  The symbol it prints and the precedence it is folded by are
looked up in the calculator's [`CCalculatorSymbols`], so one tree can't mix two syntaxes.

[`ECalcOperator`] is declared here.  Its values are in three groups, and their order is the order the parser tries
them in:

- [`CO_Invalid`], 0, an operator not set;
- the operators the parser reads, from [`CO_Increment`] to [`CO_BitwiseNot`], which [`CO_NumExplicitOperators`]
  also names;
- [`CO_UnaryAdd`] and [`CO_UnarySubtract`], the signs, which the parser reads as add and subtract and
  [`CCalculator::ConvertToUnaryOperators`] changes, and [`CO_Assignment`], the last value, which
  [`CCalculatorParser::Parse`] looks for itself and which never becomes a CCalcOperator.

GerberLib evaluates its trees itself but calls Evaluate here for each operation, and reads meOp to print an operator
in its own syntax.

### [`CCalcOperator::meOp`]

Which operator this is.  Init sets it to [`CO_Invalid`]; Set and SetOperator set it.

### [`CCalcOperator::mpcSymbols`]

The calculator's symbols, which Print looks the operator's symbol up in.  Init sets it to NULL and Set sets it.

### [`CCalcOperator::Init`]

Initialises the operator as [`CO_Invalid`] with no symbols, and keeps pcError.  Set makes it an operator.

### [`CCalcOperator::Kill`]

Sets the operator to [`CO_Invalid`].  It holds nothing to free.

### [`CCalcOperator::Set`]

Sets which operator this is and the symbols it is printed from.

### [`CCalcOperator::Evaluate(CNumber*, CNumber*, CNumber*)`]

Works out a binary operator's result into pcAnswer:

- The comparisons (equal, not equal, less, greater, and the two with or equal) set the answer to 1 or 0.
- Add, subtract, multiply and divide, and the logical and and or, copy the left number into the answer and call
  [`CNumber`]'s function of that name on it with the right number.  Dividing by zero gives an answer flagged
  division by zero; it sets no error in the calculator.
- Modulus does the same with [`CNumber::Modulus`], so the answer has the left number's sign: "-7 % 3" is -1.
- The bitwise and, or and exclusive or turn both numbers into signed 64 bit integers ([`CNumber::LongValue`], which
  drops the fraction and stops at the largest and the smallest), apply C++'s operator, and make the answer from the
  result: "7.9 & 3.9" is 3.
- The shifts turn the left number into a signed 64 bit integer the same way, and the right one into a 32 bit integer
  ([`CNumber::IntValue`]).  They call ShiftLeft, a right shift as a left one of less than 0: "6.5 >> 2" is 1 and "1 <<
  40" is 1099511627776.

Any other operator is an error given to [`gcUserError`], not to the calculator ("Unknown binary operator"), and
pcAnswer is left as it was, which in [`CCalcBinaryExpression::Evaluate`] is a number never initialised.
[`CCalculator::BuildExpression`] only puts an operator in a binary expression if IsBinary says it is one, so the
parser's trees don't reach this.

- `pcAnswer`: the result; it needn't be initialised.
- `pcNumberLeft`: the left operand's value.
- `pcNumberRight`: the right operand's value.

### [`CCalcOperator::Evaluate(CNumber*, CNumber*)`]

Works out a unary operator's result into pcAnswer.  It copies the number into the answer first.  Increment and
decrement then add or take one, the logical not calls [`CNumber::LogicalNot`], the unary minus negates, and the unary
plus does nothing more.  The bitwise not makes the answer from the complement of the number's signed 64 bit
integer ([`CNumber::LongValue`], which drops the fraction).

Increment and decrement change only the answer: nothing is assigned to a variable, so "++x" is one more than x each
time it is evaluated.

Any other operator is an error given to [`gcUserError`], not to the calculator ("Unknown unary operator"), and the
answer is the copy of the number.

- `pcAnswer`: the result; it needn't be initialised.
- `pcNumber`: the operand's value.

### [`CCalcOperator::ShiftLeft`]

Returns iNumber moved iBits bits to the left, or to the right if iBits is less than 0, for every iBits: C++ leaves a
shift of 64 or more, or of less than 0, to the processor.  The bits that go past the top are lost, so "1 << 63" is the
smallest number.  A right shift copies the sign in, which rounds down: "-5 >> 1" is -3.  64 bits or more move every
bit out: 0, or -1 for a number less than 0 moved right.

### [`CCalcOperator::IsExpression`]

Returns false.

### [`CCalcOperator::IsOperator`]

Returns true.

### [`CCalcOperator::IsVariableDefinition`]

Returns false.

### [`CCalcOperator::IsUnary`]

Whether the operator takes one operand, the expression after it: increment, decrement, the logical and bitwise
nots, and the unary plus and minus.

### [`CCalcOperator::IsBinary`]

Whether the operator takes an operand on each side: the comparisons, the logical and and or, add, subtract, multiply,
divide, modulus, the shifts and the bitwise and, or and exclusive or.  Power is in neither list, which is why
[`CCalculator::BuildExpression`] can't build an expression with it.

### [`CCalcOperator::GetOperator`]

Returns which operator this is.

### [`CCalcOperator::SetOperator`]

Changes which operator this is, leaving the symbols.  [`CCalculator::ConvertToUnaryOperators`] changes an add or
subtract into a sign with it.

### [`CCalcOperator::Print`]

Appends the operator's symbol to psz, from the symbols Set gave it, or "INVALID_OPERATOR" for [`CO_Invalid`].  It
reads the symbols either way, so it can't be called between Init and Set.
