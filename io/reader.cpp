/**
 * SPDX-License-Identifier: LGPL-3.0-or-later
 *
 * SPDX-FileCopyrightText: 2026 SeisSol Group
 */

#include "reader.h"

#include "netcdfreader.h"

asagi::Grid::Error
    io::openReader(const char* filename, const char* varname, int rank, Reader*& reader) {
  reader = nullptr;

  Reader* netcdf = new NetCdfReader(filename, rank);
  asagi::Grid::Error err = netcdf->open(varname);
  if (err != asagi::Grid::SUCCESS) {
    delete netcdf;
    return err;
  }

  reader = netcdf;
  return asagi::Grid::SUCCESS;
}

threads::Mutex io::Reader::libraryLock;
