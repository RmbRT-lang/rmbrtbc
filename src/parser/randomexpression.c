#include "randomexpression.h"

#include "../assert.h"


void rlc_parsed_random_expression_create(
	struct RlcParsedRandomExpression * this,
	struct RlcToken const * token)
{
	RLC_DASSERT(this != NULL);

	rlc_parsed_expression_create(
		RLC_BASE_CAST(this, RlcParsedExpression),
		kRlcParsedRandomExpression,
		*token,
		*token);
}

void rlc_parsed_random_expression_destroy(
	struct RlcParsedRandomExpression * this)
{
	RLC_DASSERT(this != NULL);
	RLC_DASSERT(RLC_DERIVING_TYPE(RLC_BASE_CAST(this,RlcParsedExpression)) == kRlcParsedRandomExpression);

	rlc_parsed_type_name_destroy(&this->fType);

	rlc_parsed_expression_destroy_base(
		RLC_BASE_CAST(this, RlcParsedExpression));
}

int rlc_parsed_random_expression_parse(
	struct RlcParsedRandomExpression * out,
	struct RlcParser * parser)
{
	RLC_DASSERT(out != NULL);
	RLC_DASSERT(parser != NULL);

	struct RlcToken token;
	if(rlc_parser_consume(parser, &token, kRlcTokRandom))
	{
		rlc_parsed_random_expression_create(
			out,
			&token);

		if(!rlc_parsed_type_name_parse(
			&out->fType,
			parser,
			0)) // NO references
			rlc_parser_fail(parser, "expected type name.");
		return 1;
	}

	return 0;
}

void rlc_parsed_random_expression_print(
	struct RlcParsedRandomExpression const * this,
	struct RlcSrcFile const * file,
	FILE * out)
{
	fputs("::__rl::template random<", out);
	rlc_parsed_type_name_print(&this->fType, file, out);
	fputs(">()", out);
}