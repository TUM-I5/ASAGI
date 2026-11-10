# SPDX-License-Identifier: LGPL-3.0-or-later
# 
# SPDX-FileCopyrightText: 2015 Sebastian Rettenberger <rettenbs@in.tum.de>

unittest_add_test( IOReaderTest readertest.h YES )
if( NETCDF )
    unittest_add_test( IONetCdfReaderTest netcdfreadertest.h YES )
endif( NETCDF )
if( HDF5 )
    unittest_add_test( IOHdf5ReaderTest hdf5readertest.h YES )
endif( HDF5 )
if( NETCDF AND HDF5 )
    unittest_add_test( IOReaderAgreementTest readeragreementtest.h YES )
endif()
