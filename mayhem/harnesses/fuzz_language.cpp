// Language::loadFile (src/Engine/Language.cpp): a translation YAML file (bin/common/Language/*.yml
// or a mod's), every string run through Language::loadString (escape/token expansion).
#include <cstdint>
#include <exception>
#include "fuzz_common.h"
#include "../../src/Engine/Language.h"
#include "../../src/Engine/Unicode.h"

using namespace OpenXcom;

extern "C" int LLVMFuzzerInitialize(int *, char ***) {
  fuzz::initEngine();
  Unicode::getUtf8Locale();
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  std::string path = fuzz::scratchPath(".yml");
  if (!fuzz::writeFile(path, data, size)) return 0;
  try {
    Language lang;
    lang.loadFile(path);
    (void)lang.getString("STR_UFO");
    (void)lang.getString("STR_SOLDIER", 2);
  } catch (const std::exception &) {
  }
  unlink(path.c_str());
  return 0;
}
