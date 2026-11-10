# SPDX-License-Identifier: LGPL-3.0-or-later
# 
# SPDX-FileCopyrightText: 2015 Sebastian Rettenberger <rettenbs@in.tum.de>

##### Files #####
set( ioSources
	reader.cpp )
if( NETCDF )
	list( APPEND ioSources netcdfreader.cpp )
endif( NETCDF )
if( HDF5 )
	list( APPEND ioSources hdf5reader.cpp )
endif( HDF5 )

##### Add to library #####
add_sources( ${ioSources} )
