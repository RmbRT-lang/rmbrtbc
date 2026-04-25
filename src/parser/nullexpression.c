#include "nullexpression.h"

#include "../assert.h"

void rlc_parsed_null_expression_create(
	struct RlcParsedNullExpression * this,
	struct RlcToken token)
{
	RLC_DASSERT(this != NULL);

	rlc_parsed_expression_create(
		RLC_BASE_CAST(this, RlcParsedExpression),
		kRlcParsedNullExpression,
		token,
		token);
}

void rlc_parsed_null_expression_destroy(
	struct RlcParsedNullExpression * this)
{
	RLC_DASSERT(this != NULL);

	rlc_parsed_expression_destroy_base(
		RLC_BASE_CAST(this, RlcParsedExpression));
}

int rlc_parsed_null_expression_parse(
	struct RlcParsedNullExpression * out,
	struct RlcParser * parser)
{
	struct RlcToken token;
	if(rlc_parser_consume(parser, &token, kRlcTokNull))
	{
		out->fType = kNullExpressionTypeNull;
	} else if(rlc_parser_consume(parser, &token, kRlcTokBare))
	{
		out->fType = kNullExpressionTypeBare;
	} else if(rlc_parser_consume(parser, &token, kRlcTokHere))
	{
		out->fType = kNullExpressionTypeHere;
	} else if(rlc_parser_is_ahead(parser, kRlcTokParentheseClose)
		&& rlc_parser_consume(parser, &token, kRlcTokParentheseOpen))
	{
		rlc_parser_skip(parser);
		out->fType = kNullExpressionTypeDefault;
	} else
		return 0;

	rlc_parsed_null_expression_create(
		out,
		token);
	return 1;
}

void rlc_parsed_null_expression_print(
	struct RlcParsedNullExpression const * this,
	struct RlcSrcFile const * file,
	FILE * out)
{
	(void) this;
	(void) file;
	switch(this->fType)
	{
	case kNullExpressionTypeNull: fprintf(out, "nullptr"); break;
	case kNullExpressionTypeBare: fprintf(out, "::__rl::bare_init"); break;
	case kNullExpressionTypeHere:
		{
			struct RlcToken const * t =
				&RLC_BASE_CAST(this, RlcParsedExpression)->fStart;

			fprintf(out, "::__rl::Where{\"%s\", %u, %u}",
				file->fName,
				t->content.line,
				t->content.column);
		} break;
	case kNullExpressionTypeDefault: fputs("::__rl::default_init", out); break;
	default:
		RLC_ASSERT(!"this should never happen");
	}
}