/**
 * SPDX-License-Identifier: LGPL-3.0-or-later
 *
 * SPDX-FileCopyrightText: 2026 SeisSol Group
 */

#include "globaltest.h"
#include "testdefines.h"

#undef NDEBUG

#include "io/reader.h"

class ReaderTest : public CxxTest::TestSuite {
  public:
  void testOpen(void) {
    io::Reader* reader = nullptr;
    TS_ASSERT_EQUALS(io::openReader("../../" NC_2D, "z", 0, reader), asagi::Grid::SUCCESS);
    TS_ASSERT(reader);
    TS_ASSERT_EQUALS(reader->dimensions(), 2u);
    delete reader;
  }

  void testMissing(void) {
    io::Reader* reader = nullptr;
    TS_ASSERT_EQUALS(io::openReader("../../missing.nc", "z", 0, reader), asagi::Grid::NOT_OPEN);
    TS_ASSERT(!reader);

    TS_ASSERT_EQUALS(io::openReader("../../" NC_2D, "missing", 0, reader),
                     asagi::Grid::VAR_NOT_FOUND);
    TS_ASSERT(!reader);
  }

  void testClassicFormat(void) {
    io::Reader* reader = nullptr;
#ifdef USE_NETCDF
    TS_ASSERT_EQUALS(io::openReader("../../" NC_CLASSIC1D, "z", 0, reader), asagi::Grid::SUCCESS);
    TS_ASSERT(reader);
    TS_ASSERT_EQUALS(reader->getSize(0), static_cast<unsigned long>(WIDTH));
#else  // USE_NETCDF
    TS_ASSERT_EQUALS(io::openReader("../../" NC_CLASSIC1D, "z", 0, reader), asagi::Grid::NOT_OPEN);
    TS_ASSERT(!reader);
#endif // USE_NETCDF
    delete reader;
  }
};
