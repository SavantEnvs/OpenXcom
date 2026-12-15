// Battlescape terrain records: MapDataSet::loadData (src/Mod/MapDataSet.cpp) reads TERRAIN/<name>.MCD
// as 62-byte MCD records into MapData objects and validates their Die/Alt MCD cross-references and
// armor, as the battlescape does for every terrain of a map (vanilla TERRAIN/ and mod terrains).
// Input: the whole MCD file.
//
// The game resolves the file through FileMap, so LLVMFuzzerInitialize maps a private scratch data
// dir holding TERRAIN/FUZZ.MCD plus empty FUZZ.PCK and FUZZ.TAB (an empty TAB gives 0 frames, so
// loadData's final loadPck reads nothing; PCK decoding is the surfaceset target's job). The mapping
// is made once and never changes; each input only rewrites FUZZ.MCD.
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <sys/stat.h>
#include "fuzz_common.h"
#include "../../src/Engine/FileMap.h"
#include "../../src/Mod/MapData.h"
#include "../../src/Mod/MapDataSet.h"

using namespace OpenXcom;

static std::string mcdPath;

extern "C" int LLVMFuzzerInitialize(int *, char ***) {
  fuzz::initEngine();
  std::string dir = fuzz::scratchPath("-terrain");
  mkdir(dir.c_str(), 0700);
  mkdir((dir + "/TERRAIN").c_str(), 0700);
  mcdPath = dir + "/TERRAIN/FUZZ.MCD";
  fuzz::writeFile(mcdPath, nullptr, 0);
  fuzz::writeFile(dir + "/TERRAIN/FUZZ.PCK", nullptr, 0);
  fuzz::writeFile(dir + "/TERRAIN/FUZZ.TAB", nullptr, 0);
  FileMap::load("fuzz", dir, true);
  return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  if (!fuzz::writeFile(mcdPath, data, size)) return 0;
  try {
    MapDataSet set("FUZZ");
    set.loadData(nullptr);
    for (size_t i = 0; i < set.getSize(); ++i) {
      MapData *d = set.getObject(i);
      volatile int sink = d->getArmor() + d->getDieMCD() + d->getAltMCD() + d->getLoftID(11);
      (void)sink;
    }
  } catch (const std::exception &) {
  }
  return 0;
}
