/**
 * SPDX-License-Identifier: LGPL-3.0-or-later
 *
 * SPDX-FileCopyrightText: 2026 SeisSol Group
 */

#include "globaltest.h"
#include "testdefines.h"

#include <algorithm>

#undef NDEBUG

#include "io/hdf5reader.h"

class Hdf5ReaderTest : public CxxTest::TestSuite {
  public:
  void testOpen(void) {
    io::Hdf5Reader missingFile("../../missing.h5", 0);
    TS_ASSERT_EQUALS(missingFile.open("z"), asagi::Grid::NOT_OPEN);

    io::Hdf5Reader missingVariable("../../" H5_2D, 0);
    TS_ASSERT_EQUALS(missingVariable.open("missing"), asagi::Grid::VAR_NOT_FOUND);
  }

  void testGetDimensions(void) {
    for (const char* name : {"../../" NC_3D, "../../" H5_3D}) {
      io::Hdf5Reader file(name, 0);
      TS_ASSERT_EQUALS(file.open("z"), asagi::Grid::SUCCESS);

      TS_ASSERT_EQUALS(file.dimensions(), 3u);
      TS_ASSERT_EQUALS(file.getSize(0), static_cast<unsigned long>(HEIGHT));
      TS_ASSERT_EQUALS(file.getSize(1), static_cast<unsigned long>(LENGTH));
      TS_ASSERT_EQUALS(file.getSize(2), static_cast<unsigned long>(WIDTH));
      TS_ASSERT_EQUALS(file.getVarSize(), sizeof(float));
    }
  }

  void testCoordinates(void) {
    // Dimension scales with coordinates
    for (const char* name : {"../../" NC_2DSCALE, "../../" H5_2DSCALE}) {
      io::Hdf5Reader file(name, 0);
      TS_ASSERT_EQUALS(file.open("z"), asagi::Grid::SUCCESS);

      TS_ASSERT_EQUALS(file.getCoordinates(0).size(), static_cast<size_t>(LENGTH));
      TS_ASSERT_EQUALS(file.getCoordinates(1).size(), static_cast<size_t>(WIDTH));
      for (int j = 0; j < LENGTH; j++)
        TS_ASSERT_EQUALS(file.getCoordinates(0)[j], j);
      for (int i = 0; i < WIDTH; i++)
        TS_ASSERT_EQUALS(file.getCoordinates(1)[i], static_cast<float>(i * 1.0 / (WIDTH - 1)));
    }

    // Dimension scales of netCDF-4 without coordinate variable, and no
    // dimension scales
    for (const char* name : {"../../" NC_2D, "../../" H5_2D}) {
      io::Hdf5Reader file(name, 0);
      TS_ASSERT_EQUALS(file.open("z"), asagi::Grid::SUCCESS);

      for (int i = 0; i < 2; i++)
        TS_ASSERT(file.getCoordinates(i).empty());
    }

    // A dimension of size 1
    for (const char* name : {"../../" NC_1DPSEUDO, "../../" H5_1DPSEUDO}) {
      io::Hdf5Reader file(name, 0);
      TS_ASSERT_EQUALS(file.open("z"), asagi::Grid::SUCCESS);

      TS_ASSERT_EQUALS(file.getSize(0), 1ul);
      TS_ASSERT_EQUALS(file.getSize(1), static_cast<unsigned long>(WIDTH));
      TS_ASSERT(file.getCoordinates(0).empty());
      TS_ASSERT(file.getCoordinates(1).empty());
    }
  }

  void testGetBlock(void) {
    for (const char* name : {"../../" NC_3D, "../../" H5_3D}) {
      io::Hdf5Reader file(name, 0);
      TS_ASSERT_EQUALS(file.open("z"), asagi::Grid::SUCCESS);

      float values[10][10][10];
      size_t sizes[3] = {10, 10, 10};

      size_t offsets[3] = {0, 0, 0};
      file.getBlock<float>(values, offsets, sizes);
      checkBlock(&values[0][0][0], offsets, sizes);

      size_t offsets2[3] = {9, 4, 63};
      file.getBlock<float>(values, offsets2, sizes);
      checkBlock(&values[0][0][0], offsets2, sizes);

      size_t offsets3[3] = {65, 62, 21};
      file.getBlock<float>(values, offsets3, sizes);
      checkBlock(&values[0][0][0], offsets3, sizes);

      static float values2[64][64][64];
      size_t offsets4[3] = {55, 55, 0};
      size_t sizes2[3] = {64, 64, 64};
      file.getBlock<float>(values2, offsets4, sizes2);
      checkBlock(&values2[0][0][0], offsets4, sizes2);

      // Conversion to double
      double values3[10][10][10];
      file.getBlock<double>(values3, offsets3, sizes);
      checkBlock(&values3[0][0][0], offsets3, sizes);

      // Cells as they are
      file.getBlock<void>(values2, offsets4, sizes2);
      checkBlock(&values2[0][0][0], offsets4, sizes2);
    }
  }

  void testNonCoordinateVariable(void) {
    io::Hdf5Reader file("../../" NC_2DNONCOORD, 0);
    TS_ASSERT_EQUALS(file.open("x"), asagi::Grid::SUCCESS);

    TS_ASSERT_EQUALS(file.dimensions(), 2u);
    TS_ASSERT_EQUALS(file.getSize(0), static_cast<unsigned long>(LENGTH));
    TS_ASSERT_EQUALS(file.getSize(1), static_cast<unsigned long>(WIDTH));
    TS_ASSERT(file.getCoordinates(1).empty());

    float value;
    size_t offsets[2] = {3, 5};
    size_t sizes[2] = {1, 1};
    file.getBlock<float>(&value, offsets, sizes);
    TS_ASSERT_EQUALS(value, static_cast<float>(5 * LENGTH + 3));
  }

  void testCompound(void) {
    for (const char* name : {"../../" NC_2DCOMPOUND, "../../" H5_2DCOMPOUND}) {
      io::Hdf5Reader file(name, 0);
      TS_ASSERT_EQUALS(file.open("z"), asagi::Grid::SUCCESS);
      TS_ASSERT_EQUALS(file.getVarSize(), 2 * sizeof(float));

      float values[8][8][2];
      size_t offsets[2] = {66, 3};
      size_t sizes[2] = {8, 8};
      file.getBlock<void>(values, offsets, sizes);
      for (size_t j = 0; j < LENGTH - offsets[0]; j++)
        for (size_t i = 0; i < sizes[1]; i++) {
          float value = static_cast<float>((i + offsets[1]) * LENGTH + j + offsets[0]);
          TS_ASSERT_EQUALS(values[j][i][0], value);
          TS_ASSERT_EQUALS(values[j][i][1], value + 10000);
        }
    }
  }

  private:
  /**
   * Checks the cells of a block of the 3d grid that are inside the grid
   */
  template <typename T>
  void checkBlock(const T* values, const size_t offsets[3], const size_t sizes[3]) {
    for (size_t i = 0; i < std::min(HEIGHT - offsets[0], sizes[0]); i++)
      for (size_t j = 0; j < std::min(LENGTH - offsets[1], sizes[1]); j++)
        for (size_t k = 0; k < std::min(WIDTH - offsets[2], sizes[2]); k++)
          TS_ASSERT_EQUALS(values[(i * sizes[1] + j) * sizes[2] + k],
                           static_cast<T>(((k + offsets[2]) * LENGTH + (j + offsets[1])) * HEIGHT +
                                          (i + offsets[0])));
  }
};
