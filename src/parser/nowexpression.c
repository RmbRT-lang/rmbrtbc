#include "nowexpression.h"

#include "../assert.h"


void rlc_parsed_now_expression_create(
	struct RlcParsedNowExpression * this,
	struct RlcToken const * token)
{
	RLC_DASSERT(this != NULL);

	rlc_parsed_expression_create(
		RLC_BASE_CAST(this, RlcParsedExpression),
		kRlcParsedNowExpression,
		*token,
		*token);
}

void rlc_parsed_now_expression_destroy(
	struct RlcParsedNowExpression * this)
{
	RLC_DASSERT(this != NULL);
	RLC_DASSERT(RLC_DERIVING_TYPE(RLC_BASE_CAST(this,RlcParsedExpression)) == kRlcParsedNowExpression);

	rlc_parsed_expression_destroy_base(
		RLC_BASE_CAST(this, RlcParsedExpression));
}

int rlc_parsed_now_expression_parse(
	struct RlcParsedNowExpression * out,
	struct RlcParser * parser)
{
	RLC_DASSERT(out != NULL);
	RLC_DASSERT(parser != NULL);

	struct RlcToken token;
	if(rlc_parser_consume(parser, &token, kRlcTokNow))
		out->fIsCPUCtr = 0;
	else if(rlc_parser_consume(parser, &token, kRlcTokCpuCounter))
		out->fIsCPUCtr = 1;
	else return 0;

	rlc_parsed_now_expression_create(
		out,
		&token);
	return 1;
}

void rlc_parsed_now_expression_print(
	struct RlcParsedNowExpression const * this,
	struct RlcSrcFile const * file,
	FILE * out)
{
	(void) this;
	(void) file;
	fputs(this->fIsCPUCtr ? "::__rl::cpu_ctr()" : "::__rl::now()", out);
}