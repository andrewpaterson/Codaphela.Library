## [`CCalcUnaryExpression`]

An expression of an operator before one operand, as -a.  [`CCalculator::BuildExpression`] makes one for each unary
operator it folds, from the operator and the expression after it in the list.  It owns both.

Its fields are public: [`CCalculator::RecurseCleanExpression`] replaces an operand that is parentheses with what is
inside, and GerberLib's own evaluation and printing read the operand and the operator.

### [`CCalcUnaryExpression::mpcExpression`]

The operand, which this owns.

### [`CCalcUnaryExpression::mpcOp`]

The operator, which this owns.

### [`CCalcUnaryExpression::Init`]

Initialises the expression with no operand and no operator, and keeps pcError.

### [`CCalcUnaryExpression::Kill`]

Kills and frees the operand and the operator.

### [`CCalcUnaryExpression::Evaluate`]

Evaluates the operand and calls [`CCalcOperator::Evaluate`] with its value.

- Returns: the operator's result.

### [`CCalcUnaryExpression::Set`]

Gives the expression its operand and operator, which it owns from then on.

### [`CCalcUnaryExpression::IsUnaryExpression`]

Returns true.

### [`CCalcUnaryExpression::Print`]

Appends the expression to psz in parentheses, with no space after the operator: "(-3)".
