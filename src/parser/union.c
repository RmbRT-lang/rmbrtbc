#include "union.h"
#include "variable.h"
#include "symbolconstantexpression.h"
#include "enum.h"

#include "../assert.h"
#include "../malloc.h"


void rlc_parsed_union_create(
	struct RlcParsedUnion * this,
	struct RlcSrcString const * name,
	struct RlcParsedTemplateDecl const * templates)
{
	RLC_DASSERT(this != NULL);

	rlc_parsed_scope_entry_create(
		RLC_BASE_CAST(this, RlcParsedScopeEntry),
		kRlcParsedUnion,
		name);

	rlc_parsed_member_list_create(
		&this->fMembers);

	this->fTemplates = *templates;
	this->fDefaultMember = -1;
	this->fValueOfMember = -1;
	this->fTruthyMembers = 0; // bitmask.
}

void rlc_parsed_union_destroy(
	struct RlcParsedUnion * this)
{
	RLC_DASSERT(this != NULL);

	rlc_parsed_member_list_destroy(
		&this->fMembers);

	rlc_parsed_template_decl_destroy(&this->fTemplates);

	rlc_parsed_scope_entry_destroy_base(
		RLC_BASE_CAST(this, RlcParsedScopeEntry));
}

int rlc_parsed_union_parse(
	struct RlcParsedUnion * out,
	struct RlcParser * parser,
	struct RlcParsedTemplateDecl const * templates)
{
	RLC_DASSERT(out != NULL);
	RLC_DASSERT(parser != NULL);
	RLC_DASSERT(templates != NULL);

	if(!rlc_parser_consume(
		parser,
		NULL,
		kRlcTokUnion))
	{
		return 0;
	}

	struct RlcToken name;
	rlc_parser_expect(
		parser,
		&name,
		1,
		kRlcTokIdentifier);

	rlc_parsed_union_create(
		out,
		&name.content,
		templates);

	struct RlcParserTracer t;
	rlc_parser_trace(parser, "union", &t);

	rlc_parser_expect(
		parser,
		NULL,
		1,
		kRlcTokBraceOpen);

	{
		struct RlcParsedMemberCommon common;
		rlc_parsed_member_common_create(&common, kRlcVisibilityPublic);
		struct RlcParsedMember * member = NULL;

		for(unsigned variables = 0;;) {
			// Check for tagged fields.
			int expect_variable = 0;
			if(out->fDefaultMember == -1)
				if(rlc_parser_consume(parser, NULL, kRlcTokDefault)
				|| (!rlc_parser_is_ahead(parser, kRlcTokThis)
					&& rlc_parser_consume(parser, NULL, kRlcTokAsterisk)))
				{
					out->fDefaultMember = out->fMembers.fEntryCount;
					expect_variable = 1;
				}
			if(out->fValueOfMember == -1)
				if(!rlc_parser_is_ahead(parser, kRlcTokThis)
				&& rlc_parser_consume(parser, NULL, kRlcTokExclamationMark))
				{
					out->fValueOfMember = out->fMembers.fEntryCount;
					expect_variable = 1;
				}
			if(rlc_parser_consume(parser, NULL, kRlcTokQuestionMark))
			{
				if(variables >= sizeof(out->fTruthyMembers) * 8)
					rlc_parser_fail(parser, "too many fields in union for the current implementation of truthy fields.");
				out->fTruthyMembers |= (uint64_t)1 << variables;
			}

			// hack: symbolic fields.
			{
				struct RlcToken name;
				if(rlc_parser_is_ahead(parser, kRlcTokSemicolon)
				&& rlc_parser_consume(parser, &name, kRlcTokIdentifier))
				{
					rlc_parser_skip(parser); // ;
					// Manually create a variable "Field: :Field;"
					struct RlcParsedMemberVariable * mv = NULL;
					rlc_malloc((void**)&mv, sizeof(*mv));
					struct RlcParsedVariable * v = RLC_BASE_CAST(mv, RlcParsedVariable);
					rlc_parsed_variable_create(v, &name.content, NULL);
					rlc_parsed_member_variable_create(mv, &common);
					RLC_BASE_CAST(v, RlcParsedScopeEntry)->fName = name.content;
					v->fHasType = 1;
					//v->fIsNoInit = 1;
					rlc_parsed_type_name_create(&v->fType);
					v->fType.fValue = kRlcParsedTypeNameValueSymbolConstant;
					v->fType.fSymbolConstant.fSymbol = name;
					v->fType.fSymbolConstant.fType = NULL;

					rlc_parsed_member_list_add(
						&out->fMembers,
						RLC_BASE_CAST(mv, RlcParsedMember));

					++variables;

					continue;
				}
			}

			// parse a member.
			if((member = rlc_parsed_member_parse(
				parser,
				&common,
				RLC_FLAG(kRlcParsedMemberVariable)
				| (!expect_variable * RLC_FLAG(kRlcParsedMemberFunction)))))
			{
				if(RLC_DYNAMIC_CAST(member, RlcParsedMember, RlcParsedMemberVariable))
					variables++;
				rlc_parsed_member_list_add(
					&out->fMembers,
					member);
			} else if(expect_variable)
				rlc_parser_fail(parser, "expected variable after field tag");
			else break;
		}
	}

	rlc_parser_expect(
		parser,
		NULL,
		1,
		kRlcTokBraceClose);

	rlc_parser_untrace(parser, &t);

	return 1;
}


static void rlc_parsed_union_print_decl(
	struct RlcParsedUnion const * this,
	struct RlcSrcFile const * file,
	FILE * out)
{
	rlc_parsed_template_decl_print(&this->fTemplates, file, out);
	fprintf(out, "union ");
	rlc_src_string_print(
		&RLC_BASE_CAST(this, RlcParsedScopeEntry)->fName,
		file,
		out);
	fputs(";\n", out);
}

static void rlc_parsed_union_print_impl(
	struct RlcParsedUnion const * this,
	struct RlcSrcFile const * file,
	struct RlcPrinter * printer)
{
	struct RlcPrinterCtx ctx;
	rlc_printer_add_ctx(
		printer,
		&ctx,
		&RLC_BASE_CAST(this, RlcParsedScopeEntry)->fName,
		&this->fTemplates);
	FILE * out = printer->fTypesImpl;
	rlc_parsed_template_decl_print(&this->fTemplates, file, out);
	fprintf(out, "union ");
	rlc_src_string_print(
		&RLC_BASE_CAST(this, RlcParsedScopeEntry)->fName,
		file,
		out);

	fprintf(out, " { ");

	fputs("static constexpr char const * __rl_type_name_v = \"", out);
	rlc_printer_print_ctx_symbol_with_namespace_rl_flavour(printer, file, out);
	fputs("\";\n", out);

	{ // tag enum as Union::__rl_tag_enum
		fputs("using __rl_tag_enum = __rl_tag_enum_", out);
		rlc_src_string_print(
			&RLC_BASE_CAST(this, RlcParsedScopeEntry)->fName,
			file,
			out);
		fputs(";\n", out);

		fputs("template<class ...Symbols> static constexpr uint64_t FLAGS(Symbols...)\
		{\
			uint64_t result = 0;\
			((result |= (uint64_t)1 << (uint8_t)(__rl_tag_enum)Symbols{}), ...);\
			return result;\
		}", out);

		fprintf(out, "enum { __rl_has_default_member = %d };\n",
			this->fDefaultMember != -1);
		if(this->fDefaultMember != -1)
		{
			fputs("using __rl_default_member_name = ::__rl::constant::_t_", out);
			int variable = 0;
			for(unsigned i = 0; i < this->fMembers.fEntryCount; i++)
			{
				struct RlcParsedMemberVariable * v;
				if((v = RLC_DYNAMIC_CAST(this->fMembers.fEntries[i], RlcParsedMember, RlcParsedMemberVariable)))
				{
					if(variable == this->fDefaultMember)
					{
						rlc_src_string_print(
							&RLC_BASE_CAST2(v, RlcParsedVariable, RlcParsedScopeEntry)->fName,
							file,
							out);
						break;
					} else ++variable;
				}
			}
			fputs(";\n", out);
		}
		fprintf(out, "enum { __rl_has_valueof_member = %d };\n",
			this->fValueOfMember != -1);
		if(this->fValueOfMember != -1)
		{
			fputs("using __rl_valueof_member_name = ::__rl::constant::_t_", out);
			int variable = 0;
			for(unsigned i = 0; i < this->fMembers.fEntryCount; i++)
			{
				struct RlcParsedMemberVariable * v;
				if((v = RLC_DYNAMIC_CAST(this->fMembers.fEntries[i], RlcParsedMember, RlcParsedMemberVariable)))
				{
					if(variable == this->fValueOfMember)
					{
						rlc_src_string_print(
							&RLC_BASE_CAST2(v, RlcParsedVariable, RlcParsedScopeEntry)->fName,
							file,
							out);
						break;
					} else ++variable;
				}
			}
			fputs(";\n", out);
		}

		fprintf(out, "enum: ::std::uint64_t { __rl_truthy_members = 0x%lx };\n",
			this->fTruthyMembers);
	}

	rlc_src_string_print(
		&RLC_BASE_CAST(this, RlcParsedScopeEntry)->fName,
		file,
		out);
	fputs("() {}\n", out);

	rlc_src_string_print(
		&RLC_BASE_CAST(this, RlcParsedScopeEntry)->fName,
		file,
		out);
	fputs("(::__rl::default_init_t) {}\n", out);
	rlc_src_string_print(
		&RLC_BASE_CAST(this, RlcParsedScopeEntry)->fName,
		file,
		out);
	fputs("(::__rl::bare_init_t) {}\n", out);

	fputs("~", out);
	rlc_src_string_print(
		&RLC_BASE_CAST(this, RlcParsedScopeEntry)->fName,
		file,
		out);
	fputs("() { }\n", out);

	// operator=()
	fputs("template<class __RL_T>", out);
	rlc_src_string_print(
		&RLC_BASE_CAST(this, RlcParsedScopeEntry)->fName,
		file,
		out);
	fputs(" &operator=(__RL_T &&x) { __rl::__rl_p_constructor(this, (__RL_T &&)x); return *this; }\n", out);


	for(unsigned i = 0; i < this->fMembers.fEntryCount; i++)
	{
		struct RlcParsedMember * const member = this->fMembers.fEntries[i];

		struct RlcParsedMemberVariable * const memvar =
			RLC_DYNAMIC_CAST(
				member,
				RlcParsedMember, RlcParsedMemberVariable);
		if(!memvar) continue;

		// :FieldName(...) ctor
		fputs("template<class...Args> ", out);
		rlc_src_string_print(
			&RLC_BASE_CAST(this, RlcParsedScopeEntry)->fName,
			file,
			out);
		fputs("(::__rl::Tuple<", out);

		struct RlcSrcString const memvarname =
			RLC_BASE_CAST2(
				memvar,
				RlcParsedVariable, RlcParsedScopeEntry)->fName;

		rlc_parsed_symbol_constant_register(
			file,
			&memvarname);

		struct RlcParsedSymbolConstantType name;
		name.fSymbol.content = memvarname;
		name.fSymbol.type = kRlcTokIdentifier;
		name.fType = NULL;
		rlc_parsed_symbol_constant_type_print(&name, file, out);

			// before constructing, sanitise to 0 to make sure that no uninitialised bytes remain, in case the member is not as large as the union.
		fputs(", Args...> &&__RL_ctor_args) { __builtin_memset(this, 0, sizeof(*this)); ::__rl::__rl_constructor_from_tuple_skip_first_elem(&", out);
		rlc_src_string_print(&memvarname, file, out);
		fputs(", ::std::move(__RL_ctor_args)); }\n", out);


		// :FieldName ctor (for name-only fields or default ctors)
		fputs("template<class ___T = ", out);
			struct RlcParsedVariable * var = RLC_BASE_CAST(memvar, RlcParsedVariable);
			RLC_ASSERT(var->fHasType);
			rlc_parsed_type_name_print(&var->fType, file, out);
		fputs("> ", out);
		rlc_src_string_print(
			&RLC_BASE_CAST(this, RlcParsedScopeEntry)->fName,
			file,
			out);
		fputs("(", out);

		rlc_parsed_symbol_constant_type_print(&name, file, out);
			// before constructing, sanitise to 0 to make sure that no uninitialised bytes remain, in case the member is not as large as the union.
		fputs(") { if constexpr(std::is_constructible_v<___T, ::__rl::default_init_t>) { __builtin_memset(this, 0, sizeof(*this)); ::__rl::__rl_p_constructor(&(___T&)", out);
		rlc_src_string_print(&memvarname, file, out);
		fputs("); } else { throw \"tried to default construct a union field that has no default constructor!!!\"; } }\n", out);


		// .(:FieldName) -- for use with unbox of union tag enum
		for(int is_const = 0; is_const < 2; is_const++)
		{
			fputs("auto & __rl_get_field(", out);
			rlc_parsed_symbol_constant_type_print(&name, file, out);
			fputs(is_const ? ") const { return " : ") { return ", out);
			rlc_src_string_print(&memvarname, file, out);
			fputs("; }\n", out);
		}
	}

	rlc_parsed_member_list_print(&this->fMembers, file, printer);

	fputs("inline ", out);
	rlc_printer_print_ctx_symbol(printer, file, out);
	fputs(" &__rl_swap(", out);
	rlc_printer_print_ctx_symbol(printer, file, out);
	fputs(" &rhs) { return ::__rl::raw_swap(*this, rhs); }", out);

	fprintf(out, " } __attribute__((__may_alias__));\n");
	rlc_printer_pop_ctx(printer);
}

static void rlc_parsed_union_print_tag_enum(
	struct RlcParsedUnion const * this,
	struct RlcSrcFile const * file,
	struct RlcPrinter * printer)
{
	RLC_DASSERT(this != NULL);
	RLC_DASSERT(printer != NULL);

	struct RlcParsedEnum e;
	rlc_parsed_enum_create(&e, &RLC_BASE_CAST(this, RlcParsedScopeEntry)->fName);
	e.fIsUnionTag = 1;
	e.fDefaultConstant = this->fDefaultMember;
	e.fTruthyMembers = this->fTruthyMembers;

	for(unsigned i = 0; i < this->fMembers.fEntryCount; i++)
	{
		struct RlcParsedMember * const member = this->fMembers.fEntries[i];

		struct RlcParsedMemberVariable * const memvar =
			RLC_DYNAMIC_CAST(
				member,
				RlcParsedMember, RlcParsedMemberVariable);
		if(!memvar) continue;

		struct RlcParsedEnumConstant c;
		rlc_parsed_enum_constant_create(&c,
			&RLC_BASE_CAST2(
				memvar,
				RlcParsedVariable, RlcParsedScopeEntry)->fName);
		rlc_parsed_enum_add_constant(&e, &c);
	}

	rlc_parsed_enum_print(&e, file, printer);

	rlc_parsed_enum_destroy(&e);
}

void rlc_parsed_union_print(
	struct RlcParsedUnion const * this,
	struct RlcSrcFile const * file,
	struct RlcPrinter * printer)
{
	RLC_DASSERT(this != NULL);
	RLC_DASSERT(printer != NULL);

	rlc_parsed_union_print_tag_enum(this, file, printer);

	rlc_parsed_union_print_decl(
		this,
		file,
		printer->fTypes);

	rlc_parsed_union_print_impl(
		this,
		file,
		printer);
}

void rlc_parsed_member_union_create(
	struct RlcParsedMemberUnion * this,
	struct RlcParsedMemberCommon const * common)
{
	RLC_DASSERT(this != NULL);
	RLC_DASSERT(common != NULL);

	rlc_parsed_member_create(
		RLC_BASE_CAST(this, RlcParsedMember),
		kRlcParsedMemberUnion,
		common);
}

void rlc_parsed_member_union_destroy(
	struct RlcParsedMemberUnion * this)
{
	RLC_DASSERT(this != NULL);

	rlc_parsed_member_destroy_base(
		RLC_BASE_CAST(this, RlcParsedMember));

	rlc_parsed_union_destroy(
		RLC_BASE_CAST(this, RlcParsedUnion));
}

int rlc_parsed_member_union_parse(
	struct RlcParsedMemberUnion * out,
	struct RlcParser * parser,
	struct RlcParsedMemberCommon const * common)
{
	RLC_DASSERT(out != NULL);
	RLC_DASSERT(parser != NULL);
	RLC_DASSERT(common != NULL);

	if(!rlc_parsed_union_parse(
		RLC_BASE_CAST(out, RlcParsedUnion),
		parser,
		&common->templates))
	{
		return 0;
	}

	rlc_parsed_member_union_create(out, common);

	return 1;
}


void rlc_parsed_member_union_print(
	struct RlcParsedMemberUnion const * this,
	struct RlcSrcFile const * file,
	struct RlcPrinter * printer)
{
	RLC_DASSERT(this != NULL);
	RLC_DASSERT(printer != NULL);


	rlc_visibility_print(
		RLC_BASE_CAST(this, RlcParsedMember)->fVisibility,
		1,
		printer->fTypesImpl);
	rlc_parsed_union_print(
		RLC_BASE_CAST(this, RlcParsedUnion),
		file,
		printer);
}
