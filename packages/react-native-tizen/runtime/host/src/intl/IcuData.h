#pragma once

#include <string>

namespace rntizen {

/// Points ICU at the `icudt<major>l.dat` the app ships in `resourceDir`, the
/// data Hermes' Intl and Unicode functions read. Call it before the runtime
/// starts.
void useIcuData(const std::string &resourceDir);

/// The language of the TV's menus as a BCP 47 tag, also when the app ships no
/// data for it and `useIcuData` picked another to format in.
std::string deviceLanguageTag();

} // namespace rntizen
