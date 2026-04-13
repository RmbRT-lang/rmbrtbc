#include "tokens.h"

#include "../assert.h"
#include "../malloc.h"

char const * rlc_token_type_name(
	enum RlcTokenType type)
{
	static char const * const names[] = {
		"identifier",
		"number",
		"float number",
		"character",
		"string",

		"'ABSTRACT'",
		"'AFTER'",
		"'ASSERT'",
		"'BARE'",
		"'BREAK'",
		"'BSWAP'",
		"'CATCH'",
		"'CODE_CHANGED'",
		"'COMMON'",
		"'CONTINUE'",
		"'COPY_RTTI'",
		"'CPU_COUNTER'",
		"'DEFAULT'",
		"'DESTRUCTOR'",
		"'DIE'",
		"'DO'",
		"'ELSE'",
		"'ENUM'",
		"'EXPORT'",
		"'EXTERN'",
		"'FINAL'",
		"'FINALLY'",
		"'FIRST0BIT'",
		"'FIRST0POS'",
		"'FIRST1BIT'",
		"'FIRST1POS'",
		"'FOR'",
		"'FROM'",
		"'HERE'",
		"'IF'",
		"'INCLUDE'",
		"'INLINE'",
		"'MASK'",
		"'NOINIT'",
		"'NOW'",
		"'NULL'",
		"'NUMBER'",
		"'OR'",
		"'OVERRIDE'",
		"'PAUSE'",
		"'POPCNT'",
		"'PREFETCH'",
		"'PREFETCH_CODE'",
		"'PREFETCH_READ'",
		"'PREFETCH_WRITE'",
		"'PRIVATE'",
		"'PROTECTED'",
		"'PUBLIC'",
		"'RANDOM'",
		"'RETURN'",
		"'SIZEOF'",
		"'STATIC'",
		"'SWITCH'",
		"'TABLE'",
		"'TAGGED'",
		"'TEST'",
		"'THIS'",
		"'THROW'",
		"'TO'",
		"'TRY'",
		"'TYPE'",
		"'UNION'",
		"'UNTIL'",
		"'VIRTUAL'",
		"'VISIT'",
		"'VOID'",
		"'WHERE'",
		"'WHILE'",

		"'+='",
		"'++'",
		"'+'",

		"'-='",
		"'-:'",
		"'--'",
		"'->*'",
		"'->'",
		"'-'",

		"'*='",
		"'*'",

		"'\\'",

		"'/='",
		"'/'",

		"'%='",
		"'%'",

		"'!='",
		"'!:'",
		"'!'",

		"'^='",
		"'^'",

		"'~:'",
		"'~'",

		"'&&&'",
		"'&&='",
		"'&&'",
		"'&='",
		"'&'",

		"'|||'",
		"'||='",
		"'||'",
		"'|='",
		"'|'",

		"'?\?'",
		"'?'",

		"'::='",
		"':=:'",
		"':='",
		"'::'",
		"':'",
		"'@@'",
		"'@'",
		"'...'",
		"'..!'",
		"'..?'",
		"'.*'",
		"'.'",
		"','",
		"';'",
		"'=='",

		"'['",
		"']'",
		"'{'",
		"'}'",
		"'('",
		"')'",

		"'<<<='",
		"'<<<'",
		"'<<='",
		"'<<'",
		"'<='",
		"'<-'",
		"'<>'",
		"'<'",

		"'>>>='",
		"'>>>'",
		"'>>='",
		"'>>'",
		"'>='",
		"'>'",

		"'$'",
		"'###'",
		"'##'",
		"'#'"
	};

	static_assert(RLC_COVERS_ENUM(names, RlcTokenType), "mal-sized table.");

	RLC_DASSERT(RLC_IN_ENUM(type, RlcTokenType));

	return names[type];
}