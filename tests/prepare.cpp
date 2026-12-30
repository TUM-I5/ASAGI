/**
 * SPDX-License-Identifier: LGPL-3.0-or-later
 *
 * SPDX-FileCopyrightText: 2012-2015 Sebastian Rettenberger <rettenbs@in.tum.de>
 * SPDX-FileCopyrightText: 2026 SeisSol Group
 */

#include <cstdio>

#ifdef USE_NETCDF
#include <netcdf.h>
#endif // USE_NETCDF
#ifdef USE_HDF5
#include <hdf5.h>
#include <hdf5_hl.h>
#endif // USE_HDF5

#include "testdefines.h"

namespace {

/**
 * The values of the grids
 */
struct Values {
  /** 1d and pseudo 1d */
  float d1[WIDTH];

  /** 2d, also the first member of the compound */
  float d2[LENGTH][WIDTH];

  /** 2d compound */
  float compound[LENGTH][WIDTH][2];

  /** 3d */
  float d3[HEIGHT][LENGTH][WIDTH];

  /** Coordinates of the scaled 2d grid */
  float y[LENGTH];
  float x[WIDTH];

  /** Coordinates of the rectilinear 2d grid */
  float rectilinearY[LENGTH];
  float rectilinearX[WIDTH];

  Values() {
    for (unsigned int i = 0; i < WIDTH; i++) {
      d1[i] = i;
      x[i] = i * 1.0 / (WIDTH - 1);
      rectilinearX[i] = RECTILINEAR_X(i);

      for (unsigned int j = 0; j < LENGTH; j++) {
        d2[j][i] = i * LENGTH + j;
        compound[j][i][0] = i * LENGTH + j;
        compound[j][i][1] = i * LENGTH + j + 10000;

        for (unsigned int k = 0; k < HEIGHT; k++)
          d3[k][j][i] = (i * LENGTH + j) * HEIGHT + k;
      }
    }

    for (unsigned int j = 0; j < LENGTH; j++) {
      y[j] = j;
      rectilinearY[j] = RECTILINEAR_Y(j);
    }
  }
};

#ifdef USE_NETCDF
/**
 * Writes the 2d grid with coordinates
 */
void writeNetCdf2d(const char* name, const Values& values, const float* y, const float* x) {
  int file;
  int var;
  int dim[2];

  nc_create(name, NC_NETCDF4, &file);

  nc_def_dim(file, "y", LENGTH, &dim[0]);
  nc_def_dim(file, "x", WIDTH, &dim[1]);

  nc_def_var(file, "z", NC_FLOAT, 2, dim, &var);

  // Coordinate variables
  int varx, vary;
  nc_def_var(file, "y", NC_FLOAT, 1, &dim[0], &vary);
  nc_def_var(file, "x", NC_FLOAT, 1, &dim[1], &varx);

  nc_put_var_float(file, var, &values.d2[0][0]);
  nc_put_var_float(file, vary, y);
  nc_put_var_float(file, varx, x);

  nc_close(file);
}

void writeNetCdf(const Values& values) {
  int file;
  int var;
  int dim[3];

  // 1d
  nc_create(NC_1D, NC_NETCDF4, &file);

  nc_def_dim(file, "x", WIDTH, &dim[0]);

  nc_def_var(file, "z", NC_FLOAT, 1, dim, &var);

  nc_put_var_float(file, var, values.d1);

  nc_close(file);

  // pseudo 1d
  nc_create(NC_1DPSEUDO, NC_NETCDF4, &file);

  nc_def_dim(file, "y", 1, &dim[0]);
  nc_def_dim(file, "x", WIDTH, &dim[1]);

  nc_def_var(file, "z", NC_FLOAT, 2, dim, &var);

  nc_put_var_float(file, var, values.d1);

  nc_close(file);

  // 2d
  nc_create(NC_2D, NC_NETCDF4, &file);

  nc_def_dim(file, "y", LENGTH, &dim[0]);
  nc_def_dim(file, "x", WIDTH, &dim[1]);

  nc_def_var(file, "z", NC_FLOAT, 2, dim, &var);

  nc_put_var_float(file, var, &values.d2[0][0]);

  nc_close(file);

  // 2d scaled and rectilinear
  writeNetCdf2d(NC_2DSCALE, values, values.y, values.x);
  writeNetCdf2d(NC_2DRECTILINEAR, values, values.rectilinearY, values.rectilinearX);

  // 2d compound
  nc_create(NC_2DCOMPOUND, NC_NETCDF4, &file);

  nc_def_dim(file, "y", LENGTH, &dim[0]);
  nc_def_dim(file, "x", WIDTH, &dim[1]);

  int type;
  nc_def_compound(file, 2 * sizeof(float), "compound", &type);
  nc_insert_compound(file, type, "a", 0, NC_FLOAT);
  nc_insert_compound(file, type, "b", sizeof(float), NC_FLOAT);

  nc_def_var(file, "z", type, 2, dim, &var);

  nc_put_var(file, var, values.compound);

  nc_close(file);

  // 3d
  nc_create(NC_3D, NC_NETCDF4, &file);

  nc_def_dim(file, "t", HEIGHT, &dim[0]); // can't set this to z ...
  nc_def_dim(file, "y", LENGTH, &dim[1]);
  nc_def_dim(file, "x", WIDTH, &dim[2]);

  nc_def_var(file, "z", NC_FLOAT, 3, dim, &var);

  nc_put_var_float(file, var, &values.d3[0][0][0]);

  nc_close(file);

  // 2d, in a variable with the name of a dimension
  nc_create(NC_2DNONCOORD, NC_NETCDF4, &file);

  nc_def_dim(file, "y", LENGTH, &dim[0]);
  nc_def_dim(file, "x", WIDTH, &dim[1]);

  nc_def_var(file, "x", NC_FLOAT, 2, dim, &var);

  nc_put_var_float(file, var, &values.d2[0][0]);

  nc_close(file);

  // 1d in the classic format
  nc_create(NC_CLASSIC1D, NC_CLOBBER, &file);

  nc_def_dim(file, "x", WIDTH, &dim[0]);

  nc_def_var(file, "z", NC_FLOAT, 1, dim, &var);

  nc_enddef(file);

  nc_put_var_float(file, var, values.d1);

  nc_close(file);
}
#endif // USE_NETCDF

#ifdef USE_HDF5
/**
 * Creates a dataset of floats
 *
 * @param data The values, or <code>nullptr</code> to leave the dataset empty
 */
hid_t createFloats(hid_t file, const char* name, int rank, const hsize_t* size, const void* data) {
  hid_t space = H5Screate_simple(rank, size, nullptr);
  hid_t dataset =
      H5Dcreate2(file, name, H5T_IEEE_F32LE, space, H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT);
  if (data != nullptr)
    H5Dwrite(dataset, H5T_NATIVE_FLOAT, H5S_ALL, H5S_ALL, H5P_DEFAULT, data);
  H5Sclose(space);
  return dataset;
}

/**
 * Attaches a dimension to a dataset
 *
 * In the layout of netCDF-4, every dimension has a dimension scale; the scale
 * of a dimension without coordinates has the name netCDF-4 gives it. Otherwise,
 * only dimensions with coordinates have a dimension scale.
 *
 * @param coordinates The coordinates, or <code>nullptr</code> for none
 */
void attachDimension(hid_t file,
                     hid_t dataset,
                     unsigned int dim,
                     const char* name,
                     hsize_t size,
                     const float* coordinates,
                     bool netcdfLayout) {
  if (coordinates == nullptr && !netcdfLayout)
    return;

  hid_t scale = createFloats(file, name, 1, &size, coordinates);
  if (coordinates != nullptr) {
    H5DSset_scale(scale, name);
  } else {
    char scaleName[80];
    std::snprintf(scaleName,
                  sizeof(scaleName),
                  "This is a netCDF dimension but not a netCDF variable.%10d",
                  static_cast<int>(size));
    H5DSset_scale(scale, scaleName);
  }
  H5DSattach_scale(dataset, scale, dim);
  H5Dclose(scale);
}

/**
 * The names of the files written with HDF5
 */
struct Hdf5Files {
  const char* d1;
  const char* d1pseudo;
  const char* d2;
  const char* d2scale;
  const char* d2rectilinear;
  const char* d2compound;
  const char* d3;
  const char* d2noncoord;
};

/**
 * Writes the grids with HDF5
 *
 * @param netcdfLayout Lay out the dimensions as netCDF-4 does
 */
void writeHdf5(const Values& values, const Hdf5Files& files, bool netcdfLayout) {
  hid_t file;
  hid_t dataset;

  // 1d
  file = H5Fcreate(files.d1, H5F_ACC_TRUNC, H5P_DEFAULT, H5P_DEFAULT);
  const hsize_t size1d[] = {WIDTH};
  dataset = createFloats(file, "z", 1, size1d, values.d1);
  attachDimension(file, dataset, 0, "x", WIDTH, nullptr, netcdfLayout);
  H5Dclose(dataset);
  H5Fclose(file);

  // pseudo 1d
  file = H5Fcreate(files.d1pseudo, H5F_ACC_TRUNC, H5P_DEFAULT, H5P_DEFAULT);
  const hsize_t size1dpseudo[] = {1, WIDTH};
  dataset = createFloats(file, "z", 2, size1dpseudo, values.d1);
  attachDimension(file, dataset, 0, "y", 1, nullptr, netcdfLayout);
  attachDimension(file, dataset, 1, "x", WIDTH, nullptr, netcdfLayout);
  H5Dclose(dataset);
  H5Fclose(file);

  // 2d
  file = H5Fcreate(files.d2, H5F_ACC_TRUNC, H5P_DEFAULT, H5P_DEFAULT);
  const hsize_t size2d[] = {LENGTH, WIDTH};
  dataset = createFloats(file, "z", 2, size2d, values.d2);
  attachDimension(file, dataset, 0, "y", LENGTH, nullptr, netcdfLayout);
  attachDimension(file, dataset, 1, "x", WIDTH, nullptr, netcdfLayout);
  H5Dclose(dataset);
  H5Fclose(file);

  // 2d scaled
  file = H5Fcreate(files.d2scale, H5F_ACC_TRUNC, H5P_DEFAULT, H5P_DEFAULT);
  dataset = createFloats(file, "z", 2, size2d, values.d2);
  attachDimension(file, dataset, 0, "y", LENGTH, values.y, netcdfLayout);
  attachDimension(file, dataset, 1, "x", WIDTH, values.x, netcdfLayout);
  H5Dclose(dataset);
  H5Fclose(file);

  // 2d rectilinear
  file = H5Fcreate(files.d2rectilinear, H5F_ACC_TRUNC, H5P_DEFAULT, H5P_DEFAULT);
  dataset = createFloats(file, "z", 2, size2d, values.d2);
  attachDimension(file, dataset, 0, "y", LENGTH, values.rectilinearY, netcdfLayout);
  attachDimension(file, dataset, 1, "x", WIDTH, values.rectilinearX, netcdfLayout);
  H5Dclose(dataset);
  H5Fclose(file);

  // 2d compound
  file = H5Fcreate(files.d2compound, H5F_ACC_TRUNC, H5P_DEFAULT, H5P_DEFAULT);
  hid_t type = H5Tcreate(H5T_COMPOUND, 2 * sizeof(float));
  H5Tinsert(type, "a", 0, H5T_NATIVE_FLOAT);
  H5Tinsert(type, "b", sizeof(float), H5T_NATIVE_FLOAT);
  // netCDF-4 keeps user-defined types as named types
  H5Tcommit2(file, "compound", type, H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT);
  hid_t space = H5Screate_simple(2, size2d, nullptr);
  dataset = H5Dcreate2(file, "z", type, space, H5P_DEFAULT, H5P_DEFAULT, H5P_DEFAULT);
  H5Dwrite(dataset, type, H5S_ALL, H5S_ALL, H5P_DEFAULT, values.compound);
  attachDimension(file, dataset, 0, "y", LENGTH, nullptr, netcdfLayout);
  attachDimension(file, dataset, 1, "x", WIDTH, nullptr, netcdfLayout);
  H5Sclose(space);
  H5Dclose(dataset);
  H5Tclose(type);
  H5Fclose(file);

  // 3d
  file = H5Fcreate(files.d3, H5F_ACC_TRUNC, H5P_DEFAULT, H5P_DEFAULT);
  const hsize_t size3d[] = {HEIGHT, LENGTH, WIDTH};
  dataset = createFloats(file, "z", 3, size3d, values.d3);
  attachDimension(file, dataset, 0, "t", HEIGHT, nullptr, netcdfLayout);
  attachDimension(file, dataset, 1, "y", LENGTH, nullptr, netcdfLayout);
  attachDimension(file, dataset, 2, "x", WIDTH, nullptr, netcdfLayout);
  H5Dclose(dataset);
  H5Fclose(file);

  // 2d, in a variable with the name of a dimension, which netCDF-4 stores
  // under another name
  if (files.d2noncoord != nullptr) {
    file = H5Fcreate(files.d2noncoord, H5F_ACC_TRUNC, H5P_DEFAULT, H5P_DEFAULT);
    dataset = createFloats(file, "_nc4_non_coord_x", 2, size2d, values.d2);
    attachDimension(file, dataset, 0, "y", LENGTH, nullptr, true);
    attachDimension(file, dataset, 1, "x", WIDTH, nullptr, true);
    H5Dclose(dataset);
    H5Fclose(file);
  }
}
#endif // USE_HDF5

} // namespace

int main() {
  static const Values values;

  // Create the nc files
#ifdef USE_NETCDF
  writeNetCdf(values);
#else  // USE_NETCDF
  writeHdf5(values,
            {NC_1D,
             NC_1DPSEUDO,
             NC_2D,
             NC_2DSCALE,
             NC_2DRECTILINEAR,
             NC_2DCOMPOUND,
             NC_3D,
             NC_2DNONCOORD},
            true);

  // Without NetCDF, files in a classic format are only recognized by how
  // they start
  std::FILE* classic = std::fopen(NC_CLASSIC1D, "wb");
  std::fputs("CDF\x01", classic);
  std::fclose(classic);
#endif // USE_NETCDF

  // Create HDF5 files that do not follow netCDF-4
#ifdef USE_HDF5
  writeHdf5(
      values,
      {H5_1D, H5_1DPSEUDO, H5_2D, H5_2DSCALE, H5_2DRECTILINEAR, H5_2DCOMPOUND, H5_3D, nullptr},
      false);
#endif // USE_HDF5

  return 0;
}
