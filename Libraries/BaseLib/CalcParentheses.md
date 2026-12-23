## [`CCalcParentheses`]

An expression in parentheses.  [`CCalculatorParser::Parentheses`] makes one round the expression it reads between "("
and ")", so that the whole of it is one operand in the list [`CCalculator::BuildExpression`] folds.  Once the tree is
built it does nothing but pass its expression's value on, and [`CCalculator::CleanExpression`] takes every one out:
a tree that [`CCalculatorParser::Parse`] returns has none.

### [`CCalcParentheses::mpcExpression`]

The expression inside, which this owns.  It is public: [`CCalculator::StripParentheses`] takes it out before freeing
the parentheses.

### [`CCalcParentheses::Init`]

Initialises the parentheses with no expression, and keeps pcError.

### [`CCalcParentheses::Kill`]

Kills and frees the expression inside.

### [`CCalcParentheses::Evaluate`]

Returns the value of the expression inside.

### [`CCalcParentheses::SetExpression`]

Gives the parentheses the expression inside, which it owns from then on.

### [`CCalcParentheses::IsParentheses`]

Returns true.

### [`CCalcParentheses::Print`]

Appends "(", the expression inside and ")" to psz.
