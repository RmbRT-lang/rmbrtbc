/** @file randomexpression.h
	Contains the definition of the numerical expression type. */
#ifndef __rlc_parser_randomexpression_h_defined
#define __rlc_parser_randomexpression_h_defined

#include "expression.h"
#include "typename.h"
#include "parser.h"

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/** "NOW": the current time in nanoseconds (unspecified epoch).
@implements RlcParsedExpression */
struct RlcParsedRandomExpression
{
	RLC_DERIVE(struct,RlcParsedExpression);

	struct RlcParsedTypeName fType;
};

void rlc_parsed_random_expression_create(
	struct RlcParsedRandomExpression * this,
	struct RlcToken const * token);

void rlc_parsed_random_expression_destroy(
	struct RlcParsedRandomExpression * this);

_Nodiscard int rlc_parsed_random_expression_parse(
	struct RlcParsedRandomExpression * out,
	struct RlcParser * parser);

void rlc_parsed_random_expression_print(
	struct RlcParsedRandomExpression const * this,
	struct RlcSrcFile const * file,
	FILE * out);

#ifdef __cplusplus
}
#endif

#endif