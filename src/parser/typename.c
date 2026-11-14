#include "typename.h"
#include "expression.h"
#include "symbolconstantexpression.h"
#include "member.h"
#include "../malloc.h"
#include "../assert.h"
#include "../printer.h"
#include "../resolver/resolver.h"

int rlc_type_indirection_parse(
	enum RlcTypeIndirection * out,
	struct RlcParser * parser)
{
	RLC_DASSERT(parser != NULL);
	RLC_DASSERT(out != NULL);

	if(rlc_parser_consume(
		parser,
		NULL,
		kRlcTokAsterisk))
	{
		*out = kRlcTypeIndirectionPointer;
	} else if(rlc_parser_consume(
		parser,
		NULL,
		kRlcTokBackslash))
	{
		*out = kRlcTypeIndirectionNotNull;
	} else if(rlc_parser_consume(
		parser,
		NULL,
		kRlcTokAt))
	{
		*out = kRlcTypeIndirectionFuture;
	} else if(rlc_parser_consume(
		parser,
		NULL,
		kRlcTokCircumflex))
	{
		*out = kRlcTypeIndirectionProcessHandle;
	} else if(rlc_parser_consume(
		parser,
		NULL,
		kRlcTokDoubleDotExclamationMark))
	{
		*out = kRlcTypeIndirectionExpectDynamic;
	} else if(rlc_parser_consume(
		parser,
		NULL,
		kRlcTokDoubleDotQuestionMark))
	{
		*out = kRlcTypeIndirectionMaybeDynamic;
	} else if(rlc_parser_consume(
		parser,
		NULL,
		kRlcTokDot))
	{
		*out = kRlcTypeIndirectionAtomic;
	} else
	{
		*out = kRlcTypeIndirectionPlain;
		return 0;
	}
	return 1;
}

int rlc_type_qualifier_parse(
	enum RlcTypeQualifier * out,
	struct RlcParser * parser)
{
	RLC_DASSERT(parser != NULL);
	RLC_DASSERT(out != NULL);

	int ret = 0;

	*out = 0;

	if(rlc_parser_consume(
		parser,
		NULL,
		kRlcTokHash))
	{
		if(rlc_parser_consume(parser, NULL, kRlcTokQuestionMark))
			*out |= kRlcTypeQualifierMaybeConst;
		else
			*out |= kRlcTypeQualifierConst;

		if(rlc_parser_consume(
			parser,
			NULL,
			kRlcTokDollar))
			*out |= kRlcTypeQualifierVolatile;
		ret = 1;
	} else if(rlc_parser_consume(
		parser,
		NULL,
		kRlcTokDollar))
	{
			*out |= kRlcTypeQualifierVolatile;
		if(rlc_parser_consume(
			parser,
			NULL,
			kRlcTokHash))
		{
			if(rlc_parser_consume(parser, NULL, kRlcTokQuestionMark))
				*out |= kRlcTypeQualifierMaybeConst;
			else
				*out |= kRlcTypeQualifierConst;
		}
		ret = 1;
	} else
		*out = kRlcTypeQualifierNone;

	return ret;
}

int rlc_type_modifier_parse(
	struct RlcTypeModifier * out,
	struct RlcParser * parser,
	int expect_indirection)
{
	RLC_DASSERT(out != NULL);
	RLC_DASSERT(parser != NULL);

	int indirection = rlc_type_indirection_parse(
			&out->fTypeIndirection,
			parser);

	// TODO: needs different logic to account for slice of slice, array of array, etc.
	/*if(!indirection && expect_indirection)
		return 0;*/
	(void) expect_indirection;

	int qualifier = rlc_type_qualifier_parse(
			&out->fTypeQualifier,
			parser);

	out->fIsArray = kRlcArrayTypeNone;
	if(rlc_parser_consume(
		parser,
		NULL,
		kRlcTokBracketOpen))
	{
		out->fArraySize = NULL;
		out->fIsArray = kRlcArrayTypeUnsizedSlice;

		if(rlc_parser_consume(parser, NULL, kRlcTokQuestionMark))
			out->fIsArray = kRlcArrayTypeStaticUnspecified;
		else if((rlc_parser_is_ahead(parser, kRlcTokBracketClose) || rlc_parser_is_ahead(parser, kRlcTokComma))
			&& rlc_parser_consume(parser, NULL, kRlcTokHash))
		{
			out->fIsArray = kRlcArrayTypeSizedSlice;
			if(rlc_parser_consume(parser, NULL, kRlcTokComma))
			{
				struct RlcParsedExpression * a = rlc_parsed_expression_parse(
					parser, RLC_ALL_FLAGS(RlcParsedExpressionType));
				if(!a) rlc_parser_fail(parser, "expected alignment expression");
				rlc_parsed_expression_destroy_virtual(a);
				rlc_free((void**)&a);

				if(rlc_parser_consume(parser, NULL, kRlcTokComma))
				{
					struct RlcParsedExpression * s = rlc_parsed_expression_parse(
						parser, RLC_ALL_FLAGS(RlcParsedExpressionType));
					if(!s) rlc_parser_fail(parser, "expected stride expression");
					rlc_parsed_expression_destroy_virtual(s);
					rlc_free((void**)&s);
				}
			}
		}
		else if(rlc_parser_consume(parser, NULL, kRlcTokTable))
		{
			out->fIsArray = kRlcArrayTypeEnumTable;
			struct RlcParsedTypeName * table_enum = NULL;
			rlc_malloc((void**)&table_enum, sizeof(*table_enum));
			if(!rlc_parsed_type_name_parse(table_enum, parser, 0))
				rlc_parser_fail(parser, "TABLE array: expected enum name as dimension");
			out->fTableEnum = table_enum;
		}
		else if((out->fArraySize = rlc_parsed_expression_parse(
				parser,
				RLC_ALL_FLAGS(RlcParsedExpressionType))))
			out->fIsArray = kRlcArrayTypeStatic;
		rlc_parser_expect(
			parser,
			NULL,
			1,
			kRlcTokBracketClose);
	} else
		out->fArraySize = NULL;

	return indirection || qualifier || (out->fIsArray != kRlcArrayTypeNone);
}

int rlc_parsed_type_is_ptr(
	struct RlcParsedTypeName const * this,
	int * isNonNull)
{
	if(!isNonNull)
		isNonNull = &(int){0};
	*isNonNull = 0;
	if(this->fReferenceType != kRlcReferenceTypeNone
	|| !this->fTypeModifierCount)
		return 0;
	struct RlcTypeModifier const * const lastMod =
		&this->fTypeModifiers[this->fTypeModifierCount-1];

	if(lastMod->fIsArray)
		return 0;
	*isNonNull = lastMod->fTypeIndirection == kRlcTypeIndirectionNotNull;
	return *isNonNull || lastMod->fTypeIndirection == kRlcTypeIndirectionPointer;
}

void rlc_type_modifier_destroy(
	struct RlcTypeModifier * this)
{
	RLC_DASSERT(this != NULL);

	if(this->fArraySize)
	{
		if(this->fIsArray != kRlcArrayTypeEnumTable)
			rlc_parsed_expression_destroy_virtual(this->fArraySize);
		else
			rlc_parsed_type_name_destroy(this->fTableEnum);
		rlc_free((void**)&this->fArraySize);
	}
}

int rlc_parsed_symbol_constant_type_parse(
	struct RlcParsedSymbolConstantType * out,
	struct RlcParser * parser)
{
	struct RlcParsedSymbolConstantExpression exp;
	if(!rlc_parsed_symbol_constant_expression_parse(&exp, parser))
		return 0;

	out->fSymbol = exp.fName;
	if(exp.fHasType)
	{
		out->fType = NULL;
		rlc_malloc((void**)&out->fType, sizeof(struct RlcParsedTypeName));
		*out->fType = exp.fType;
		exp.fHasType = 0;
	} else
		out->fType = NULL;
	rlc_parsed_symbol_constant_expression_destroy(&exp);

	return 1;
}


void rlc_parsed_symbol_constant_type_print(
	struct RlcParsedSymbolConstantType const * this,
	struct RlcSrcFile const * file,
	FILE * out)
{
	fprintf(out, "::__rl::constant::_%st%s_",
		this->fSymbol.type == kRlcTokIdentifier ? "" : "_",
		this->fType ? "t" : "");

	switch(this->fSymbol.type)
	{
	case kRlcTokIdentifier:
		rlc_src_string_print_noreplace(
			&this->fSymbol.content,
			file,
			out);
		break;
	case kRlcTokLess:
		fputs("less", out);
		break;
	case kRlcTokGreater:
		fputs("greater", out);
		break;
	case kRlcTokLessGreater:
		fputs("less_greater", out);
		break;
	case kRlcTokQuestionMark:
		fputs("question_mark", out);
		break;
	case kRlcTokExclamationMark:
		fputs("exclamation_mark", out);
		break;
	case kRlcTokLessMinus:
		fputs("less_minus", out);
		break;
	default:
		RLC_DASSERT(!"unhandled symbol constant");
	}

	if(this->fType)
	{
		fputc('<', out);
		rlc_parsed_type_name_print(this->fType, file, out);
		fputc('>', out);
	}
}

void rlc_parsed_symbol_constant_type_destroy(
	struct RlcParsedSymbolConstantType * this)
{
	if(this->fType)
	{
		rlc_parsed_type_name_destroy(this->fType);
		rlc_free((void**)&this->fType);
	}
}


void rlc_parsed_type_name_destroy(
	struct RlcParsedTypeName * this)
{
	RLC_DASSERT(this != NULL);

	if(this->fTypeModifiers)
	{
		for(RlcSrcIndex i = 0; i < this->fTypeModifierCount; i++)
			rlc_type_modifier_destroy(&this->fTypeModifiers[i]);
		rlc_free((void**)&this->fTypeModifiers);
		this->fTypeModifierCount = 0;
	}

	switch(this->fValue)
	{
	case kRlcParsedTypeNameValueName:
		{
			if(this->fName)
			{
				rlc_parsed_symbol_destroy(this->fName);
				rlc_free((void**)&this->fName);
			}
		} break;
	case kRlcParsedTypeNameValueFunction:
		{
			if(this->fFunction)
			{
				rlc_parsed_function_signature_destroy(this->fFunction);
				rlc_free((void**)&this->fFunction);
			}
		} break;
	case kRlcParsedTypeNameValueExpression:
		{
			if(this->fExpression)
			{
				rlc_parsed_expression_destroy_virtual(this->fExpression);
				rlc_free((void**)&this->fExpression);
			}
		} break;
	case kRlcParsedTypeNameValueTuple:
		{
			if(this->fTuple.fTypes)
			{
				for(RlcSrcIndex i = 0; i < this->fTuple.fTypeCount; i++)
					rlc_parsed_type_name_destroy(&this->fTuple.fTypes[i]);
				rlc_free((void**)&this->fTuple.fTypes);
				this->fTuple.fTypeCount = 0;
			}
		} break;
	case kRlcParsedTypeNameValueVoid:
	case kRlcParsedTypeNameValueNull:
	case kRlcParsedTypeNameValueBare:
	case kRlcParsedTypeNameValueWhere:
	case kRlcParsedTypeNameValueThis:
		{
			;
		} break;
	case kRlcParsedTypeNameValueSymbolConstant:
		{
			rlc_parsed_symbol_constant_type_destroy(&this->fSymbolConstant);
		} break;
	}
}



void rlc_parsed_type_name_add_modifier(
	struct RlcParsedTypeName * this,
	struct RlcTypeModifier const * modifier)
{
	RLC_DASSERT(this != NULL);
	RLC_DASSERT(modifier != NULL);

	rlc_realloc(
		(void**)&this->fTypeModifiers,
		sizeof(struct RlcTypeModifier) * ++this->fTypeModifierCount);

	this->fTypeModifiers[this->fTypeModifierCount-1] = *modifier;
}

void rlc_parsed_type_name_create(
	struct RlcParsedTypeName * this)
{
	RLC_DASSERT(this != NULL);

	this->fValue = kRlcParsedTypeNameValueVoid;
	this->fName = NULL;
	this->fReferenceType = kRlcReferenceTypeNone;

	this->fTuple.fTypeCount = 0;
	this->fTypeModifiers = NULL;
	this->fTypeModifierCount = 0;
	this->fVariadicExpand = 0;
	this->fForceTypename = 0;
	this->fUnionTag = 0;
}

static int rlc_parsed_type_name_parse_impl(
	struct RlcParsedTypeName * out,
	struct RlcParser * parser)
{
	RLC_DASSERT(parser != NULL);
	RLC_DASSERT(out != NULL);

	rlc_parsed_type_name_create(out);

	out->fValue = kRlcParsedTypeNameValueVoid;
	out->fNoDecay = 0;

	union {
		struct RlcParsedSymbol fSymbol;
		struct RlcParsedFunctionSignature fFunction;
	} parse;

	struct RlcToken unionTagTok;
	if(rlc_parser_consume(parser, &unionTagTok, kRlcTokEnum))
		out->fUnionTag = 1;
	else if(rlc_parser_consume(parser, &unionTagTok, kRlcTokTagged))
		out->fUnionTag = 2;

	if(rlc_parser_consume(
		parser,
		NULL,
		kRlcTokVoid))
	{
	} else if(rlc_parser_consume(
		parser,
		NULL,
		kRlcTokNull))
	{
		out->fValue = kRlcParsedTypeNameValueNull;
	} else if(rlc_parser_consume(
		parser,
		NULL,
		kRlcTokBare))
	{
		out->fValue = kRlcParsedTypeNameValueBare;
	} else if(rlc_parser_consume(
		parser,
		NULL,
		kRlcTokWhere))
	{
		out->fValue = kRlcParsedTypeNameValueWhere;
	} else if(rlc_parser_consume(
		parser,
		NULL,
		kRlcTokThis))
	{
		out->fValue = kRlcParsedTypeNameValueThis;
	} else if(rlc_parser_consume(
		parser,
		NULL,
		kRlcTokType))
	{
		rlc_parser_expect(
			parser,
			NULL,
			1,
			kRlcTokParentheseOpen);

		if(!(out->fExpression = rlc_parsed_expression_parse(
			parser,
			RLC_ALL_FLAGS(RlcParsedExpressionType))))
		{
			rlc_parser_fail(parser, "expected expression");
		}

		out->fValue = kRlcParsedTypeNameValueExpression;

		rlc_parser_expect(
			parser,
			NULL,
			1,
			kRlcTokParentheseClose);
	} else if(rlc_parsed_symbol_parse(
		&parse.fSymbol,
		parser))
	{
		out->fValue = kRlcParsedTypeNameValueName;
		rlc_malloc((void**)&out->fName, sizeof(struct RlcParsedSymbol));
		*out->fName = parse.fSymbol;
		out->fNoDecay = rlc_parser_consume(
			parser,
			NULL,
			kRlcTokExclamationMark);
		out->fForceTypename = rlc_parser_consume(
			parser,
			NULL,
			kRlcTokPlus);

		// If it may be a template name, check whether we do need a decay or not.
		if(parse.fSymbol.fChildCount == 1
		&& parse.fSymbol.fChildren[0].fTemplateCount == 0)
		{
			int found = 0;
			for(unsigned i = 0; i < parser->fTemplateCount; i++)
				for(unsigned j = 0; j < parser->fTemplates[i]->fChildCount; j++)
					if(0 == rlc_src_string_cmp(
						rlc_parser_file(parser),
						&parser->fTemplates[i]->fChildren[j].fName,
						&parse.fSymbol.fChildren[0].fName))
					{
						found = 1;
						goto end_search;
					}
		end_search:
			if(!found) out->fNoDecay = 1;
		}
	} else if(rlc_parsed_function_signature_parse(
		&parse.fFunction,
		parser))
	{
		out->fValue = kRlcParsedTypeNameValueFunction;
		rlc_malloc((void**)&out->fFunction, sizeof(struct RlcParsedFunctionSignature));
		*out->fFunction = parse.fFunction;
	} else if(rlc_parsed_symbol_constant_type_parse(
		&out->fSymbolConstant,
		parser))
	{
		out->fValue = kRlcParsedTypeNameValueSymbolConstant;
	} else if(rlc_parser_consume(
		parser,
		NULL,
		kRlcTokBraceOpen))
	{
		out->fValue = kRlcParsedTypeNameValueTuple;
		struct RlcParsedTypeName type;
		do {
			if(!rlc_parsed_type_name_parse(&type, parser, 1))
				rlc_parser_fail(parser, "expected type name");
			rlc_realloc(
				(void**)&out->fTuple.fTypes,
				++out->fTuple.fTypeCount * sizeof(struct RlcParsedTypeName));
			out->fTuple.fTypes[out->fTuple.fTypeCount-1] = type;
		} while(rlc_parser_consume(parser, NULL, kRlcTokComma));
		rlc_parser_expect(parser, NULL, 1, kRlcTokBraceClose);
	} else if(out->fUnionTag) {
		rlc_parser_fail(parser, "expected union name");
	} else
	{
		static const enum RlcTokenType k_types[] = {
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
		for(unsigned i = 0; i < _countof(k_types); i++)
			if(rlc_parser_consume(parser, &token, k_types[i]))
			{
				out->fValue = kRlcParsedTypeNameValueName;
				out->fName = NULL;
				rlc_malloc((void**)&out->fName, sizeof(struct RlcParsedSymbol));
				out->fName->fChildren = NULL;
				rlc_malloc((void**)&out->fName->fChildren, sizeof(struct RlcParsedSymbolChild));
				out->fName->fIsRoot = 0;
				out->fName->fChildCount = 1;
				out->fName->fChildren[0] = (struct RlcParsedSymbolChild) {
					.fName = token.content,
					.fTemplates = NULL,
					.fTemplateCount = 0
				};
				out->fNoDecay = 1;
				out->fForceTypename = 0;

				goto found;
			}
		return 0;
	found:
	}

	if(out->fUnionTag
	&& out->fValue != kRlcParsedTypeNameValueName
	&& out->fValue != kRlcParsedTypeNameValueExpression)
	{
		rlc_resolver_fail(&unionTagTok.content, rlc_parser_file(parser),
			"expected a union type");
	}

	struct RlcTypeModifier modifier;

	int expect_indirection = 0;
	while(rlc_type_modifier_parse(
		&modifier,
		parser,
		expect_indirection))
	{
		expect_indirection = 1;

		rlc_parsed_type_name_add_modifier(
			out,
			&modifier);
	}

	return 1;
}

int rlc_parsed_type_name_parse(
	struct RlcParsedTypeName * out,
	struct RlcParser * parser,
	int allow_reference)
{
	if(!rlc_parsed_type_name_parse_impl(out, parser))
		return 0;

after_type_name:
	if(rlc_parser_is_ahead(parser, kRlcTokMinus)
	|| allow_reference)
	{
		if(rlc_parser_consume(
			parser,
			NULL,
			kRlcTokAnd))
		{
			out->fReferenceType = kRlcReferenceTypeReference;
		} else if(rlc_parser_consume(
			parser,
			NULL,
			kRlcTokDoubleAnd))
		{
			out->fReferenceType = kRlcReferenceTypeTempReference;
		} else
			out->fReferenceType = kRlcReferenceTypeNone;
	}

	out->fVariadicExpand = rlc_parser_consume(parser, NULL, kRlcTokTripleDot);

	if(rlc_parser_consume(
		parser,
		NULL,
		kRlcTokMinus))
	{
		// Expect starting token of symbol.
		static enum RlcTokenType const expect[] = {
			kRlcTokDoubleColon,
			kRlcTokBracketOpen,
			kRlcTokIdentifier
		};
		int found = 0;
		for(size_t i = 0; i < _countof(expect); i++)
			found |= rlc_parser_is_current(parser, expect[i]);
		if(!found)
			rlc_parser_fail(parser, "expected symbol");

		// Parse next type (symbol type).
		struct RlcParsedTypeName * temp = NULL;
		rlc_malloc((void**)&temp, sizeof(struct RlcParsedTypeName));
		*temp = *out;
		if(!rlc_parsed_type_name_parse_impl(out, parser))
			rlc_parser_fail(parser, "expected type name");
		RLC_ASSERT(out->fValue == kRlcParsedTypeNameValueName);

		// Insert previous type as last template argument to next type.
		struct RlcParsedSymbol * symbol = out->fName;
		struct RlcParsedSymbolChild * child = &symbol->fChildren[symbol->fChildCount-1];
		rlc_realloc(
			(void**)&child->fTemplates,
			++child->fTemplateCount * sizeof(struct RlcParsedSymbolChildTemplate));
		struct RlcParsedSymbolChildTemplate * tpl =
			&child->fTemplates[child->fTemplateCount-1];
		tpl->fIsExpression = 0;
		tpl->fSize = 1;
		tpl->fTypeNames = temp;

		goto after_type_name;
	}

	return 1;
}

struct RlcTypeModifier const * rlc_parsed_type_name_top_modifier(
	struct RlcParsedTypeName const * this)
{
	RLC_DASSERT(this != NULL);
	static struct RlcTypeModifier const kDefault = {
		kRlcTypeIndirectionPlain, kRlcTypeQualifierNone, 0, {NULL}
	};

	if(!this->fTypeModifierCount)
	{
		return &kDefault;
	} else {
		return &this->fTypeModifiers[this->fTypeModifierCount-1];
	}
}

// Global state for messaging.
int rlc_is_in_static_initialiser = 0;
int rlc_static_initialiser_args = -1;

void rlc_parsed_type_name_print(
	struct RlcParsedTypeName const * this,
	struct RlcSrcFile const * file,
	FILE * out)
{
	// Arrays are printed as "typename ::__rl::template array<..., size>".
	for(RlcSrcIndex i = this->fTypeModifierCount; i--;)
	{
		switch(this->fTypeModifiers[i].fIsArray)
		{
		case kRlcArrayTypeNone:
			break;
		case kRlcArrayTypeStaticUnspecified:
		case kRlcArrayTypeStatic:
			fputs("typename ::__rl::template array<", out);
			break;
		case kRlcArrayTypeEnumTable:
			fputs("typename ::__rl::template Table<", out);
			break;
		case kRlcArrayTypeSizedSlice:
			fputs("typename ::__rl::template BoundedRangePtr<", out);
			break;
		case kRlcArrayTypeUnsizedSlice:
			fputs("typename ::__rl::template RangePtr<", out);
			break;
		}

		switch(this->fTypeModifiers[i].fTypeIndirection)
		{
		case kRlcTypeIndirectionFuture:
			fputs("::std::future<", out);
			break;
		case kRlcTypeIndirectionProcessHandle:
			fputs("::__rl::ProcessHandle<", out);
			break;
		case kRlcTypeIndirectionAtomic:
			fputs("::__rl::atomic<", out);
			break;
		default:;
		}
	}

	if(this->fUnionTag)
	{
		if(this->fUnionTag == 1)
			fputs("::__rl::UnionTag<", out);
		else if(this->fUnionTag == 2)
			fputs("::__rl::TaggedUnion<", out);
		else RLC_ASSERT(!"Fail");
	}

	switch(this->fValue)
	{
	case kRlcParsedTypeNameValueVoid:
		{
			fprintf(out, "void");
		} break;
	case kRlcParsedTypeNameValueNull:
		{
			fprintf(out, "nullptr_t");
		} break;
	case kRlcParsedTypeNameValueBare:
		{
			fprintf(out, "::__rl::bare_init_t");
		} break;
	case kRlcParsedTypeNameValueWhere:
		{
			fprintf(out, "::__rl::Where");
		} break;
	case kRlcParsedTypeNameValueThis:
		{
			fprintf(out, "__rl_MY_T");
		} break;
	case kRlcParsedTypeNameValueName:
		{
			int decay = !this->fNoDecay
				&& this->fName->fChildCount == 1
				&& !this->fName->fChildren[0].fTemplateCount;
			if(decay)
				fputs("::std::decay_t<", out);
			for(RlcSrcIndex i = 0; i < this->fName->fChildCount-1; i++)
				if(this->fName->fChildren[i].fTemplateCount
				|| this->fForceTypename)
				{
					fputs(" typename ", out);
					break;
				}
			rlc_parsed_symbol_print(
				this->fName,
				file,
				out);
			if(decay)
				fputs(">", out);
		} break;
	case kRlcParsedTypeNameValueSymbolConstant:
		{
			rlc_parsed_symbol_constant_type_print(
				&this->fSymbolConstant, file, out);
		} break;
	case kRlcParsedTypeNameValueFunction:
		{
			rlc_parsed_function_signature_print(
				this->fFunction,
				file,
				out);
		} break;
	case kRlcParsedTypeNameValueExpression:
		{
			fputs("__rl::auto_t<decltype(", out);
			rlc_parsed_expression_print(this->fExpression, file, out);
			fputs(")>", out);
		} break;
	case kRlcParsedTypeNameValueTuple:
		{
			fputs("__rl::Tuple<", out);
			for(RlcSrcIndex i = 0; i < this->fTuple.fTypeCount; i++)
			{
				if(i) fputs(", ", out);
				rlc_parsed_type_name_print(&this->fTuple.fTypes[i], file, out);
			}
			fputs(">", out);
		} break;
	}

	if(this->fUnionTag)
		fputs(">", out);

	for(RlcSrcIndex i = 0; i < this->fTypeModifierCount; i++)
	{
		switch(this->fTypeModifiers[i].fTypeIndirection)
		{
		case kRlcTypeIndirectionPlain: break;
		case kRlcTypeIndirectionNotNull:
		case kRlcTypeIndirectionPointer:
			{
				fprintf(out, " *");
			} break;
		case kRlcTypeIndirectionFuture:
		case kRlcTypeIndirectionProcessHandle:
		case kRlcTypeIndirectionAtomic:
			fputs(">", out);
			break;
		default:
			RLC_ASSERT(!"not implemented");
		}

		if((this->fTypeModifiers[i].fTypeQualifier & kRlcTypeQualifierDefinitiveConst)
		|| (rlc_const_context && (this->fTypeModifiers[i].fTypeQualifier & kRlcTypeQualifierMaybeConst)))
			fprintf(out, " const");
		if(this->fTypeModifiers[i].fTypeQualifier & kRlcTypeQualifierVolatile)
			fprintf(out, " volatile");

		if(this->fTypeModifiers[i].fIsArray)
		{
			if(this->fTypeModifiers[i].fArraySize != NULL)
			{
				fputs(", ", out);
				if(this->fTypeModifiers[i].fIsArray == kRlcArrayTypeEnumTable)
					rlc_parsed_type_name_print(
						this->fTypeModifiers[i].fTableEnum,
						file,
						out);
				else
					rlc_parsed_expression_print(
						this->fTypeModifiers[i].fArraySize,
						file,
						out);
			} else if(this->fTypeModifiers[i].fIsArray == kRlcArrayTypeStaticUnspecified) {
				if(!rlc_is_in_static_initialiser)
				{
					RLC_DASSERT(rlc_is_in_static_initialiser);
					rlc_resolver_fail(&kRlcSrcStringEmpty, file, "File contains an unspecified static array without explicit initialiser");
				}
				fprintf(out, ", %d", rlc_static_initialiser_args);
			}
			fputs(">", out);
		}
	}

	if(this->fReferenceType == kRlcReferenceTypeReference)
		fputc('&', out);
	if(this->fReferenceType == kRlcReferenceTypeTempReference)
		fputs("&&", out);

	if(this->fVariadicExpand)
		fputs("...", out);
}

void rlc_parsed_function_signature_create(
	struct RlcParsedFunctionSignature * this)
{
	RLC_DASSERT(this != NULL);

	this->fArguments = NULL;
	this->fArgumentCount = 0;
	rlc_parsed_type_name_create(&this->fResult);
	this->fIsAsync = 0;
}

void rlc_parsed_function_signature_destroy(
	struct RlcParsedFunctionSignature * this)
{
	RLC_DASSERT(this != NULL);

	if(this->fArguments)
	{
		for(size_t i = this->fArgumentCount; i--;)
			rlc_parsed_type_name_destroy(&this->fArguments[i]);
		rlc_free((void**)&this->fArguments);
		this->fArgumentCount = 0;
	}

	rlc_parsed_type_name_destroy(&this->fResult);
}

void rlc_parsed_function_signature_add_argument(
	struct RlcParsedFunctionSignature * this,
	struct RlcParsedTypeName * argument)
{
	RLC_DASSERT(this != NULL);
	RLC_DASSERT(argument != NULL);

	rlc_realloc(
		(void**)&this->fArguments,
		sizeof(struct RlcParsedTypeName) * ++this->fArgumentCount);
	this->fArguments[this->fArgumentCount-1] = *argument;
}


int rlc_parsed_function_signature_parse(
	struct RlcParsedFunctionSignature * out,
	struct RlcParser * parser)
{
	RLC_DASSERT(out != NULL);
	RLC_DASSERT(parser != NULL);

	if(!rlc_parser_consume(
		parser,
		NULL,
		kRlcTokParentheseOpen))
	{
		return 0;
	}

	struct RlcParserTracer tracer;
	rlc_parser_trace(parser, "signature", &tracer);

	rlc_parsed_function_signature_create(out);

	rlc_parser_expect(
		parser,
		NULL,
		1,
		kRlcTokParentheseOpen);

	if(rlc_parser_consume(
		parser,
		NULL,
		kRlcTokParentheseClose))
	{
		;
	// explicit void arguments?
	} else if(rlc_parser_is_current(
		parser,
		kRlcTokVoid)
	&& rlc_parser_is_ahead(
		parser,
		kRlcTokParentheseClose))
	{
		rlc_parser_skip(parser);
		rlc_parser_skip(parser);
	} else
	{
		// parse argument list.
		struct RlcParsedTypeName name;
		do {
			if(!rlc_parsed_type_name_parse(
				&name,
				parser,
				1))
			{
				rlc_parser_fail(parser, "expected type name");
			}
			rlc_parsed_function_signature_add_argument(
				out,
				&name);
		} while(rlc_parser_consume(
			parser,
			NULL,
			kRlcTokComma));

		rlc_parser_expect(
			parser,
			NULL,
			1,
			kRlcTokParentheseClose);
	}

	if((out->fIsAsync = rlc_parser_consume(
		parser,
		NULL,
		kRlcTokAt)))
	{
		out->fIsClosure = 0;
	} else
	{
		out->fIsClosure = rlc_parser_consume(
			parser,
			NULL,
			kRlcTokAnd);
	}

	if(!rlc_parsed_type_name_parse(
		&out->fResult,
		parser,
		1))
	{
		rlc_parser_fail(parser, "expected type name");
	}

	rlc_parser_expect(
		parser,
		NULL,
		1,
		kRlcTokParentheseClose);

	rlc_parser_untrace(parser, &tracer);
	return 1;
}

void rlc_parsed_function_signature_print(
	struct RlcParsedFunctionSignature const * this,
	struct RlcSrcFile const * file,
	FILE * out)
{
	RLC_ASSERT(!this->fIsClosure);

	fprintf(out, "::__rl::function_t<");
	if(this->fIsAsync)
		fputs("::std::future<", out);
	rlc_parsed_type_name_print(&this->fResult, file, out);
	if(this->fIsAsync)
		fputs(">", out);
	for(RlcSrcIndex i=0; i < this->fArgumentCount; i++)
	{
		fprintf(out, ", ");
		rlc_parsed_type_name_print(&this->fArguments[i], file, out);
	}
	fprintf(out, ">");
}