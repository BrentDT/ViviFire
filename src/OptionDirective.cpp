/*
 * ViviFire Programming Language
 *
 * Copyright 2026 Brent D. Thorn
 *
 * You can get the latest version at http://vivifire.me/.
 *
 * Use of this source code is governed by an MIT-style license that can be
 * found in the LICENSE file.
 */

#include "Args.h"
#include "Parser.h"
#include "OptionDirective.h"
#include <cwctype>

extern Args args;

namespace {

constexpr int kMaxRuleTokens = 4;

struct OptionRule {
	const wchar_t* tokens[kMaxRuleTokens];
	void (*action)(Option&);
};

bool EqualsIgnoreCase(const wchar_t* token, const wchar_t* lowerLiteral) {
	if (!token || !lowerLiteral) return false;
	while (*token && *lowerLiteral) {
		if (std::towlower(*token) != *lowerLiteral) return false;
		++token;
		++lowerLiteral;
	}
	return *token == L'\0' && *lowerLiteral == L'\0';
}

#define X(body) [](Option& o) { body }
constexpr OptionRule kRules[] = {
	{ {L"dim"},                               X(o.Dim_or_Var = Option::ternary::first;) },
	{ {L"var"},                               X(o.Dim_or_Var = Option::ternary::second;) },
	{ {L"new"},                               X(o.New = true;) },
	{ {L"last"},                              X(o.last = true;) },

	{ {L"enum", L"equals"},                   X(o.Enum_equals = true;) },
	{ {L"mod", L"floored"},                   X(o.Mod_floored = true;) },
	{ {L"optional", L"equals"},               X(o.Optional_equals = true;) },
	{ {L"unit", L"full"},                     X(o.unit_full = true;) },
	{ {L"charset", L"latin"},                 X(o.charset_latin = true;) },

	{ {L"end", L"for", L"id"},                X(o.End_For_id = Option::ternary::yes;) },
	{ {L"end", L"for"},                       X(o.End_For_id = Option::ternary::no;) },
	{ {L"end", L"for", L"no", L"id"},         X(o.End_For_id = Option::ternary::no;) },
	{ {L"end", L"block"},                     X(o.End_block = Option::ternary::yes;) },
	{ {L"end"},                               X(o.End_block = Option::ternary::no;) },
	{ {L"end", L"no", L"block"},              X(o.End_block = Option::ternary::no;) },

	{ {L"if", L"end"},                        X(o.If_End = true;) },
	{ {L"if", L"then"},                       X(o.If_Then = Option::ternary::yes;) },
	{ {L"if"},                                X(o.If_Then = Option::ternary::no;) },
	{ {L"if", L"no", L"then"},                X(o.If_Then = Option::ternary::no;) },
	{ {L"if", L"ternary", L"then"},           X(o.Then_Else_or_semis = Option::ternary::first;) },
	{ {L"if", L"ternary", L"then", L"else"},  X(o.Then_Else_or_semis = Option::ternary::first;) },
	{ {L"if", L"ternary", L"semicolons"},     X(o.Then_Else_or_semis = Option::ternary::second;) },

	{ {L"select", L"strict", L"string"},      X(o.Select_strict = Option::Strict::String;) },
	{ {L"select", L"strict"},                 X(o.Select_strict = Option::Strict::Strict;) },
	{ {L"select", L"case"},                   X(o.Select_Case = Option::ternary::yes;) },
	{ {L"select"},                            X(o.Select_Case = Option::ternary::no;) },
	{ {L"select", L"no", L"case"},            X(o.Select_Case = Option::ternary::no;) },

	{ {L"string", L"backslash"},              X(o.String_slash = Option::Slash::Back;) },
	{ {L"string", L"slash"},                  X(o.String_slash = Option::Slash::Fore;) },

	{ {L"when", L"each"},                     X(o.When_Each_or_Else = Option::ternary::first;) },
	{ {L"when", L"else"},                     X(o.When_Each_or_Else = Option::ternary::second;) },
	{ {L"when", L"id"},                       X(o.When_id = true;) },

	{ {L"args", L"byname", L"boolean"},       X(o.args_byname = Option::ByName::Boolean;) },
	{ {L"args", L"byname", L"literal"},       X(o.args_byname = Option::ByName::Literal;) },
	{ {L"args", L"enclosed"},                 X(o.args_enclosed = true;) },

	{ {L"test", L"compiler"},                 X(o.test_unit_or_comp = Option::ternary::second;) },
	{ {L"test"},                              X(o.test_unit_or_comp = Option::ternary::first;) },

	{ {L"type", L"each"},                     X(o.type_each = Option::Each::Each;) },
	{ {L"type", L"param"},                    X(o.type_each = Option::Each::Param;) },
	{ {L"type", L"var"},                      X(o.type_each = Option::Each::Var;) },
	{ {L"type", L"extends"},                  X(o.type_is = Option::EII::Extends;) },
	{ {L"type", L"inherits"},                 X(o.type_is = Option::EII::Inherits;) },
	{ {L"type", L"is"},                       X(o.type_is = Option::EII::Is;) },
};
#undef X

} // namespace

void Option::option_error() const {
	parser->SemErr(L"Unknown or missing option");
}

bool Option::TryParseWarning() {
	if (parser->la->kind != Parser::_identifier) return false;

	const wchar_t* val = parser->la->val;
	if (std::towlower(val[0]) != L'w') return false;

	int len = coco_string_length(val);
	if (len < 7 || len > 8) return false;

	wchar_t level = (len == 8) ? val[7] : L'4';
	if (level < L'1' || level > L'5') return false;

	constexpr wchar_t target[] = L"warning";
	for (int i = 1; i < 7; ++i) {
		if (std::towlower(val[i]) != target[i]) return false;
	}

	parser->Get(); // Consume 'Warning[1-5]'
	short parsedLevel = static_cast<short>(level - L'0');

	if (EqualsIgnoreCase(parser->la->val, L"error")) {
		parser->Get(); // Consume 'Error'
		warning_error = parsedLevel;
	} else {
		warning = parsedLevel;
	}
	return true;
}

void Option::Parse() {
	int oldV = args.v;
	if (oldV < Args::EXPR) args.v = 0; // Silence subtokens

	if (last) {
		parser->SemErr(L"Cannot use @OPTION after @OPTION LAST");
	}

	parser->Get(); // Consume '@OPTION'

	if (!TryParseWarning()) {
		// Buffer up to kMaxRuleTokens lookahead tokens from this directive line
		const wchar_t* input[kMaxRuleTokens] = {};
		int count = 0;

		while (count < kMaxRuleTokens &&
		       parser->la->kind != Parser::_line_break &&
		       parser->la->kind != Parser::_EOF) {
			input[count++] = parser->la->val;
			parser->Get();
		}

		// Find exact rule match
		const OptionRule* matched = nullptr;
		for (const auto& rule : kRules) {
			int ruleLen = 0;
			while (ruleLen < kMaxRuleTokens && rule.tokens[ruleLen] != nullptr) {
				++ruleLen;
			}
			if (ruleLen != count) continue;

			bool allMatch = true;
			for (int i = 0; i < count; ++i) {
				if (!EqualsIgnoreCase(input[i], rule.tokens[i])) {
					allMatch = false;
					break;
				}
			}
			if (allMatch) {
				matched = &rule;
				break;
			}
		}

		if (matched) {
			matched->action(*this);
		} else {
			option_error();
		}
	}

	// Trailing tokens check applies to BOTH Warning and standard rules
	if (parser->la->kind != Parser::_line_break && parser->la->kind != Parser::_EOF) {
		parser->Get();
		option_error();
		parser->SyncNewline(L"@OPTION");
	}

	args.v = oldV;
}
