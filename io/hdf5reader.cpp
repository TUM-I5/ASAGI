/**
 * SPDX-License-Identifier: LGPL-3.0-or-later
 *
 * SPDX-FileCopyrightText: 2026 SeisSol Group
 */

#include "hdf5reader.h"

#include <algorithm>
#include <cstring>
#include <limits>
#include <mutex>
#include <string>
#include <vector>

#include <hdf5_hl.h>

#include "utils/logger.h"

namespace {

/**
 * Beginning of the name that netCDF-4 gives the dimension scale of a
 * dimension without coordinate variable
 */
constexpr char DimensionWithoutVariable[] = "This is a netCDF dimension but not a netCDF variable.";

/**
 * Prefix of the name under which netCDF-4 stores a variable that has the name
 * of a dimension without being its coordinate variable
 */
constexpr char NonCoordinatePrefix[] = "_nc4_non_coord_";

/**
 * Chunk cache of the variable: the default of netCDF
 */
constexpr size_t ChunkCacheSlots = 4133;
constexpr size_t ChunkCacheBytes = 16 * 1024 * 1024;
constexpr double ChunkCachePreemption = 0.75;

/**
 * Coordinates of a dimension, as taken from its dimension scale
 */
struct Coordinates {
  /** The size of the dimension */
  hsize_t size;

  /** The name of the dimension scale, for log messages */
  std::string scale;

  /** Whether the dimension scale holds coordinates */
  bool found;

  /** The coordinate of the first cell */
  double first;

  /** The coordinate of the last cell */
  double last;
};

/**
 * Reads one value of a one-dimensional dataset as double
 */
bool readValue(hid_t dataset, hsize_t index, double& value) {
  const hsize_t count = 1;
  hid_t fileSpace = H5Dget_space(dataset);
  hid_t memSpace = H5Screate_simple(1, &count, nullptr);

  bool success =
      fileSpace >= 0 && memSpace >= 0 &&
      H5Sselect_hyperslab(fileSpace, H5S_SELECT_SET, &index, nullptr, &count, nullptr) >= 0 &&
      H5Dread(dataset, H5T_NATIVE_DOUBLE, memSpace, fileSpace, H5P_DEFAULT, &value) >= 0;

  if (memSpace >= 0)
    H5Sclose(memSpace);
  if (fileSpace >= 0)
    H5Sclose(fileSpace);
  return success;
}

/**
 * Takes the coordinates of a dimension from a dimension scale
 *
 * @return 1, to visit the first dimension scale only
 */
herr_t visitScale(hid_t /*dataset*/, unsigned int /*dim*/, hid_t scale, void* data) {
  Coordinates& coordinates = *static_cast<Coordinates*>(data);

  ssize_t length = H5Iget_name(scale, nullptr, 0);
  if (length > 0) {
    std::vector<char> name(length + 1);
    H5Iget_name(scale, name.data(), name.size());
    coordinates.scale = name.data();
  }

  // netCDF-4 attaches a dimension scale to every dimension; the one of a
  // dimension without coordinate variable holds no coordinates
  length = H5DSget_scale_name(scale, nullptr, 0);
  if (length > 0) {
    std::vector<char> name(length + 1);
    H5DSget_scale_name(scale, name.data(), name.size());
    if (std::strncmp(name.data(), DimensionWithoutVariable, sizeof(DimensionWithoutVariable) - 1) ==
        0)
      return 1;
  }

  hid_t space = H5Dget_space(scale);
  hsize_t values = 0;
  bool oneDimensional = space >= 0 && H5Sget_simple_extent_ndims(space) == 1 &&
                        H5Sget_simple_extent_dims(space, &values, nullptr) == 1;
  if (space >= 0)
    H5Sclose(space);

  coordinates.found = oneDimensional && values >= coordinates.size &&
                      readValue(scale, 0, coordinates.first) &&
                      readValue(scale, coordinates.size - 1, coordinates.last);

  return 1;
}

} // namespace

/**
 * @param filename The name of the file
 * @param rank The rank of this MPI process
 */
io::Hdf5Reader::Hdf5Reader(const char* filename, int rank)
    : m_filename(filename), m_rank(rank), m_file(H5I_INVALID_HID), m_dataset(H5I_INVALID_HID),
      m_rawType(H5I_INVALID_HID), m_varSize(0), m_dimensions(0) {}

io::Hdf5Reader::~Hdf5Reader() {
  std::lock_guard<threads::Mutex> lock(libraryLock);
  close();
}

/**
 * Opens the file and reads the dimensions and coordinates of the variable
 *
 * @param varname The name (or path) of the dataset that should be read
 *  later
 */
asagi::Grid::Error io::Hdf5Reader::open(const char* varname) {
  std::lock_guard<threads::Mutex> lock(libraryLock);

  // A missing file or variable is reported by the return value; HDF5 should
  // not print its error stack for it
  H5E_BEGIN_TRY {
    m_file = H5Fopen(m_filename.c_str(), H5F_ACC_RDONLY, H5P_DEFAULT);
    if (m_file >= 0) {
      hid_t access = H5Pcreate(H5P_DATASET_ACCESS);
      H5Pset_chunk_cache(access, ChunkCacheSlots, ChunkCacheBytes, ChunkCachePreemption);
      const std::string nonCoordinate = std::string(NonCoordinatePrefix) + varname;
      m_dataset = H5Dopen2(m_file, nonCoordinate.c_str(), access);
      if (m_dataset < 0)
        m_dataset = H5Dopen2(m_file, varname, access);
      H5Pclose(access);
    }
  }
  H5E_END_TRY;

  if (m_file < 0)
    return asagi::Grid::NOT_OPEN;

  if (m_dataset < 0) {
    close();
    return asagi::Grid::VAR_NOT_FOUND;
  }

  hid_t space = H5Dget_space(m_dataset);
  int dimensions = H5Sget_simple_extent_ndims(space);
  hsize_t size[MAX_DIMENSIONS];
  if (dimensions < 0 || dimensions > MAX_DIMENSIONS) {
    logDebug(m_rank) << "Unsupported number of variable dimensions:" << dimensions;

    H5Sclose(space);
    close();
    return asagi::Grid::UNSUPPORTED_DIMENSIONS;
  }
  H5Sget_simple_extent_dims(space, size, nullptr);
  H5Sclose(space);

  hid_t fileType = H5Dget_type(m_dataset);
  m_rawType = H5Tget_native_type(fileType, H5T_DIR_DEFAULT);
  H5Tclose(fileType);
  if (m_rawType < 0) {
    close();
    return asagi::Grid::INVALID_VAR_SIZE;
  }
  m_varSize = H5Tget_size(m_rawType);

  m_dimensions = dimensions;

  logDebug(m_rank) << "Dimension mapping:";
  for (int i = dimensions - 1; i >= 0; i--) {
    m_size[i] = size[i];
    readCoordinates(i);
  }

  return asagi::Grid::SUCCESS;
}

void io::Hdf5Reader::readBlock(ValueType type,
                               void* block,
                               const size_t* offset,
                               const size_t* size) {
  hsize_t start[MAX_DIMENSIONS];
  hsize_t count[MAX_DIMENSIONS];
  hsize_t blockSize[MAX_DIMENSIONS];
  const hsize_t origin[MAX_DIMENSIONS] = {};
  for (unsigned int i = 0; i < m_dimensions; i++) {
    // Cells beyond the end of the grid are not read
    if (offset[i] >= m_size[i] || size[i] == 0)
      return;

    start[i] = offset[i];
    count[i] = std::min<hsize_t>(size[i], m_size[i] - offset[i]);
    blockSize[i] = size[i];
  }

  std::lock_guard<threads::Mutex> lock(libraryLock);

  hid_t memType = m_rawType;
  switch (type) {
  case ValueType::UnsignedChar:
    memType = H5T_NATIVE_UCHAR;
    break;
  case ValueType::Int:
    memType = H5T_NATIVE_INT;
    break;
  case ValueType::Long:
    memType = H5T_NATIVE_LONG;
    break;
  case ValueType::Float:
    memType = H5T_NATIVE_FLOAT;
    break;
  case ValueType::Double:
    memType = H5T_NATIVE_DOUBLE;
    break;
  case ValueType::Raw:
    break;
  }

  // The cells go to the beginning of a block of the full size
  hid_t fileSpace = H5Dget_space(m_dataset);
  hid_t memSpace =
      m_dimensions > 0 ? H5Screate_simple(m_dimensions, blockSize, nullptr) : H5Screate(H5S_SCALAR);
  bool success = fileSpace >= 0 && memSpace >= 0;
  if (success && m_dimensions > 0)
    success = H5Sselect_hyperslab(fileSpace, H5S_SELECT_SET, start, nullptr, count, nullptr) >= 0 &&
              H5Sselect_hyperslab(memSpace, H5S_SELECT_SET, origin, nullptr, count, nullptr) >= 0;
  success = success && H5Dread(m_dataset, memType, memSpace, fileSpace, H5P_DEFAULT, block) >= 0;

  if (memSpace >= 0)
    H5Sclose(memSpace);
  if (fileSpace >= 0)
    H5Sclose(fileSpace);

  if (!success)
    logError() << "ASAGI: Could not read from" << m_filename;
}

/**
 * @param dim The dimension
 */
void io::Hdf5Reader::readCoordinates(unsigned int dim) {
  Coordinates coordinates = {m_size[dim], "", false, 0, 0};

  // A dimension without dimension scale is no error
  H5E_BEGIN_TRY {
    if (H5DSget_num_scales(m_dataset, dim) > 0)
      H5DSiterate_scales(m_dataset, dim, nullptr, visitScale, &coordinates);
  }
  H5E_END_TRY;

  // Without coordinates, the grid starts at 0, with a distance of 1 between cells
  m_offset[dim] = coordinates.found ? coordinates.first : 0;
  if (m_size[dim] == 1)
    m_scaling[dim] = std::numeric_limits<double>::infinity();
  else if (coordinates.found)
    m_scaling[dim] = (coordinates.last - coordinates.first) / (m_size[dim] - 1);
  else
    m_scaling[dim] = 1;

  // Output C order since Level will reverse the order for the end-user
  logDebug(m_rank) << "\t dimension" << (m_dimensions - dim - 1) << ":="
                   << (coordinates.scale.empty() ? std::string("(no dimension scale)")
                                                 : coordinates.scale)
                   << (coordinates.found ? "" : "(no coordinates)");
}

void io::Hdf5Reader::close() {
  if (m_rawType >= 0)
    H5Tclose(m_rawType);
  if (m_dataset >= 0)
    H5Dclose(m_dataset);
  if (m_file >= 0)
    H5Fclose(m_file);

  m_rawType = H5I_INVALID_HID;
  m_dataset = H5I_INVALID_HID;
  m_file = H5I_INVALID_HID;
}
