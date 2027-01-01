# SPDX-License-Identifier: LGPL-3.0-or-later
#
# SPDX-FileCopyrightText: 2026 SeisSol Group

# Another project that uses ASAGI: as a part of itself if it gets the path of
# the sources, and installed otherwise

cmake_minimum_required( VERSION 3.14 )

project( Consumer LANGUAGES C CXX )

if( CONSUMER_ASAGI_SOURCES )
	add_subdirectory( ${CONSUMER_ASAGI_SOURCES} asagi )
else()
	find_package( asagi REQUIRED )
endif()

add_executable( consumer consumer.cpp )
target_link_libraries( consumer asagi::asagi )
