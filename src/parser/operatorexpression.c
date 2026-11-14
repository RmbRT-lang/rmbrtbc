#include "operatorexpression.h"
#include "castexpression.h"

#include "../assert.h"
#include "../malloc.h"

void rlc_parsed_operator_expression_create(
	struct RlcParsedOperatorExpression * this,
	struct RlcToken first,
	struct RlcToken last)
{
	RLC_DASSERT(this != NULL);

	rlc_parsed_expression_create(
		RLC_BASE_CAST(this,RlcParsedExpression),
		kRlcParsedOperatorExpression,
		first,
		last);

	this->fExpressions = NULL;
	this->fExpressionCount = 0;
}

void rlc_parsed_operator_expression_destroy(
	struct RlcParsedOperatorExpression * this)
{
	RLC_DASSERT(this != NULL);

	rlc_parsed_expression_destroy_base(
		RLC_BASE_CAST(this,RlcParsedExpression));

	for(size_t i = 0; i < this->fExpressionCount; i++)
	{
		rlc_parsed_expression_destroy_virtual(this->fExpressions[i]);
		rlc_free((void**)&this->fExpressions[i]);
	}

	if(this->fExpressions)
	{
		rlc_free((void**)&this->fExpressions);
	}
	this->fExpressionCount = 0;
}

enum OperatorType { kUnary, kBinary, kNary = kBinary };

static struct {
	enum RlcTokenType fTok;
	enum RlcOperator fOp;
}
// prefix operators.
const k_unary[] = {
	{ kRlcTokMinus, kNeg },
	{ kRlcTokPlus, kPos },
	{ kRlcTokBswap, kBswap },
	{ kRlcTokPopcnt, kPopcnt },
	{ kRlcTokFirst0Bit, kFirst0Bit },
	{ kRlcTokFirst0Pos, kFirst0Pos },
	{ kRlcTokFirst1Bit, kFirst1Bit },
	{ kRlcTokFirst1Pos, kFirst1Pos },
	{ kRlcTokLast0Bit, kLast0Bit },
	{ kRlcTokLast0Pos, kLast0Pos },
	{ kRlcTokLast1Bit, kLast1Bit },
	{ kRlcTokLast1Pos, kLast1Pos },
	{ kRlcTokMask, kMask },
	{ kRlcTokTilde, kBitNot },
	{ kRlcTokExclamationMark, kLogNot },
	{ kRlcTokAnd, kAddress },
	{ kRlcTokDoubleAnd, kMove },
	{ kRlcTokAsterisk, kDereference },
	{ kRlcTokDoublePlus, kPreIncrement },
	{ kRlcTokDoubleMinus, kPreDecrement },
	{ kRlcTokDoubleDotExclamationMark, kExpectDynamic },
	{ kRlcTokDoubleDotQuestionMark, kMaybeDynamic },
	{ kRlcTokCircumflex, kFork },
	{ kRlcTokAt, kAsync },
	{ kRlcTokDoubleAt, kFullAsync },
	{ kRlcTokLessMinus, kAwait },
	{ kRlcTokDoubleHash, kCount },
	{ kRlcTokTripleAnd, kRealAddr },
	{ kRlcTokPipe, kStructure },
	{ kRlcTokDoubleGreater, kAutoDynCast },
	{ kRlcTokGreater, kAutoCast },
	{ kRlcTokPrefetchCode, kPrefetchCode },
	{ kRlcTokPrefetch, kPrefetch },
	{ kRlcTokPrefetchRead, kPrefetchRead },
	{ kRlcTokPrefetchWrite, kPrefetchWrite },
	{ kRlcTokCodeChanged, kCodeChanged }
},
// postfix operators.
k_unary_postfix[] = {
	{ kRlcTokDoublePlus, kPostIncrement },
	{ kRlcTokDoubleMinus, kPostDecrement },
	{ kRlcTokTripleDot, kVariadicExpand },
	{ kRlcTokExclamationMark, kValueOf }
},
// binary operators.
k_binary[] = {
	// bind operators.
	{ kRlcTokDotAsterisk, kBindReference },
	{ kRlcTokMinusGreaterAsterisk, kBindPointer },

	// multiplicative operators.
	{ kRlcTokPercent, kMod },
	{ kRlcTokForwardSlash, kDiv },
	{ kRlcTokAsterisk, kMul },

	// bit shift operators.
	{ kRlcTokDoubleLess, kShiftLeft },
	{ kRlcTokDoubleGreater, kShiftRight },
	{ kRlcTokTripleLess, kRotateLeft },
	{ kRlcTokTripleGreater, kRotateRight },

	// additive operators.
	{ kRlcTokMinus, kSub },
	{ kRlcTokPlus, kAdd },

	// bit arithmetic operators.
	{ kRlcTokAnd, kBitAnd },
	{ kRlcTokCircumflex, kBitXor },
	{ kRlcTokPipe, kBitOr },

	// numeric comparisons.
	{ kRlcTokLess, kLess },
	{ kRlcTokLessEqual, kLessEquals },
	{ kRlcTokGreater, kGreater },
	{ kRlcTokGreaterEqual, kGreaterEquals },
	{ kRlcTokDoubleEqual, kEquals },
	{ kRlcTokExclamationMarkEqual, kNotEquals },
	{ kRlcTokLessGreater, kCompare },

	// boolean arithmetic.
	{ kRlcTokDoubleAnd, kLogAnd },
	{ kRlcTokDoublePipe, kLogOr },

	// stream feed operator.
	{ kRlcTokLessMinus, kStreamFeed },

	// assignments.
	{ kRlcTokColonEqual, kAssign },
	{ kRlcTokColonEqualColon, kSwap },
	{ kRlcTokPlusEqual, kAddAssign },
	{ kRlcTokMinusEqual, kSubAssign },
	{ kRlcTokAsteriskEqual, kMulAssign },
	{ kRlcTokForwardSlashEqual, kDivAssign },
	{ kRlcTokPercentEqual, kModAssign },
	{ kRlcTokAndEqual, kBitAndAssign },
	{ kRlcTokPipeEqual, kBitOrAssign },
	{ kRlcTokCircumflexEqual, kBitXorAssign },
	{ kRlcTokDoubleLessEqual, kShiftLeftAssign },
	{ kRlcTokDoubleGreaterEqual, kShiftRightAssign }
};

static struct { size_t count; int left_assoc; } const k_binary_groups[] = {
	{2,  1},   // .* ->*
	{3,  1},   // % / *
	{4,  1},   // << >> <<< >>>
	{2,  1},   // + -
	{1,  1},   // &
	{1,  1},   // ^
	{1,  1},   // |
	{7,  1},   // < <= > >= == != <>
	{1,  1},   // &&
	{1,  1},   // ||
	{0,  1},   // ?:
	{1,  1},   // <-
	{12, 0},   // :=
};

int rlc_operator_parse_unary_prefix(
	enum RlcOperator * op,
	struct RlcParser * parser)
{
	for(unsigned i = 0; i < _countof(k_unary); i++)
		if(rlc_parser_consume(parser, NULL, k_unary[i].fTok))
		{
			*op = k_unary[i].fOp;
			return 1;
		}
	return 0;
}
int rlc_operator_parse_unary_postfix(
	enum RlcOperator * op,
	struct RlcParser * parser)
{
	for(unsigned i = 0; i < _countof(k_unary_postfix); i++)
		if(rlc_parser_consume(parser, NULL, k_unary_postfix[i].fTok))
		{
			*op = k_unary_postfix[i].fOp;
			return 1;
		}
	return 0;
}
int rlc_operator_parse_binary(
	enum RlcOperator * op,
	struct RlcParser * parser)
{
	// Forbid custom assignment operator.
	if(rlc_parser_is_current(parser, kRlcTokColonEqual))
		return 0;

	for(unsigned i = 0; i < _countof(k_binary); i++)
		if(rlc_parser_consume(parser, NULL, k_binary[i].fTok))
		{
			*op = k_binary[i].fOp;
			return 1;
		}
	return 0;
}

struct RlcParsedOperatorExpression * make_operator_expression(
	enum RlcOperator type,
	struct RlcToken first,
	struct RlcToken last)
{
	struct RlcParsedOperatorExpression * out = NULL;
	rlc_malloc(
		(void**)&out,
		sizeof(struct RlcParsedOperatorExpression));
	rlc_parsed_operator_expression_create(out, first, last);
	out->fOperator = type;

	return out;
}

static struct RlcParsedOperatorExpression * make_binary_expression(
	enum RlcOperator type,
	struct RlcParsedExpression * lhs,
	struct RlcParsedExpression * rhs)
{
	if(!lhs)
	{
		if(rhs)
		{
			rlc_parsed_expression_destroy_virtual(rhs);
			rlc_free((void**)&rhs);
		}

		return NULL;
	}
	else if(!rhs)
	{
		if(lhs)
		{
			rlc_parsed_expression_destroy_virtual(lhs);
			rlc_free((void**)&lhs);
		}

		return NULL;
	}

	struct RlcParsedOperatorExpression * out = make_operator_expression(
		type,
		lhs->fStart,
		rhs->fEnd);
	rlc_parsed_operator_expression_add(out, lhs);
	rlc_parsed_operator_expression_add(out, rhs);

	return out;
}

static struct RlcParsedOperatorExpression * make_unary_expression(
	enum RlcOperator type,
	struct RlcParsedExpression * operand,
	struct RlcToken first,
	struct RlcToken last)
{
	if(!operand)
		return NULL;

	struct RlcParsedOperatorExpression * out =
		make_operator_expression(type, first, last);
	rlc_parsed_operator_expression_add(out, operand);

	return out;
}

static _Nodiscard struct RlcParsedExpression * parse_postfix(
	struct RlcParser * parser)
{
	struct RlcParsedExpression * out = NULL;

	// get elementary expression.
	out = rlc_parsed_expression_parse(
		parser,
		RLC_ALL_FLAGS(RlcParsedExpressionType)
		&~RLC_FLAG(kRlcParsedOperatorExpression));

	// without an elementary expression, fail.
	if(!out)
		return NULL;

	// get all postfix operators, if any.
	for(int postfix = 1; postfix--;)
	{
		{
			int found = 0;
			struct RlcToken token;
			for(size_t i = _countof(k_unary_postfix); i--;)
				if(rlc_parser_consume(
					parser,
					&token,
					k_unary_postfix[i].fTok))
				{
					struct RlcParsedOperatorExpression * temp =
						make_unary_expression(
							k_unary_postfix[i].fOp,
							out,
							out->fStart,
							token);
					out = RLC_BASE_CAST(
						temp,
						RlcParsedExpression);

					found = 1;
					break;
				}
			if(found)
			{
				++postfix;
				continue;
			}
		}

		int isVisit = 0;
		int visitType = 0; // 0: normal, 1: reflect, 2: unbox enum

		// Subscript operator?
		if(rlc_parser_consume(
			parser,
			NULL,
			kRlcTokBracketOpen))
		{
			struct RlcToken end;
			if(rlc_parser_consume(parser, &end, kRlcTokBracketClose))
			{
				struct RlcParsedOperatorExpression * e = make_unary_expression(
					kUnsizedSlice,
					out,
					out->fStart,
					end);
				out = RLC_BASE_CAST(e, RlcParsedExpression);
				++postfix;
				continue;
			}

			if(rlc_parser_is_ahead(parser, kRlcTokBracketClose)
			&& rlc_parser_consume(parser, NULL, kRlcTokHash))
			{
				rlc_parser_expect(parser, &end, 1, kRlcTokBracketClose);
				struct RlcParsedOperatorExpression * e = make_unary_expression(
					kSizedSlice,
					out,
					out->fStart,
					end);
				out = RLC_BASE_CAST(e, RlcParsedExpression);
				++postfix;
				continue;
			}

			// Table for slice operators.
			static struct {
				enum RlcTokenType token;
				enum RlcOperator op;
			} const k_slice_follows[] = {
				// FROM ..
				{kRlcTokFor, kSliceFromFor},
				{kRlcTokUntil, kSliceFromUntil},
				{kRlcTokTo, kSliceFromTo},
				// AFTER ..
				{kRlcTokFor, kSliceAfterFor},
				{kRlcTokUntil, kSliceAfterUntil},
				{kRlcTokTo, kSliceAfterTo},
				// UNTIL ..
				// FOR ..
				// TO ..
			};
			static struct {
				enum RlcTokenType token;
				unsigned index;
				enum RlcOperator op;
			} const k_slice_starts[] = {
				{kRlcTokFrom, 0, kSliceFrom},
				{kRlcTokAfter, 3, kSliceAfter},
				{kRlcTokUntil, 6, kSliceUntil},
				{kRlcTokFor, 6, kSliceFor},
				{kRlcTokTo, 6, kSliceTo},
			};

			for(unsigned first = 0; first < _countof(k_slice_starts); first++)
			if(rlc_parser_consume(parser, NULL, k_slice_starts[first].token))
			{
				struct RlcParsedExpression * efirst =
					rlc_parsed_expression_parse(parser,
						RLC_ALL_FLAGS(RlcParsedExpressionType));
				if(!efirst) rlc_parser_fail(parser, "expected expression");

				int second_end = (first != _countof(k_slice_starts)-1)
					? k_slice_starts[first+1].index
					: _countof(k_slice_follows);

				struct RlcParsedOperatorExpression * slice =
					make_binary_expression(k_slice_starts[first].op, out, efirst);
				out = RLC_BASE_CAST(slice, RlcParsedExpression);

				for(int second = k_slice_starts[first].index;
					second < second_end;
					second++)
					if(rlc_parser_consume(
						parser,
						NULL,
						k_slice_follows[second].token))
					{
						struct RlcParsedExpression * esecond =
							rlc_parsed_expression_parse(parser,
								RLC_ALL_FLAGS(RlcParsedExpressionType));
						if(!esecond) rlc_parser_fail(parser, "expected expression");

						slice->fOperator = k_slice_follows[second].op;
						rlc_parsed_operator_expression_add(slice, esecond);

						goto had_a_slice;
					}

				goto had_a_slice;
			}
			if(0)
			{
had_a_slice:
				rlc_parser_expect(parser, &end, 1, kRlcTokBracketClose);
				out->fEnd = end;
				++postfix;
				continue;
			}

			struct RlcParsedOperatorExpression * index_tuple = NULL;
			struct RlcParsedExpression * index_sub = NULL;
			do {
				if(index_sub
				&& !index_tuple)
					index_tuple = make_unary_expression(kTuple, index_sub,
						index_sub->fStart, index_sub->fEnd);

				if(!(index_sub = rlc_parsed_expression_parse(
						parser,
						RLC_ALL_FLAGS(RlcParsedExpressionType))))
					rlc_parser_fail(parser, "expected expression");

				if(index_tuple)
					rlc_parsed_operator_expression_add(index_tuple, index_sub);
			} while(rlc_parser_consume(parser, NULL, kRlcTokComma));

			if(index_tuple)
				index_sub = RLC_BASE_CAST(index_tuple, RlcParsedExpression);

			struct RlcParsedOperatorExpression * binary =
				make_binary_expression(
					kSubscript,
					out,
					index_sub);
			RLC_DASSERT(binary != NULL);

			out = RLC_BASE_CAST(binary, RlcParsedExpression);

			rlc_parser_expect(
				parser,
				&out->fEnd,
				1,
				kRlcTokBracketClose);

			++postfix;
			continue;
		}
		// function call operator?
		else if((
			(isVisit = rlc_parser_consume(
				parser,
				NULL,
				kRlcTokVisit))
			&& ((visitType = (rlc_parser_consume(
					parser,
					NULL,
					kRlcTokAsterisk) ? 1
				: rlc_parser_consume(parser, NULL, kRlcTokDoubleGreater) ? 2 : 0)),
				rlc_parser_expect(
					parser, NULL, 1, kRlcTokParentheseOpen),
				1))
		|| rlc_parser_consume(
			parser,
			NULL,
			kRlcTokParentheseOpen))
		{
			struct RlcParsedOperatorExpression * temp =
				make_unary_expression(
					!isVisit ? kCall :
					visitType == 0 ? kVisit :
					visitType == 1 ? kVisitReflect : kVisitUnbox,
					out,
					out->fStart,
					out->fStart);

			out = RLC_BASE_CAST(temp, RlcParsedExpression);

			int arguments = 0;
			while((isVisit && !arguments) || !rlc_parser_consume(
				parser,
				&out->fEnd,
				kRlcTokParentheseClose))
			{
				// parse comma, if necessary.
				if(arguments++)
					rlc_parser_expect(
						parser,
						NULL,
						1,
						kRlcTokComma);

				// parse the argument.
				struct RlcParsedExpression * arg = rlc_parsed_expression_parse(
					parser,
					RLC_ALL_FLAGS(RlcParsedExpressionType));

				if(!arg)
					rlc_parser_fail(parser, "expected argument");

				rlc_parsed_operator_expression_add(
					RLC_DERIVE_CAST(
						out,
						RlcParsedExpression,
						struct RlcParsedOperatorExpression),
					arg);
			}

			++postfix;
			continue;
		}
		// virtual constructor?
		else if(rlc_parser_is_ahead(parser, kRlcTokVirtual))
		{
			int is_pointer = kRlcTokMinusGreater == rlc_parser_expect(parser, NULL, 2, kRlcTokDot, kRlcTokMinusGreater);
			rlc_parser_skip(parser);
			rlc_parser_expect(parser, NULL, 1, kRlcTokBraceOpen);
			struct RlcParsedExpression * ctorArg =
				rlc_parsed_expression_parse(
					parser,
					RLC_ALL_FLAGS(RlcParsedExpressionType));
			struct RlcParsedOperatorExpression * ctorExpr;
			if(ctorArg)
				ctorExpr = make_binary_expression(is_pointer ? kVirtualCtorPtr : kVirtualCtor, out, ctorArg);
			else
				ctorExpr = make_unary_expression(is_pointer ? kVirtualCtorPtr : kVirtualCtor, out, out->fStart, out->fEnd);

			out = RLC_BASE_CAST(ctorExpr, RlcParsedExpression);
			rlc_parser_expect(parser, &out->fEnd, 1, kRlcTokBraceClose);
		}
		// member access operator?
		else
		{
			static struct {
				enum RlcTokenType fToken;
				enum RlcOperator fOperator;
				enum RlcOperator fCtorOperator;
				enum RlcOperator fTupleOperator;
				enum RlcOperator fDtorOperator;
			} const k_ops[] = {
				{ kRlcTokDot, kMemberReference, kCtor, kTupleMember, kDtor },
				{ kRlcTokMinusGreater, kMemberPointer, kCtorPtr, kTupleMemberPtr, kDtorPtr }
			};

			RLC_ASSERT(out);
			for(size_t i = _countof(k_ops); i--;)
			{
				if(rlc_parser_consume(
					parser,
					NULL,
					k_ops[i].fToken))
				{
					struct RlcToken dtor_token;
					struct RlcParsedOperatorExpression * temp = NULL;
					if(rlc_parser_consume(parser, NULL, kRlcTokBraceOpen))
					{
						struct RlcToken end;
						temp = make_unary_expression(
								k_ops[i].fCtorOperator,
								out,
								out->fStart,
								out->fEnd);

						if(!rlc_parser_consume(parser, &end, kRlcTokBraceClose))
						{
							do
							{
								struct RlcParsedExpression * exp =
									rlc_parsed_expression_parse(
										parser,
										RLC_ALL_FLAGS(RlcParsedExpressionType));
								if(!exp)
									rlc_parser_fail(parser, "expected expression");
								rlc_parsed_operator_expression_add(temp, exp);
							} while(rlc_parser_consume(parser, NULL, kRlcTokComma));
							rlc_parser_expect(parser, &end, 1, kRlcTokBraceClose);
						}
						RLC_BASE_CAST(temp, RlcParsedExpression)->fEnd = end;
					} else if(rlc_parser_consume(parser, NULL, kRlcTokParentheseOpen))
					{
						struct RlcToken end;
						temp = make_unary_expression(
							k_ops[i].fTupleOperator,
							out,
							out->fStart,
							out->fEnd);

						struct RlcParsedExpression * exp =
							rlc_parsed_expression_parse(
								parser,
								RLC_ALL_FLAGS(RlcParsedExpressionType));
						if(!exp)
							rlc_parser_fail(parser, "expected expression");
						rlc_parsed_operator_expression_add(temp, exp);
						rlc_parser_expect(parser, &end, 1, kRlcTokParentheseClose);
						RLC_BASE_CAST(temp, RlcParsedExpression)->fEnd = end;
					} else if(rlc_parser_consume(parser, &dtor_token, kRlcTokTilde))
					{
						temp = make_unary_expression(
							k_ops[i].fDtorOperator,
							out,
							out->fStart,
							dtor_token);
					} else
					{
						temp = make_binary_expression(
							k_ops[i].fOperator,
							out,
							rlc_parsed_expression_parse(
								parser,
								RLC_FLAG(kRlcParsedSymbolChildExpression)));
					}

					if(!(out = RLC_BASE_CAST(temp, RlcParsedExpression)))
					{
						rlc_parser_fail(parser, "expected symbol child expression");
					}

					++postfix;
					break;
				}
			}
		}
	}

	return out;
}

static struct RlcParsedExpression * parse_prefix(
	struct RlcParser * parser)
{
	RLC_DASSERT(parser != NULL);

	struct RlcToken start;
	for(size_t i = _countof(k_unary); i--;)
	{
		if(rlc_parser_consume(
			parser,
			&start,
			k_unary[i].fTok))
		{
			int isAsync;
			switch(k_unary[i].fOp)
			{
			case kAsync:
			case kFullAsync:
			case kFork:
				isAsync = 1;
				break;
			default:
				isAsync = 0;
			}

			struct RlcParserTracer trace;
			if(isAsync)
				rlc_parser_trace(parser, "asynchronous call", &trace);

			struct RlcParsedExpression * operand = parse_prefix(parser);
			if(!operand)
				rlc_parser_fail(parser, "expected expression after unary operator");

			if(isAsync)
			{
				struct RlcParsedOperatorExpression * op;
				if((op = RLC_DYNAMIC_CAST(operand, RlcParsedExpression, RlcParsedOperatorExpression)))
				{
					if(op->fOperator != kCall)
						rlc_parser_fail(parser, "expected call expression");
					rlc_parser_untrace(parser, &trace);
					op->fOperator = k_unary[i].fOp;
					return operand;
				}
			}

			struct RlcParsedOperatorExpression * unary = NULL;
			if(!(unary = make_unary_expression(
					k_unary[i].fOp,
					operand,
					start,
					operand->fEnd)))
			{
				rlc_parser_fail(parser, "expected expression");
			}

			return RLC_BASE_CAST(unary, RlcParsedExpression);
		}
	}

	if(rlc_parser_consume(parser, &start, kRlcTokTripleGreater))
	{
		struct RlcParsedOperatorExpression * cast = make_operator_expression(
			kAutoFactoryCast,
			start,
			start);
		if(!rlc_parser_consume(parser, NULL, kRlcTokParentheseOpen))
		{
			struct RlcParsedExpression * arg0 = parse_prefix(parser);
			if(!arg0)
				rlc_parser_fail(parser, "expected expression");
			rlc_parsed_operator_expression_add(cast, arg0);
		} else if(!rlc_parser_consume(parser,
			&RLC_BASE_CAST(cast, RlcParsedExpression)->fEnd,
			kRlcTokParentheseClose))
		{
			do
			{
				struct RlcParsedExpression * arg = rlc_parsed_expression_parse(
					parser,
					RLC_ALL_FLAGS(RlcParsedExpressionType));
				if(!arg)
					rlc_parser_fail(parser, "expected expression");
				rlc_parsed_operator_expression_add(cast, arg);
			} while(rlc_parser_consume(parser, NULL, kRlcTokComma));
			rlc_parser_expect(parser,
				&RLC_BASE_CAST(cast, RlcParsedExpression)->fEnd,
				1,
				kRlcTokParentheseClose);
		}

		return RLC_BASE_CAST(cast, RlcParsedExpression);
	}

	{
		static enum RlcTokenType const k_builtins[] = {
			kRlcTokU1,
			kRlcTokU2,
			kRlcTokU4,
			kRlcTokU8,
			kRlcTokUM,
			kRlcTokS1,
			kRlcTokS2,
			kRlcTokS4,
			kRlcTokS8,
			kRlcTokSM
		};


		struct RlcToken token;
		for(unsigned i = 0; i < _countof(k_builtins); i++)
			if(rlc_parser_consume(parser, &token, k_builtins[i]))
			{
				struct RlcParsedCastExpression * e = NULL;
				rlc_malloc((void**)&e, sizeof(struct RlcParsedCastExpression));

				e->fMethod = kRlcCastTypeBuiltinInteger;
				e->fBuiltinInteger = token.content;

				struct RlcParsedExpression * v = parse_prefix(parser);
				if(!v) rlc_parser_fail(parser, "expected expression");

				rlc_parsed_cast_expression_create(e, token, v->fEnd);
				rlc_malloc((void**)&e->fValues, sizeof(struct RlcParsedExpression *));
				e->fValues[0] = v;
				e->fValueCount = 1;

				return RLC_BASE_CAST(e, RlcParsedExpression);
			}
	}

	// no prefixes?
	return parse_postfix(parser);
}

static struct RlcParsedExpression * parse_binary(
	struct RlcParser * parser,
	size_t group)
{
	RLC_DASSERT(parser != NULL);

	struct RlcParsedExpression * lhs = group
		? parse_binary(parser, group-1)
		: parse_prefix(parser);

	if(!lhs)
		return NULL;

	// Special ?: group?
	if(k_binary_groups[group].count == 0)
	{
		if(rlc_parser_consume(
			parser,
			NULL,
			kRlcTokDoubleQuestionMark))
		{
			struct RlcParsedExpression * then = rlc_parsed_operator_expression_parse(parser);
			if(!then)
			{
				rlc_parser_fail(parser, "expected expression");
			}

			rlc_parser_expect(
				parser,
				NULL,
				1,
				kRlcTokColon);

			struct RlcParsedExpression * other = rlc_parsed_operator_expression_parse(parser);
			if(!other)
			{
				rlc_parser_fail(parser, "expected expression");
			}

			struct RlcParsedOperatorExpression * cond = make_binary_expression(
				kConditional,
				lhs,
				then);
			rlc_parsed_operator_expression_add(cond, other);

			return RLC_BASE_CAST(cond, RlcParsedExpression);
		}
	}

	size_t start = 0;
	for(size_t i = 0; i < group; i++)
		start += k_binary_groups[i].count;

left_assoc_repeat:
	for(size_t i = start + k_binary_groups[group].count; i-->start;)
	{
		if(rlc_parser_consume(
			parser,
			NULL,
			k_binary[i].fTok))
		{
			size_t sub = k_binary_groups[group].left_assoc ? 1 : 0;
			struct RlcParsedExpression * rhs = group > sub
				? parse_binary(parser, group-sub)
				: parse_prefix(parser);
			if(!rhs)
				rlc_parser_fail(parser, "expected expression");
			struct RlcParsedOperatorExpression * op =
				make_binary_expression(k_binary[i].fOp, lhs, rhs);

			lhs = RLC_BASE_CAST(op, RlcParsedExpression);

			if(k_binary_groups[group].left_assoc)
				goto left_assoc_repeat;
			else
				break;
		}
	}

	return lhs;
}

struct RlcParsedExpression * rlc_parsed_operator_expression_parse(
	struct RlcParser * parser)
{
	RLC_DASSERT(parser != NULL);

	// parse the expression.
	struct RlcParsedExpression * left = parse_binary(parser, _countof(k_binary_groups)-1);

	if(!left)
	{
		return NULL;
	}

	return left;
}

void rlc_parsed_operator_expression_add(
	struct RlcParsedOperatorExpression * this,
	struct RlcParsedExpression * expression)
{
	RLC_DASSERT(this != NULL);
	RLC_DASSERT(expression != NULL);

	rlc_realloc(
		(void**)&this->fExpressions,
		sizeof(struct RlcParsedExpression*) * ++this->fExpressionCount);

	this->fExpressions[this->fExpressionCount-1] = expression;
	RLC_BASE_CAST(this, RlcParsedExpression)->fEnd = expression->fEnd;
}

void rlc_parsed_operator_expression_print(
	struct RlcParsedOperatorExpression const * this,
	struct RlcSrcFile const * file,
	FILE * out)
{
	static struct {
		enum RlcOperator op;
		int position;
		char const * str;
		int needsParentheses;
	} const k_position[] = {
		{kAdd, 1, "+",1}, {kSub, 1, "-",1}, {kMul, 1, "*",1}, {kDiv, 1, "/",1}, {kMod, 1, "%",1},
		{kEquals, 1, "==",1}, {kNotEquals, 1, "!=",1}, {kLess, 1, "<",1},
		{kLessEquals, 1, "<=",1}, {kGreater, 1, ">",1}, {kGreaterEquals, 1, ">=",1},
		{kCompare, -1, NULL, 0},

		{kBitAnd, 1, "&",1}, {kBitOr, 1, "|",1}, {kBitXor, 1, "^",1}, {kBitNot, 0, "~",1},
		{kLogAnd, 1, "&&",1}, {kLogOr, 1, "||",1}, {kLogNot, 0, "!",1},
		{kShiftLeft, 1, "<<",1}, {kShiftRight, 1, ">>",1},
		{kRotateLeft, -1, NULL,0}, {kRotateRight, -1, NULL,0},
		{kNeg, 0, "-",1}, {kPos, 0, "+",1},
		{kBswap, -1, NULL, 0}, {kPopcnt, -1, NULL, 0},
		{kFirst0Bit, -1, NULL, 0}, {kFirst0Pos, -1, NULL, 0},
		{kFirst1Bit, -1, NULL, 0}, {kFirst1Pos, -1, NULL, 0},
		{kLast0Bit, -1, NULL, 0}, {kLast0Pos, -1, NULL, 0},
		{kLast1Bit, -1, NULL, 0}, {kLast1Pos, -1, NULL, 0},
		{kMask, -1, NULL, 0},
		{kSubscript, -1, NULL,0},

		{kUnsizedSlice, -1, NULL, 0}, {kSizedSlice, -1, NULL, 0},

		{kSliceFrom, -1, NULL, 0}, {kSliceAfter, -1, NULL, 0},
		{kSliceFor, -1, NULL, 0}, {kSliceTo, -1, NULL, 0}, {kSliceUntil, -1, NULL, 0},

		{kSliceFromFor, -1, NULL, 0},
		{kSliceFromTo, -1, NULL, 0},
		{kSliceFromUntil, -1, NULL, 0},

		{kSliceAfterFor, -1, NULL, 0},
		{kSliceAfterTo, -1, NULL, 0},
		{kSliceAfterUntil, -1, NULL, 0},

		{kCall, -1, NULL,0}, {kVisit, -1, NULL, 0}, {kVisitReflect, -1, NULL, 0}, {kVisitUnbox, -1, NULL, 0}, {kConditional, -1, NULL,1},
		{kMemberReference, -1, ".",0}, {kMemberPointer, -1, "->",0},
		{kBindReference, 1, ".*",1}, {kBindPointer, 1, "->*",1},
		{kDereference, 0, "*",1}, {kAddress, 0, "&",1}, {kMove, -1, NULL,0},
		{kPreIncrement, 0, "++",1}, {kPreDecrement, 0, "--",1},
		{kPostIncrement, 2, "++",1}, {kPostDecrement, 2, "--",1},
		{kCount, -1, NULL, 0},
		{kStructure, -1, NULL, 0},

		{kRealAddr, -1, NULL, 0},
		{kAutoDynCast, -1, NULL, 0},
		{kAutoCast, -1, NULL, 0},
		{kAutoFactoryCast, -1, NULL, 0},
		{kValueOf, -1, NULL, 0},

		{kAsync, -1, NULL,1},
		{kFullAsync, -1, NULL,1},
		{kFork, -1, NULL,1},
		{kExpectDynamic, -1, NULL,1},
		{kMaybeDynamic, -1, NULL,1},
		{kAwait, 0, " co_await ", 1},

		{kStreamFeed, 1, ").__rl_stream_feed(", 1},

		{kAssign, 1, "=", 1},
		{kSwap, -1, NULL, 0},
		{kAddAssign, 1, "+=", 1}, {kSubAssign, 1, "-=", 1},
		{kMulAssign, 1, "*=", 1}, {kDivAssign, 1, "/=", 1},
		{kModAssign, 1, "%=", 1},

		{kBitAndAssign, 1, "&=", 1}, {kBitOrAssign, 1, "|=", 1},
		{kBitXorAssign, 1, "^=", 1},

		{kShiftLeftAssign, 1, "<<=", 1}, {kShiftRightAssign, 1, ">>=", 1},

		{kCtor, -1, NULL, 0},
		{kCtorPtr, -1, NULL, 0},
		{kVirtualCtor, -1, NULL, 0},
		{kVirtualCtorPtr, -1, NULL, 0},
		{kDtor, -1, NULL, 0},
		{kDtorPtr, -1, NULL, 0},
		{kTupleMember, -1, NULL, 0},
		{kTupleMemberPtr, -1, NULL, 0},

		{kVariadicExpand, 2, "...", 0},

		{kPrefetchCode, -1, NULL, 0},
		{kPrefetch, -1, NULL, 0 },
		{kPrefetchRead, -1, NULL, 0 },
		{kPrefetchWrite, -1, NULL, 0 },
		{kCodeChanged, -1, NULL, 0},

		{kTuple, -1, NULL, 0}
	};

	static_assert(RLC_COVERS_ENUM(k_position, RlcOperator));

	RLC_DASSERT(k_position[this->fOperator].op == this->fOperator);

	if(k_position[this->fOperator].needsParentheses)
		fputc('(', out);

	switch(k_position[this->fOperator].position)
	{
	case 0:
		{
			RLC_DASSERT(this->fExpressionCount == 1);
			fprintf(out, " %s", k_position[this->fOperator].str);
		} break;
	case -1:
		{
			switch(this->fOperator)
			{
			case kCtor:
				{
					fputs("::__rl::__rl_constructor(", out);
				} break;
			case kDtor:
				{
					fputs("::__rl::__rl_destructor(", out);
				} break;
			case kCtorPtr:
				{
					fputs("::__rl::__rl_p_constructor(", out);
				} break;
			case kVirtualCtor:
				{
					fputs("::__rl::__rl_virtual_constructor(", out);
				} break;
			case kVirtualCtorPtr:
				{
					fputs("::__rl::__rl_virtual_p_constructor(", out);
				} break;
			case kDtorPtr:
				{
					fputs("::__rl::__rl_p_destructor(", out);
				} break;
			case kTuple:
				{
					fputs("::__rl::mk_tuple(", out);
				} break;
			case kMove:
				{
					fputs("::std::move(", out);
				} break;
			case kTupleMember:
			case kTupleMemberPtr:
				{
					fputs("::std::get<", out);
					RLC_DASSERT(this->fExpressionCount == 2);
					rlc_parsed_expression_print(
						this->fExpressions[1],
						file,
						out);
					fputs(this->fOperator == kTupleMemberPtr
						? ">(*("
						: ">(",
						out);
				} break;
			case kBswap:
				{
					fputs("::__rl::bswap(", out);
				} break;
			case kPopcnt:
				{
					fputs("::__rl::popcnt(", out);
				} break;
			case kFirst0Bit: fputs("::__rl::first_0_bit(", out); break;
			case kFirst0Pos: fputs("::__rl::first_0_pos(", out); break;
			case kFirst1Bit: fputs("::__rl::first_1_bit(", out); break;
			case kFirst1Pos: fputs("::__rl::first_1_pos(", out); break;
			case kLast0Bit: fputs("::__rl::last_0_bit(", out); break;
			case kLast0Pos: fputs("::__rl::last_0_pos(", out); break;
			case kLast1Bit: fputs("::__rl::last_1_bit(", out); break;
			case kLast1Pos: fputs("::__rl::last_1_pos(", out); break;
			case kMask:
				{
					fputs("::__rl::mask(", out);
				} break;
			case kPrefetchCode:
				{
					fputs("::__rl::prefetch_code(", out);
				} break;
			case kPrefetch:
				{
					fputs("::__rl::prefetch_data(", out);
				} break;
			case kPrefetchRead:
				{
					fputs("::__rl::prefetch_read(", out);
				} break;
			case kPrefetchWrite:
				{
					fputs("::__rl::prefetch_write(", out);
				} break;
			case kCodeChanged:
				{
					fputs("::__rl::code_changed(", out);
				} break;
			case kCount:
				{
					fputs("::__rl::count(", out);
				} break;
			case kStructure:
				{
					fputs("::__rl::structure(", out);
				} break;
			case kRealAddr:
				{
					fputs("::__rl::real_addr(", out);
				} break;
			case kAutoDynCast:
				{
					fputs("::__rl::auto_dyn_cast(", out);
				} break;
			case kAutoCast:
				{
					fputs("::__rl::any_cast(", out);
				} break;
			case kAutoFactoryCast:
				{
					fputs("::__rl::any_factory_cast(", out);
				} break;
			case kValueOf:
				{
					fputs("::__rl::value_of(", out);
				} break;
			case kVisit:
				{
					fputs("::__rl::visit(", out);
				}  break;
			case kVisitReflect:
				{
					fputs("::__rl::visit_reflect(", out);
				}  break;
			case kVisitUnbox:
				{
					fputs("::__rl::visit_unbox(", out);
				} break;
			case kCompare:
				{
					fputs("::__rl::cmp(", out);
				} break;
			case kRotateLeft:
				{
					fputs("::__rl::rotl(", out);
				} break;
			case kRotateRight:
				{
					fputs("::__rl::rotr(", out);
				} break;
			case kSwap:
				{
					fputs("::__rl::swap(", out);
				} break;
			case kUnsizedSlice: { fputs("::__rl::unsized_slice(", out); } break;
			case kSizedSlice: { fputs("::__rl::sized_slice(", out); } break;
			case kSliceFrom: { fputs("::__rl::slice_from(", out); } break;
			case kSliceAfter: { fputs("::__rl::slice_after(", out); } break;
			case kSliceFor: { fputs("::__rl::slice_for(", out); } break;
			case kSliceTo: { fputs("::__rl::slice_to(", out); } break;
			case kSliceUntil: { fputs("::__rl::slice_until(", out); } break;
			case kSliceFromFor: { fputs("::__rl::slice_from_for(", out); } break;
			case kSliceFromTo: { fputs("::__rl::slice_from_to(", out); } break;
			case kSliceFromUntil: { fputs("::__rl::slice_from_until(", out); } break;
			case kSliceAfterFor: { fputs("::__rl::slice_after_for(", out); } break;
			case kSliceAfterTo: { fputs("::__rl::slice_after_to(", out); } break;
			case kSliceAfterUntil: { fputs("::__rl::slice_after_until(", out); } break;
			default: { ; }
			}
		} break;
	default:;
	}

	if(this->fOperator == kAsync || this->fOperator == kFullAsync || this->fOperator == kFork)
	{
		if(this->fOperator == kFork)
			fputs("::__rl::spawn_process(", out);
		else
			fputs("::std::async(", out);

		for(unsigned i = 0; i < this->fExpressionCount; i++)
		{
			if(i) fputs(", ", out);
			rlc_parsed_expression_print(
				this->fExpressions[i],
				file,
				out);
		}
		fputs("))", out);
		return;
	}


	rlc_parsed_expression_print(
		this->fExpressions[0],
		file,
		out);

	switch(k_position[this->fOperator].position)
	{
	case 1:
		{
			RLC_DASSERT(this->fExpressionCount == 2);
			fprintf(out, " %s ", k_position[this->fOperator].str);
			rlc_parsed_expression_print(
				this->fExpressions[1],
				file,
				out);
		} break;
	case 2:
		{
			RLC_DASSERT(this->fExpressionCount == 1);
			fprintf(out, "%s", k_position[this->fOperator].str);
		} break;
	case -1:
		{
			switch(this->fOperator)
			{
			case kSubscript:
				{
					RLC_DASSERT(this->fExpressionCount == 2);
					fputc('[', out);
					rlc_parsed_expression_print(this->fExpressions[1], file, out);
					fputc(']', out);
				} break;
			case kCall:
			case kAsync:
			case kFullAsync:
			case kFork:
			case kVisit:
			case kVisitReflect:
			case kVisitUnbox:
				{
					fputc(this->fOperator == kVisit
						|| this->fOperator == kVisitReflect
						|| this->fOperator == kVisitUnbox ? ',' : '(', out);
					for(RlcSrcIndex i = 1; i < this->fExpressionCount; i++)
					{
						if(i>1)
							fprintf(out, ", ");
						rlc_parsed_expression_print(this->fExpressions[i], file, out);
					}
					fputc(')', out);
					switch(this->fOperator)
					{
					case kAsync: case kFullAsync: case kFork:
						//fputs(")", out);
					default:;
					}
				} break;
			case kConditional:
				{
					RLC_DASSERT(this->fExpressionCount == 3);
					fprintf(out, "\n\t? ");
					rlc_parsed_expression_print(this->fExpressions[1], file, out);
					fprintf(out, "\n\t: ");
					rlc_parsed_expression_print(this->fExpressions[2], file, out);
				} break;
			case kMemberReference:
				{
					RLC_DASSERT(this->fExpressionCount == 2);
					fprintf(out, ".");
					rlc_parsed_expression_print(this->fExpressions[1], file, out);
				} break;
			case kMemberPointer:
				{
					RLC_DASSERT(this->fExpressionCount == 2);
					fprintf(out, "->");
					rlc_parsed_expression_print(this->fExpressions[1], file, out);
				} break;
			case kCtor:
			case kCtorPtr:
			case kVirtualCtor:
			case kVirtualCtorPtr:
			case kDtor:
			case kDtorPtr:
			case kTuple:
			case kMove:
			case kBswap:
			case kMask:
			case kPopcnt:
			case kFirst0Bit:
			case kFirst0Pos:
			case kFirst1Bit:
			case kFirst1Pos:
			case kLast0Bit:
			case kLast0Pos:
			case kLast1Bit:
			case kLast1Pos:
			case kCount:
			case kPrefetchCode:
			case kPrefetch:
			case kPrefetchRead:
			case kPrefetchWrite:
			case kCodeChanged:
			case kStructure:
			case kCompare:
			case kRotateLeft:
			case kRotateRight:
			case kRealAddr:
			case kAutoDynCast:
			case kAutoCast:
			case kAutoFactoryCast:
			case kValueOf:
			case kUnsizedSlice:
			case kSizedSlice:
			case kSliceFrom:
			case kSliceAfter:
			case kSliceFor:
			case kSliceTo:
			case kSliceUntil:
			case kSliceFromFor:
			case kSliceFromTo:
			case kSliceFromUntil:
			case kSliceAfterFor:
			case kSliceAfterTo:
			case kSliceAfterUntil:
			case kSwap:
				{
					for(RlcSrcIndex i = 1; i < this->fExpressionCount; i++)
					{
						fputs(", ", out);
						rlc_parsed_expression_print(this->fExpressions[i], file, out);
					}
					fputc(')', out);
				} break;
			case kTupleMemberPtr: fputc(')', out);
			// fallthrough
			case kTupleMember: fputc(')', out); break;
			default:
				RLC_ASSERT(!"not implemented");
			}
		} break;
	default:;
	}

	if(k_position[this->fOperator].needsParentheses)
		fputc(')', out);
}