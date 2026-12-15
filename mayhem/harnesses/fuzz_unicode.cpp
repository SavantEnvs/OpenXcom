// Unicode:: text API (src/Engine/Unicode.h): UTF-8 <-> UTF-32 conversion and the
// locale-aware case/natural comparisons fixed upstream in f46d7f24b6 ("Fix Unicode OOB issues").
// Input: two strings split at the first NUL byte.
#include <cstdint>
#include <cstring>
#include <string>
#include "../../src/Engine/Unicode.h"

using namespace OpenXcom;

extern "C" int LLVMFuzzerInitialize(int *, char ***) {
  Unicode::getUtf8Locale();  // the engine does this once at startup
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  const char *p = reinterpret_cast<const char *>(data);
  const void *nul = memchr(p, 0, size);
  size_t alen = nul ? (size_t)((const char *)nul - p) : size;
  std::string a(p, alen);
  std::string b = nul ? std::string(p + alen + 1, size - alen - 1) : std::string();

  UString u = Unicode::convUtf8ToUtf32(a);
  std::string back = Unicode::convUtf32ToUtf8(u);
  (void)back;
  (void)Unicode::caseFind(a, b);
  (void)Unicode::caseCompare(a, b);
  (void)Unicode::naturalCompare(a, b);
  std::string ua = a, lb = b;
  Unicode::upperCase(ua);
  Unicode::lowerCase(lb);
  if (!b.empty()) {
    std::string r = a;
    Unicode::replace(r, b, ua);
  }
  return 0;
}
