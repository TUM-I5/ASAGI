/**
 * SPDX-License-Identifier: LGPL-3.0-or-later
 *
 * SPDX-FileCopyrightText: 2026 SeisSol Group
 */

#include "reader.h"

#include <cstring>
#include <fstream>

#include "utils/logger.h"

#ifdef USE_HDF5
#include "hdf5reader.h"
#endif // USE_HDF5
#ifdef USE_NETCDF
#include "netcdfreader.h"
#endif // USE_NETCDF

namespace {

/**
 * Opens the variable with a reader of type R
 */
template <class R>
asagi::Grid::Error
    tryReader(const char* filename, const char* varname, int rank, io::Reader*& reader) {
  io::Reader* candidate = new R(filename, rank);
  asagi::Grid::Error err = candidate->open(varname);
  if (err == asagi::Grid::SUCCESS)
    reader = candidate;
  else
    delete candidate;
  return err;
}

#ifndef USE_NETCDF
/**
 * @return True if the file starts like a netCDF file in a classic format
 *  (CDF-1, CDF-2 or CDF-5), which is no HDF5 file
 */
bool isClassicNetCdf(const char* filename) {
  char magic[4] = {};
  std::ifstream file(filename, std::ios::binary);
  file.read(magic, sizeof(magic));
  return file && std::memcmp(magic, "CDF", 3) == 0 &&
         (magic[3] == '\x01' || magic[3] == '\x02' || magic[3] == '\x05');
}
#endif // USE_NETCDF

} // namespace

asagi::Grid::Error
    io::openReader(const char* filename, const char* varname, int rank, Reader*& reader) {
  reader = nullptr;

  // Each reader that cannot open the file passes it on to the next one. HDF5
  // comes first, since it loads netCDF-4 files several times faster than
  // NetCDF.
  asagi::Grid::Error err = asagi::Grid::NOT_OPEN;
#ifdef USE_HDF5
  err = tryReader<Hdf5Reader>(filename, varname, rank, reader);
  if (err != asagi::Grid::NOT_OPEN)
    return err;
#endif // USE_HDF5
#ifdef USE_NETCDF
  err = tryReader<NetCdfReader>(filename, varname, rank, reader);
  if (err != asagi::Grid::NOT_OPEN)
    return err;
#else  // USE_NETCDF
  if (isClassicNetCdf(filename))
    logWarning(rank) << "ASAGI:" << filename
                     << "is a netCDF file in a classic format, which ASAGI reads with NetCDF "
                        "only. Convert it to netCDF-4 (e.g. with \"nccopy -k nc4\").";
#endif // USE_NETCDF

  return err;
}

threads::Mutex io::Reader::libraryLock;
