/**
 * SPDX-License-Identifier: LGPL-3.0-or-later
 *
 * SPDX-FileCopyrightText: 2026 SeisSol Group
 */

#include "globaltest.h"
#include "testdefines.h"

#include <algorithm>
#include <cstring>
#include <string>
#include <vector>

#undef NDEBUG

#include "io/hdf5reader.h"
#include "io/netcdfreader.h"

/**
 * The netCDF and the HDF5 reader read the same from files written with
 * netCDF and with HDF5
 */
class ReaderAgreementTest : public CxxTest::TestSuite {
  public:
  void testNetCdfFiles(void) {
    for (const char* name : {NC_1D, NC_1DPSEUDO, NC_2D, NC_2DSCALE, NC_2DCOMPOUND, NC_3D})
      compare(name);
  }

  void testHdf5Files(void) {
    for (const char* name : {H5_1D, H5_1DPSEUDO, H5_2D, H5_2DSCALE, H5_2DCOMPOUND, H5_3D})
      compare(name);
  }

  private:
  void compare(const char* name) {
    const std::string path = std::string("../../") + name;
    io::NetCdfReader netcdf(path.c_str(), 0);
    io::Hdf5Reader hdf5(path.c_str(), 0);
    TSM_ASSERT_EQUALS(name, netcdf.open("z"), asagi::Grid::SUCCESS);
    TSM_ASSERT_EQUALS(name, hdf5.open("z"), asagi::Grid::SUCCESS);

    TSM_ASSERT_EQUALS(name, netcdf.dimensions(), hdf5.dimensions());
    TSM_ASSERT_EQUALS(name, netcdf.getVarSize(), hdf5.getVarSize());
    const unsigned int dimensions = netcdf.dimensions();
    for (unsigned int i = 0; i < dimensions; i++) {
      TSM_ASSERT_EQUALS(name, netcdf.getSize(i), hdf5.getSize(i));
      TSM_ASSERT_EQUALS(name, netcdf.getOffset(i), hdf5.getOffset(i));
      TSM_ASSERT_EQUALS(name, netcdf.getScaling(i), hdf5.getScaling(i));
    }

    // The whole grid, and blocks inside the grid and across its end
    for (int pattern = 0; pattern < 4; pattern++) {
      size_t offsets[MAX_DIMENSIONS];
      size_t sizes[MAX_DIMENSIONS];
      size_t cells = 1;
      for (unsigned int i = 0; i < dimensions; i++) {
        const size_t size = netcdf.getSize(i);
        switch (pattern) {
        case 0:
          offsets[i] = 0;
          sizes[i] = size;
          break;
        case 1:
          offsets[i] = std::min<size_t>(1, size - 1);
          sizes[i] = 7;
          break;
        case 2:
          offsets[i] = size / 2;
          sizes[i] = 64;
          break;
        default:
          offsets[i] = size - 1;
          sizes[i] = 5;
        }
        cells *= sizes[i];
      }

      compareBlocks<void>(name, netcdf, hdf5, offsets, sizes, cells, netcdf.getVarSize());
      if (netcdf.getVarSize() == sizeof(float)) {
        compareBlocks<float>(name, netcdf, hdf5, offsets, sizes, cells, sizeof(float));
        compareBlocks<double>(name, netcdf, hdf5, offsets, sizes, cells, sizeof(double));
        compareBlocks<int>(name, netcdf, hdf5, offsets, sizes, cells, sizeof(int));
        compareBlocks<long>(name, netcdf, hdf5, offsets, sizes, cells, sizeof(long));
      }
    }
  }

  /**
   * Compares the cells inside the grid of a block read by both readers
   */
  template <typename T>
  void compareBlocks(const char* name,
                     io::Reader& netcdf,
                     io::Reader& hdf5,
                     const size_t* offsets,
                     const size_t* sizes,
                     size_t cells,
                     size_t cellSize) {
    std::vector<unsigned char> fromNetCdf(cells * cellSize);
    std::vector<unsigned char> fromHdf5(cells * cellSize);
    netcdf.getBlock<T>(fromNetCdf.data(), offsets, sizes);
    hdf5.getBlock<T>(fromHdf5.data(), offsets, sizes);

    size_t differences = 0;
    for (size_t cell = 0; cell < cells; cell++) {
      bool inside = true;
      size_t index = cell;
      for (int i = netcdf.dimensions() - 1; i >= 0; i--) {
        inside = inside && offsets[i] + index % sizes[i] < netcdf.getSize(i);
        index /= sizes[i];
      }

      if (inside &&
          std::memcmp(&fromNetCdf[cell * cellSize], &fromHdf5[cell * cellSize], cellSize) != 0)
        differences++;
    }
    TSM_ASSERT_EQUALS(name, differences, 0u);
  }
};
