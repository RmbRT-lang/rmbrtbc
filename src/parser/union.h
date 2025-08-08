/** @file union.h
	Contains the union type description. */
#ifndef __rlc_parser_union_h_defined
#define __rlc_parser_union_h_defined

#include "scopeentry.h"
#include "member.h"
#include "templatedecl.h"

#include <stddef.h>


#ifdef __cplusplus
extern "C" {
#endif

/** Union types as used by the parser.
@implements RlcParsedScopeEntry */
struct RlcParsedUnion
{
	RLC_DERIVE(struct,RlcParsedScopeEntry);

	/** The template declaration. */
	struct RlcParsedTemplateDecl fTemplates;
	/** The list of members. */
	struct RlcParsedMemberList fMembers;

	/** Member index of DEFAULT member, which gets default chosen in TAGGED unions, and the default in the tag ENUM. */
	int fDefaultMember;
	int fValueOfMember; /** ! Member, used for *x, x->, and x!. */
	uint64_t fTruthyMembers;
};

/** Creates a parsed union.
@memberof RlcParsedUnion
@param[out] this:
	The union to create.
	@dassert @nonnull */
void rlc_parsed_union_create(
	struct RlcParsedUnion * this,
	struct RlcSrcString const * name,
	struct RlcParsedTemplateDecl const * templates);

/** Destroys a parsed union.
@memberof RlcParsedUnion
@param[in] this:
	The union to destroy.*/
void rlc_parsed_union_destroy(
	struct RlcParsedUnion * this);

_Nodiscard int rlc_parsed_union_parse(
	struct RlcParsedUnion * out,
	struct RlcParser * parser,
	struct RlcParsedTemplateDecl const * templates);

void rlc_parsed_union_print(
	struct RlcParsedUnion const * this,
	struct RlcSrcFile const * file,
	struct RlcPrinter * printer);

/** A member union as used by the parser.
@implements RlcParsedMember
@implements RlcParsedUnion */
struct RlcParsedMemberUnion
{
	RLC_DERIVE(struct,RlcParsedMember);
	RLC_DERIVE(struct,RlcParsedUnion);
};

void rlc_parsed_member_union_create(
	struct RlcParsedMemberUnion * this,
	struct RlcParsedMemberCommon const * common);

void rlc_parsed_member_union_destroy(
	struct RlcParsedMemberUnion * this);

_Nodiscard int rlc_parsed_member_union_parse(
	struct RlcParsedMemberUnion * out,
	struct RlcParser * parser,
	struct RlcParsedMemberCommon const * member);

void rlc_parsed_member_union_print(
	struct RlcParsedMemberUnion const * this,
	struct RlcSrcFile const * file,
	struct RlcPrinter * printer);

#ifdef __cplusplus
}
#endif

#endif