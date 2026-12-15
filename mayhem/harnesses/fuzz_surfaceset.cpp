// SurfaceSet sprite-sheet loaders (src/Engine/SurfaceSet.cpp): PCK run-length frames with a
// TAB offset table (2- or 4-byte offsets, picked from the TAB size), as Mod::loadVanillaResources
// loads UNITS/*.PCK.
// Input: bit 0 of byte 0 picks the mode: 0 = PCK+TAB (bytes 1-2 LE are the TAB length, then the
// TAB, then the PCK), 1 = PCK without a TAB.
// SurfaceSet::loadDat is not fuzzed here: any DAT shorter than one frame (width*height bytes) makes
// it call lock() on a null frame (SurfaceSet.cpp:198), so a 1-byte input crashes and the target
// cannot pass Mayhem's 5-iteration start-up probe. That bug is reported, not filtered out.
#include <cstdint>
#include <exception>
#include "fuzz_common.h"
#include "../../src/Engine/SurfaceSet.h"

using namespace OpenXcom;

extern "C" int LLVMFuzzerInitialize(int *, char ***) {
  fuzz::initEngine();
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  if (size < 1) return -1;
  int mode = data[0] & 1;
  data++;
  size--;
  if (mode == 0 && size < 2) return -1;
  std::string pck = fuzz::scratchPath(".PCK"), tab = fuzz::scratchPath(".TAB");
  try {
    SurfaceSet set(32, 40);
    if (mode == 1) {
      if (fuzz::writeFile(pck, data, size)) set.loadPck(pck, "");
    } else {
      size_t tlen = data[0] | (data[1] << 8);
      data += 2;
      size -= 2;
      if (tlen > size) tlen = size;
      if (fuzz::writeFile(tab, data, tlen) && fuzz::writeFile(pck, data + tlen, size - tlen))
        set.loadPck(pck, tab);
    }
  } catch (const std::exception &) {
  }
  unlink(pck.c_str());
  unlink(tab.c_str());
  return 0;
}
