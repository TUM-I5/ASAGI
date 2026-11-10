/**
 * SPDX-License-Identifier: LGPL-3.0-or-later
 *
 * SPDX-FileCopyrightText: 2026 SeisSol Group
 */

#ifndef IO_HDF5READER_H
#define IO_HDF5READER_H

#include "asagi.h"

#include <string>

#include <hdf5.h>

#include "reader.h"

namespace io {

/**
 * Provides access to <b>one</b> grid in an HDF5 file, netCDF-4 files included
 *
 * The coordinates of a dimension come from the first dimension scale attached
 * to it. In a netCDF-4 file, this is the coordinate variable of the dimension.
 */
class Hdf5Reader : public Reader {
  private:
  /** The name of the file */
  std::string m_filename;

  /** MPI rank */
  const int m_rank;

  /** The file */
  hid_t m_file;

  /** The dataset of the variable */
  hid_t m_dataset;

  /** The type of one cell in memory when cells are copied as they are */
  hid_t m_rawType;

  /** The size of one cell in bytes */
  unsigned int m_varSize;

  /** Number of dimensions */
  unsigned int m_dimensions;

  /** The size of the dimensions */
  unsigned long m_size[MAX_DIMENSIONS];

  /** The coordinate of the first cell in each dimension */
  double m_offset[MAX_DIMENSIONS];

  /** The distance between two cells in each dimension */
  double m_scaling[MAX_DIMENSIONS];

  public:
  Hdf5Reader(const char* filename, int rank);
  ~Hdf5Reader() override;

  asagi::Grid::Error open(const char* varname) override;

  unsigned int dimensions() const override { return m_dimensions; }

  unsigned long getSize(int i) const override {
    if (i >= static_cast<int>(m_dimensions))
      return 1;
    return m_size[i];
  }

  double getOffset(int i) const override {
    if (i >= static_cast<int>(m_dimensions))
      return 0;
    return m_offset[i];
  }

  double getScaling(int i) const override {
    if (i >= static_cast<int>(m_dimensions))
      return 0.;
    return m_scaling[i];
  }

  unsigned int getVarSize() const override { return m_varSize; }

  protected:
  void readBlock(ValueType type, void* block, const size_t* offset, const size_t* size) override;

  private:
  /**
   * Sets offset and scaling of a dimension from its dimension scale
   */
  void readCoordinates(unsigned int dim);

  /**
   * Closes everything that is open
   */
  void close();
};

} // namespace io

#endif // IO_HDF5READER_H
