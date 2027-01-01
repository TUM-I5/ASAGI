/**
 * SPDX-License-Identifier: LGPL-3.0-or-later
 *
 * SPDX-FileCopyrightText: 2015 Sebastian Rettenberger <rettenbs@in.tum.de>
 */

#ifndef TESTS_TESTDEFINES_H
#define TESTS_TESTDEFINES_H

#define NC_1D "1dgrid.nc"
#define NC_1DPSEUDO "1dpseudogrid.nc"
#define NC_2D "2dgrid.nc"
#define NC_2DSCALE "2dgridscale.nc"
#define NC_2DRECTILINEAR "2dgridrectilinear.nc"
#define NC_2DCOMPOUND "2dgridcompound.nc"
#define NC_3D "3dgrid.nc"
#define NC_CLASSIC1D "1dgridclassic.nc"
#define NC_2DNONCOORD "2dgridnoncoord.nc"
#define NC_PERFTEST NC_2D

#define H5_1D "1dgrid.h5"
#define H5_1DPSEUDO "1dpseudogrid.h5"
#define H5_2D "2dgrid.h5"
#define H5_2DSCALE "2dgridscale.h5"
#define H5_2DRECTILINEAR "2dgridrectilinear.h5"
#define H5_2DCOMPOUND "2dgridcompound.h5"
#define H5_3D "3dgrid.h5"

#define WIDTH 70
#define LENGTH 70
#define HEIGHT 70

/** Coordinates of the rectilinear grid, with different distances; those of y descend */
#define RECTILINEAR_X(i) ((i) * (i) / 4.0 + (i))
#define RECTILINEAR_Y(j) (100.0 - 3.0 * RECTILINEAR_X(j))

#endif // TESTS_TESTDEFINES_H
