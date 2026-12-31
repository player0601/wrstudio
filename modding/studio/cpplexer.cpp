#include <string>
#include <string_view>
#include <windows.h>
#include "ILexer.h"
#include "Scintilla.h"
#include "SciLexer.h"
#include "Lexilla.h"
#include "WordList.h"
#include "LexAccessor.h"
#include "Accessor.h"
#include "LexerModule.h"

extern const Lexilla::LexerModule lmCPP;

extern "C" Scintilla::ILexer5 *LEXILLA_CALL CreateLexer(const char *) { return lmCPP.Create(); }