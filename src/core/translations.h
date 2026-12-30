#ifndef TRANSLATIONS_H_
#define TRANSLATIONS_H_

#include "translation.h"

// The languages other than English. Each is a list of pairs: the text in the
// code, and what is shown instead. %1, %d and the like are filled in later: %1 to
// %4 can change places, the others stay in their order. Only the letters of
// Western European languages are in the fonts.
extern const TranslationTable FRENCH;
extern const TranslationTable GERMAN;
extern const TranslationTable SPANISH;

#endif // TRANSLATIONS_H_
