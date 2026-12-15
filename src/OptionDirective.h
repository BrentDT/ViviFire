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

#if !defined(_OPTION_DIRECTIVE_H_)
#define _OPTION_DIRECTIVE_H_

class Parser;

struct Option {
	Parser* parser;

	enum class ternary { either, first, second, yes = first, no = second };

	enum class ByName { DEFAULT, Boolean, Literal };
	ByName      args_byname         = ByName::DEFAULT; // Args ByName { Boolean | Literal }
	bool        args_enclosed       = false;           // Args Enclosed
	bool        charset_latin       = false;           // Charset Latin
	ternary     Dim_or_Var          = ternary::either; // { Dim | Var }
	ternary     End_block           = ternary::either; // End [ Block | No Block ]
	ternary     End_For_id          = ternary::either; // End For [ ID | No ID ]
	bool        Enum_equals         = false;           // Enum Equals
	ternary     If_Then             = ternary::either; // If [ Then | No Then ]
	bool        If_End              = false;           // If End
	ternary     Then_Else_or_semis  = ternary::either; // If Ternary { Then [ Else ] | Semicolons }
	bool        last                = false;           // Last
	bool        Mod_floored         = false;           // Mod Floored
	bool        New                 = false;           // New
	bool        Optional_equals     = false;           // Optional Equals
	ternary     Select_Case         = ternary::either; // Select [ Case | No Case ]
	enum class Strict { DEFAULT, Strict, String };
	Strict      Select_strict       = Strict::DEFAULT; // Select Strict [ String ]
	enum class Slash { DEFAULT, Fore, Back };
	Slash       String_slash        = Slash::DEFAULT; // String { Backslash | Slash }
	ternary     test_unit_or_comp   = ternary::either; // Test [ Compiler ]
	enum class Each { DEFAULT, Each, Param, Var };
	Each        type_each           = Each::DEFAULT; // Type { Each | Param | Var }
	enum class EII { DEFAULT, Extends, Inherits, Is };
	EII         type_is             = EII::DEFAULT; // Type { Extends | Inherits | Is }
	bool        unit_full           = false;           // Unit Full
	short       warning             = 4;               // Warning[1-5]
	short       warning_error       = 0;               // Warning[1-5] Error
	ternary     When_Each_or_Else   = ternary::either; // When { Each | Else }
	bool        When_id             = false;           // When ID

	explicit Option(Parser* p) : parser(p) {}
	Option() = delete;

	void option_error() const;
	bool TryParseWarning();
	void Parse();
};

#endif
