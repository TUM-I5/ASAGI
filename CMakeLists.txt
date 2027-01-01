# SPDX-License-Identifier: LGPL-3.0-or-later
# 
# SPDX-FileCopyrightText: 2015 Sebastian Rettenberger <rettenbs@in.tum.de>

cmake_minimum_required( VERSION 3.14 )

# ASAGI
project( ASAGI )

include(CMakePackageConfigHelpers)

set( ASAGI_VERSION_MAJOR 1 )
set( ASAGI_VERSION_MINOR 0 )
set( ASAGI_VERSION_PATCH 1 )

# Whether ASAGI is built on its own, or as a part of another project (with add_subdirectory). A part
# leaves the build type, the documentation, and the packages to the project, and is not installed
# unless the project asks for it.
if( CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR )
	set( asagiTopLevel ON )
else()
	set( asagiTopLevel OFF )
endif()

##### User configuration #####
option( SHARED_LIB "Compile the shared library" OFF )
option( STATIC_LIB "Compile the static library" ON )
option( FORTRAN_SUPPORT "Enable Fortran support" ON )
set( MAX_DIMENSIONS 4 CACHE STRING "Maximum number of dimension supported" )
option( MPI3 "Enable MPI-3 implementations" ON )
option( THREADSAFE "Enable support for multiple threads on each node" ON )
option( THREADSAFE_COUNTER "Make access counters thread-safe" OFF )
option( THREADSAFE_MPI "Make MPI calls thread-safe (required for non thread-safe MPI libraries)" ON )
option( NOMPI "Compile without MPI" OFF )
option( NONUMA "Compile without NUMA support" OFF )
option( NETCDF "Read files with NetCDF (netCDF classic and netCDF-4 files)" ON )
option( HDF5 "Read files with HDF5 (HDF5 and netCDF-4 files)" ON )
option( TESTS "Enable tests" OFF )
option( EXAMPLES "Compile examples" OFF )
option( ROUND_ROBIN "Distribute blocks round robin on nodes" ON )
option( DEBUG_NUMA "Overrides CPU NUMA information (each core gets its own NUMA domain)" OFF )
option( ASAGI_INSTALL "Install ASAGI" ${asagiTopLevel} )

##### Default build type #####
if( asagiTopLevel AND NOT CMAKE_BUILD_TYPE )
	set( CMAKE_BUILD_TYPE "Release" CACHE STRING
		"Choose the type of build, options are: Debug Release" FORCE )
endif()

##### Macros #####
# Add sources in subdirectories
macro( add_sources )
    file( RELATIVE_PATH _relPath "${PROJECT_SOURCE_DIR}" "${CMAKE_CURRENT_SOURCE_DIR}" )
    foreach( _src ${ARGN} )
        if( _relPath )
            list( APPEND SRCS "${_relPath}/${_src}" )
        else( _relPath )
            list( APPEND SRCS "${_src}" )
        endif( _relPath )
    endforeach()
    
    if( _relPath )
        # propagate SRCS to parent directory
        set( LibSources ${LibSources} ${SRCS} PARENT_SCOPE )
    else( _relPath )
        set( LibSources ${LibSources} ${SRCS} )
    endif( _relPath )
endmacro( add_sources )

# Link static and shared library
macro( lib_link_libraries lib )
    # Link shared lib
    if( SHARED_LIB )
        target_link_libraries( ${lib} ${ARGN} )
    endif( SHARED_LIB )
    
    # Link static lib
    if( STATIC_LIB )
        target_link_libraries( ${lib}-static ${ARGN} )
    endif( STATIC_LIB )
endmacro( lib_link_libraries )

##### Files #####
# Lib Sources
set( mainSources
	asagi.cpp
	asagi_f90.cpp )

##### Other configuration #####
# Additional cmake modules
set( CMAKE_MODULE_PATH
	${PROJECT_SOURCE_DIR}/CMake/Modules/
	${CMAKE_MODULE_PATH} )
	
# Configure debugger
set_property(DIRECTORY PROPERTY COMPILE_DEFINITIONS "DEBUG_PREFIX=\"${PROJECT_NAME} %a %b %d %X\"")
set( CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -DDEBUG_LEVEL=0" )

# Enable warnings
add_definitions( -Wall )

# Order include path (solves issues for developers when asagi.{h,inc}
# is already installed)
set( CMAKE_INCLUDE_DIRECTORIES_PROJECT_BEFORE ON )

# Set c++11 standard
set( CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++17" )

# Enable fortran
if( FORTRAN_SUPPORT )
	# Call this before searching for mpi
	enable_language( Fortran )
endif()

add_definitions( -DMAX_DIMENSIONS=${MAX_DIMENSIONS} )

# Thread safe?
if( THREADSAFE )
	add_definitions( -DTHREADSAFE )
endif()

# Thead safe counters?
if( THREADSAFE_COUNTER )
    add_definitions( -DTHREADSAFE_COUNTER )
endif()

# Use MPI
set( asagiInterfaceLibs "" )
if( NOMPI )
	add_definitions( -DASAGI_NOMPI )
else( NOMPI )
	# Find MPI
    find_package( MPI COMPONENTS C REQUIRED )
    # asagi.h includes mpi.h, so MPI is part of the interface. In C++, mpi.h may declare the
    # C++ bindings, which MPI::MPI_CXX links; a project that compiles C only has MPI::MPI_C.
    set( asagiInterfaceLibs
        "$<IF:$<TARGET_EXISTS:MPI::MPI_CXX>,MPI::MPI_CXX,$<TARGET_NAME_IF_EXISTS:MPI::MPI_C>>" )
	
	# Do not include OpenMPI C++ Bindings
	add_definitions( -DOMPI_SKIP_MPICXX )
	
	if( MPI3 )
	    add_definitions( -DUSE_MPI3 )
	endif( MPI3 )
endif( NOMPI )

# Find pthread
if( NONUMA )
    add_definitions( -DASAGI_NONUMA )
    find_package( Threads )
else( NONUMA )
    find_package( Threads REQUIRED )
    find_package( NUMA REQUIRED )
    include_directories( SYSTEM ${NUMA_INCLUDE_DIR} )
endif( NONUMA )
if( THREADS_FOUND )
    add_definitions( -DUSE_PTHREAD )
endif( THREADS_FOUND )

# Thread safe MPI?
if( THREADSAFE_MPI )
    add_definitions( -DTHREADSAFE_MPI )
endif( THREADSAFE_MPI )

# Round robin
if( ROUND_ROBIN )
	add_definitions( -DROUND_ROBIN )
endif( ROUND_ROBIN )

# Debug NUMA
if( DEBUG_NUMA )
    add_definitions( -DDEBUG_NUMA )
endif( DEBUG_NUMA )

# Libraries the ASAGI sources use; they stay out of the interface of the libraries
set( asagiLibs "" )

# Libraries to read files with
if( NOT NETCDF AND NOT HDF5 )
    message( FATAL_ERROR "ASAGI reads files with NetCDF or HDF5; enable NETCDF, HDF5 or both." )
endif()
if( NETCDF )
    find_package( NetCDF )
    if( NOT NetCDF_FOUND )
        message( FATAL_ERROR "NetCDF was not found. Add its prefix to CMAKE_PREFIX_PATH, or set "
            "NETCDF=OFF to read files with HDF5 only." )
    endif()
    add_definitions( -DUSE_NETCDF )
    list( APPEND asagiLibs NetCDF::NetCDF )
endif( NETCDF )
if( HDF5 )
    # The high-level library has the dimension scales, which hold the coordinates
    find_package( HDF5 COMPONENTS C HL )
    if( NOT HDF5_FOUND )
        message( FATAL_ERROR "HDF5 with its high-level library was not found. Add its prefix to "
            "CMAKE_PREFIX_PATH, or set HDF5=OFF to read files with NetCDF only." )
    endif()
    add_definitions( -DUSE_HDF5 ${HDF5_DEFINITIONS} )
    include_directories( SYSTEM ${HDF5_INCLUDE_DIRS} )
    list( APPEND asagiLibs ${HDF5_C_HL_LIBRARIES} ${HDF5_C_LIBRARIES} )
    if( NOMPI AND HDF5_IS_PARALLEL )
        # hdf5.h of a parallel HDF5 includes mpi.h
        find_package( MPI COMPONENTS C REQUIRED )
        include_directories( SYSTEM ${MPI_C_INCLUDE_DIRS} )
        list( APPEND asagiLibs ${MPI_C_LIBRARIES} )
    endif()
endif( HDF5 )

# Add library include files for all exectuables
include_directories( ${PROJECT_SOURCE_DIR}/include )

# For sub directories
include_directories( ${PROJECT_SOURCE_DIR} )

# Utils
include_directories( ${PROJECT_SOURCE_DIR}/submodules )

# Add sources in subdirectories
add_subdirectory( allocator )
add_subdirectory( cache )
add_subdirectory( fortran )
add_subdirectory( grid )
add_subdirectory( io )
add_subdirectory( perf )
add_subdirectory( magic )
if( NOT NOMPI )
	add_subdirectory( mpi )
endif( NOT NOMPI )
add_subdirectory( numa )
add_subdirectory( threads )
add_subdirectory( transfer )
add_subdirectory( types )

# Add sources
add_sources( ${mainSources} )

if( THREADS_FOUND )
    set( asagiLibs ${asagiLibs} ${CMAKE_THREAD_LIBS_INIT} )
endif( THREADS_FOUND )
if( NOT NONUMA )
    set( asagiLibs ${asagiLibs} ${NUMA_LIBRARY} )
endif( NOT NONUMA )

# Set rpath
# use, i.e. don't skip the full RPATH for the build tree
SET(CMAKE_SKIP_BUILD_RPATH  FALSE)
# when building, don't use the install RPATH already
# (but later on when installing)
SET(CMAKE_BUILD_WITH_INSTALL_RPATH FALSE) 
# the RPATH to be used when installing, but only if it's not a system directory
LIST(FIND CMAKE_PLATFORM_IMPLICIT_LINK_DIRECTORIES "${CMAKE_INSTALL_PREFIX}/lib" isSystemDir)
IF("${isSystemDir}" STREQUAL "-1")
   SET(CMAKE_INSTALL_RPATH "${CMAKE_INSTALL_PREFIX}/lib")
ENDIF("${isSystemDir}" STREQUAL "-1")
# add the automatically determined parts of the RPATH
# which point to directories outside the build tree to the install RPATH
SET(CMAKE_INSTALL_RPATH_USE_LINK_PATH TRUE)

##### Libraries #####
# Set name for the library file
if( NOMPI )
    set( asagiOutputName "asagi_nompi" )
else( NOMPI )
    set( asagiOutputName "asagi" )
endif( NOMPI )

# Libraries (static and shared)
if( SHARED_LIB )
    add_library( asagi-shared SHARED ${LibSources} )
    target_link_libraries( asagi-shared PUBLIC ${asagiInterfaceLibs} PRIVATE ${asagiLibs} )
    target_include_directories( asagi-shared PUBLIC
        $<INSTALL_INTERFACE:include>
        $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include> )
    if( NOMPI )
        target_compile_definitions( asagi-shared INTERFACE ASAGI_NOMPI )
    endif( NOMPI )
    set(asagiTarget asagi-shared)
    set_target_properties( asagi-shared
        PROPERTIES OUTPUT_NAME ${asagiOutputName}
        VERSION ${ASAGI_VERSION_MAJOR}.${ASAGI_VERSION_MINOR}.${ASAGI_VERSION_PATCH}
        SOVERSION ${ASAGI_VERSION_MAJOR} )
endif( SHARED_LIB )
if( STATIC_LIB )
    add_library( asagi-static STATIC ${LibSources} )
    # The export of a static library keeps the private libraries for the final link
    target_link_libraries( asagi-static PUBLIC ${asagiInterfaceLibs} PRIVATE ${asagiLibs} )
    target_include_directories( asagi-static PUBLIC
        $<INSTALL_INTERFACE:include>
        $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include> )
    if( NOMPI )
        target_compile_definitions( asagi-static INTERFACE ASAGI_NOMPI )
    endif( NOMPI )
    set(asagiTarget asagi-static)
    set_target_properties( asagi-static
        PROPERTIES OUTPUT_NAME ${asagiOutputName}
        VERSION ${ASAGI_VERSION_MAJOR}.${ASAGI_VERSION_MINOR}.${ASAGI_VERSION_PATCH}
        SOVERSION ${ASAGI_VERSION_MAJOR} )
endif( STATIC_LIB )

# The name under which the package config gives the library to other projects
add_library( asagi::asagi ALIAS ${asagiTarget} )

##### Excecutables #####
# Tests
if( TESTS )
	enable_testing()
	add_subdirectory( tests )
endif( TESTS )

# Examples (only with MPI)
if( NOT NOMPI )
	if( EXAMPLES )
		# Add examples
		add_subdirectory( examples )
	endif( EXAMPLES )
endif( NOT NOMPI )

##### Documentation #####
# Documentation and examples included in the doc 
if( asagiTopLevel )
	add_subdirectory( documentation )
endif( asagiTopLevel )

##### pkg-config #####
if( ASAGI_INSTALL )
	find_package( PkgConfig )
endif( ASAGI_INSTALL )
if( ASAGI_INSTALL AND PKG_CONFIG_FOUND )
    # Detect private libs and directories

    set( _PKG_CONFIG_PROJECT_NAME ${PROJECT_NAME} )
    set( _PKG_CONFIG_DESCRIPTION "a pArallel Server for Adaptive GeoInformation" )
    set( _PKG_CONFIG_URL "https://github.com/TUM-I5/ASAGI" )
    set( _PKG_CONFIG_VERSION ${ASAGI_VERSION_MAJOR}.${ASAGI_VERSION_MINOR}.${ASAGI_VERSION_PATCH} )
    
    set( _PKG_CONFIG_PREFIX ${CMAKE_INSTALL_PREFIX} )
    set( _PKG_CONFIG_LIBDIR "\${prefix}/lib" )
    set( _PKG_CONFIG_INCLUDEDIR "\${prefix}/include" )

    set( _PKG_CONFIG_REQUIRES "" )
    set( _PKG_CONFIG_REQUIRES_PRIVATE "" )
    if( NETCDF )
        set( _PKG_CONFIG_REQUIRES_PRIVATE "netcdf" )
    endif( NETCDF )
    set( _PKG_CONFIG_CONFLICTS "" )
    set( _PKG_CONFIG_LIBS "${CMAKE_LIBRARY_PATH_FLAG}\${libdir} ${CMAKE_LINK_LIBRARY_FLAG}${asagiOutputName}" )

    if( NOT NONUMA )
        set( _PKG_CONFIG_LIBS "${_PKG_CONFIG_LIBS} ${NUMA_LIBRARY}" )
    endif( NOT NONUMA )
    set( _PKG_CONFIG_LIBS_PRIVATE "" )
    if( HDF5 )
        # pkg-config takes libraries given by path
        foreach( _lib ${HDF5_C_HL_LIBRARIES} ${HDF5_C_LIBRARIES} )
            if( IS_ABSOLUTE "${_lib}" )
                string( APPEND _PKG_CONFIG_LIBS_PRIVATE " ${_lib}" )
            endif()
        endforeach()
    endif( HDF5 )
    if( THREADS_FOUND )
        string( APPEND _PKG_CONFIG_LIBS_PRIVATE " ${CMAKE_THREAD_LIBS_INIT}" )
    endif( THREADS_FOUND )
    string( STRIP "${_PKG_CONFIG_LIBS_PRIVATE}" _PKG_CONFIG_LIBS_PRIVATE )
    set( _PKG_CONFIG_CFLAGS "-I\${includedir}" )

    # Where to install the pkg-config file?
    set( _PKG_CONFIG_DIR ${CMAKE_INSTALL_PREFIX}/lib/pkgconfig )
    
    # Configure the pkgconfig file
    string( TOLOWER "${asagiOutputName}.pc" _PKG_FILENAME )
    configure_file( CMake/pkg-config.pc.in ${_PKG_FILENAME} )
    
    # Install the pkg file
    install( FILES ${CMAKE_CURRENT_BINARY_DIR}/${_PKG_FILENAME}	DESTINATION lib/pkgconfig )
endif()

##### Installation #####
if( NOT ASAGI_INSTALL )
    return()
endif( NOT ASAGI_INSTALL )

include(GNUInstallDirs)

set(CONFIG_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/asagi)

if( SHARED_LIB )
    install( TARGETS asagi-shared
        EXPORT asagi-shared-targets 
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR} )
    install(FILES include/asagi.h include/asagi.f90
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR} )
    install(EXPORT asagi-shared-targets
        FILE asagiSharedTargets.cmake
        NAMESPACE asagi::
        DESTINATION ${CONFIG_DESTINATION}
    )
endif()
if( STATIC_LIB )
    install( TARGETS asagi-static
        EXPORT asagi-static-targets
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR} )
    install(FILES include/asagi.h include/asagi.f90
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR} )
    install(EXPORT asagi-static-targets
        FILE asagiStaticTargets.cmake
        NAMESPACE asagi::
        DESTINATION ${CONFIG_DESTINATION}
    )
endif()

write_basic_package_version_file(
        "${CMAKE_CURRENT_BINARY_DIR}/asagiConfigVersion.cmake"
        VERSION ${ASAGI_VERSION_MAJOR}.${ASAGI_VERSION_MINOR}.${ASAGI_VERSION_PATCH}
        COMPATIBILITY SameMajorVersion
)
# Replace variables in script
# Note: Configure file also replaces @PACKAGE_INIT@, we don't want that
set(PACKAGE_INIT_OLD "${PACKAGE_INIT}")
set(PACKAGE_INIT "@PACKAGE_INIT@")
configure_file(CMake/asagiConfig.cmake.in CMake/asagiConfig.cmake @ONLY)
set(PACKAGE_INIT "${PACKAGE_INIT_OLD}")
unset(PACKAGE_INIT_OLD)

configure_package_config_file(
    "${CMAKE_CURRENT_BINARY_DIR}/CMake/asagiConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/asagiConfig.cmake"
    INSTALL_DESTINATION ${CONFIG_DESTINATION}
)
install(
    FILES
        "${CMAKE_CURRENT_BINARY_DIR}/asagiConfig.cmake"
        "${CMAKE_CURRENT_BINARY_DIR}/asagiConfigVersion.cmake"
    DESTINATION ${CONFIG_DESTINATION}
)
if( STATIC_LIB AND NETCDF )
    # The package config finds the libraries of the static library with these modules
    install( FILES CMake/Modules/FindNetCDF.cmake DESTINATION ${CONFIG_DESTINATION}/modules )
endif()

##### Packaging #####
if( NOT asagiTopLevel )
    return()
endif( NOT asagiTopLevel )

include( InstallRequiredSystemLibraries )

SET(CPACK_PACKAGE_DESCRIPTION_SUMMARY ${CMAKE_PROJECT_NAME})
SET(CPACK_PACKAGE_VENDOR "Sebastian Rettenberger")
SET(CPACK_PACKAGE_DESCRIPTION_FILE "${CMAKE_CURRENT_SOURCE_DIR}/README.md")
SET(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/COPYING")
SET(CPACK_PACKAGE_VERSION_MAJOR ${ASAGI_VERSION_MAJOR})
SET(CPACK_PACKAGE_VERSION_MINOR ${ASAGI_VERSION_MINOR})
SET(CPACK_PACKAGE_VERSION_PATCH ${ASAGI_VERSION_PATCH})
set(CPACK_SOURCE_IGNORE_FILES
	"\\\\.git/"
	"\\\\.kdev4"
	"~$"
	"/preprocess/"
	"/test_progs/"
)

SET(CPACK_PACKAGE_INSTALL_DIRECTORY "CMake ${CMake_VERSION_MAJOR}.${CMake_VERSION_MINOR}")
include( CPack )
