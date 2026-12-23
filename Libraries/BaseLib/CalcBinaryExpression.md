## [`CCalcBinaryExpression`]

An expression of an operator between two operands, as a + b.  [`CCalculator::BuildExpression`] makes one for each
binary operator it folds, from the operator and the expressions on either side of it in the list.  It owns all three.

Its fields are public: [`CCalculator::RecurseCleanExpression`] replaces an operand that is parentheses with what is
inside, and GerberLib's own evaluation and printing read the operands and the operator.

### [`CCalcBinaryExpression::mpcLeft`]

The left operand, which this owns.

### [`CCalcBinaryExpression::mpcOp`]

The operator, which this owns.

### [`CCalcBinaryExpression::mpcRight`]

The right operand, which this owns.

### [`CCalcBinaryExpression::mbPrintSpace`]

Whether Print puts a space on each side of the operator.  Set sets it, from whether the calculator's parser skips
white space; Init sets it to false.

### [`CCalcBinaryExpression::Init`]

Initialises the expression with no operands, no operator and mbPrintSpace false, and keeps pcError.

### [`CCalcBinaryExpression::Kill`]

Kills and frees the two operands and the operator.

### [`CCalcBinaryExpression::Evaluate`]

Evaluates the left operand, then the right, then calls [`CCalcOperator::Evaluate`] with the two values.  Both sides
are always evaluated, for the logical and and or too: "0 && x" with no x sets the error that x isn't assigned, and
returns 0.

- Returns: the operator's result.

### [`CCalcBinaryExpression::Set`]

Gives the expression its operands and operator, which it owns from then on, and sets how it prints.

- `bPrintSpace`: true for Print to put a space on each side of the operator.

### [`CCalcBinaryExpression::IsBinaryExpression`]

Returns true.

### [`CCalcBinaryExpression::Print`]

Appends the expression to psz in parentheses: "(", the left operand, the operator with a space on each side if
mbPrintSpace is set, the right operand and ")".  The parentheses are always printed, so the text shows how the tree
groups: "5 * (3 + 4) / 3" prints as "(5 * ((3 + 4) / 3))".
