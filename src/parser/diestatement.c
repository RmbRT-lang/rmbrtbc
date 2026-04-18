#include "diestatement.h"
#include "../malloc.h"

void rlc_parsed_die_statement_create(
	struct RlcParsedDieStatement * this)
{
	rlc_parsed_statement_create(
		RLC_BASE_CAST(this, RlcParsedStatement),
		kRlcParsedDieStatement);
	this->fHasMessage = 0;
	this->fSubstituteLocation = NULL;
}

void rlc_parsed_die_statement_destroy(
	struct RlcParsedDieStatement * this)
{
	RLC_DASSERT(this != NULL);

	if(this->fHasMessage)
		rlc_parsed_string_expression_destroy(&this->fMessage);
	rlc_parsed_statement_destroy_base(
		RLC_BASE_CAST(this, RlcParsedStatement));

	if(this->fSubstituteLocation)
	{
		rlc_parsed_expression_destroy_virtual(this->fSubstituteLocation);
		rlc_free((void**)&this->fSubstituteLocation);
	}
}

_Nodiscard int rlc_parsed_die_statement_parse(
	struct RlcParsedDieStatement * out,
	struct RlcParser * parser)
{
	struct RlcToken token;
	if(!rlc_parser_consume(parser, &token, kRlcTokDie))
		return 0;

	rlc_parsed_die_statement_create(out);

	struct RlcParserTracer tracer;
	rlc_parser_trace(parser, "die statement", &tracer);

	out->fPosition.line = token.content.line;
	out->fPosition.column = token.content.column;

	if(rlc_parser_consume(parser, NULL, kRlcTokParentheseOpen))
	{
		if(!(out->fSubstituteLocation = rlc_parsed_expression_parse(parser,
			RLC_ALL_FLAGS(RlcParsedExpressionType))))
		{
			rlc_parser_fail(parser, "expected expression");
		}
		rlc_parser_expect(parser, NULL, 1, kRlcTokParentheseClose);
	}

	out->fHasMessage = rlc_parsed_string_expression_parse(
		&out->fMessage, parser);

	rlc_parser_expect(parser, NULL, 1, kRlcTokSemicolon);

	rlc_parser_untrace(parser, &tracer);
	return 1;
}

void rlc_parsed_die_statement_print(
	struct RlcParsedDieStatement const * this,
	struct RlcSrcFile const * file,
	FILE * out)
{
	fputs("throw ::__rl::Tuple<::__rl::Where, ::__rl::BoundedRangePtr<char const>>(::__rl::createTuple, ", out);

	if(this->fSubstituteLocation)
		rlc_parsed_expression_print(this->fSubstituteLocation, file, out);
	else
		fprintf(out, "::__rl::Where{\"%s\", %u, %u}",
			file->fName,
			this->fPosition.line,
			this->fPosition.column);

	fputs(", ", out);

	if(this->fHasMessage)
	{
		rlc_parsed_string_expression_print(&this->fMessage, file, out);
		fputs(");\n", out);
	} else
		fputs("::__rl::BoundedRangePtr<char const>(\"dying.\", 6));\n", out);
}