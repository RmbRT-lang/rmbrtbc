/** @file nowexpression.h
	Contains the definition of the numerical expression type. */
#ifndef __rlc_parser_nowexpression_h_defined
#define __rlc_parser_nowexpression_h_defined

#include "expression.h"
#include "parser.h"

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/** "NOW": the current time in nanoseconds (unspecified epoch).
@implements RlcParsedExpression */
struct RlcParsedNowExpression
{
	RLC_DERIVE(struct,RlcParsedExpression);
};

void rlc_parsed_now_expression_create(
	struct RlcParsedNowExpression * this,
	struct RlcToken const * token);

void rlc_parsed_now_expression_destroy(
	struct RlcParsedNowExpression * this);

_Nodiscard int rlc_parsed_now_expression_parse(
	struct RlcParsedNowExpression * out,
	struct RlcParser * parser);

void rlc_parsed_now_expression_print(
	struct RlcParsedNowExpression const * this,
	struct RlcSrcFile const * file,
	FILE * out);

#ifdef __cplusplus
}
#endif

#endif