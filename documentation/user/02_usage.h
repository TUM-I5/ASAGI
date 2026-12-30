/**
 * SPDX-License-Identifier: LGPL-3.0-or-later
 *
 * SPDX-FileCopyrightText: 2015 Sebastian Rettenberger <rettenbs@in.tum.de>
 *
 * @page usage Using ASAGI
 *
 * @section minexamples Minimal examples
 *
 * These are minimal C, C++ and Fortran examples that load a 2-dimensional grid
 * and print the value at (0,0). In each case the grid contains floating point
 * values.
 *
 * C example:
 * @include minimal.c
 *
 * C++ example:
 * @include minimal.cpp
 *
 * Fortran example:
 * @include minimal.f90
 *
 * @section gridtypes Grid types
 *
 * ASAGI distinguishes between three different grid types:
 * @li <b>FULL</b> The whole grid will be loaded during the initialization. The
 *  file is not accessed during runtime. (default)
 * @li <b>CACHE</b> ASAGI is used as a cache. After initialization, the cache
 *  will be empty. Each access to an element, will put the corresponding block
 *  into the cache for later usage.
 * @li <b>PASS-THROUGH</b> ASAGI will pass each access to the underlying file
 *  system without any caching, etc.
 *
 * Full storage does not automatically mean, that the full grid is stored on
 * every CPU. If {@link asagi::Grid::setComm()} and/or
 * {@link asagi::Grid::setThreads()} are called, the initial grid will be
 * distributed among all nodes resp. CPUs.
 * If the cache-grid is used and {@link asagi::Grid::setThreads()} and/or
 * {@link asagi::Grid::setComm()} are set, ASAGI will copy the data from
 * other NUMA domains and/or other MPI processes. Only if it is not available
 * in another cache, the data will be fetched from the file.
 *
 * @section Dimensions
 *
 * ASAGI supports grids with up to <code>MAX_DIMENSIONS</code> dimensions.
 * (<code>MAX_DIMENSIONS</code> is 4 by default, but can be changed during
 * compilation of ASAGI.) The number of actual dimensions in the grid
 * cannot be specified by calling an ASAGI function but depends on the netCDF
 * input file.
 *
 * @remark The order in the dimension in the netCDF file is in Fortran style
 * (column-major, see @ref netcdffiles) but the ASAGI interface uses C/C++
 * ordering (row-major).
 *
 * @section lod Level of detail
 *
 * A grid can have multiple resolutions. Each resolution is identified by a
 * level id (level of detail). If the number of levels is not specified when
 * creating a grid, the grid will contain only one level of detail. In this case
 * you can also omit the level id in all other functions, since level 0 will be
 * used by default. (C does not support default arguments or overloading,
 * therefore omitting arguments is not possible when using the C interface.)
 *
 * For grids with multiple levels {@link asagi::Grid::open()} must be called once
 * for each level. Several levels can be stored in a single NetCDF file with
 * different variable names. (Use {@link asagi::Grid::setParam()} to specify the
 * variable name.) The coarsest resolution should have the level id 0. With
 * ascending level id, the resolution should get finer. When accessing values
 * with any <code>get</code> function, the level of detail can be selected with
 * the last argument. The function {@link asagi::Grid::close()} has to be called
 * only once for the whole grid.
 *
 * @section coordinatemapping Coordinate mapping
 *
 * ASAGI distinguishes between actual coordinates and internal array indexes.
 * All functions, that return a grid value, expect actual coordinates. ASAGI
 * maps each coordinate to an array index using the coordinate variables from
 * the NetCDF file (see section @ref netcdffiles on how specify coordinate
 * variables in NetCDF files). If no coordinate variable is available, the
 * mapping is omitted. After the mapping, the coordinate is rounded to the
 * nearest array index. ASAGI does not interpolate between array values.
 *
 * The coordinates have to ascend or descend, but their distances may differ:
 * then, ASAGI searches for the closest one. Distances that only differ because
 * the coordinates have been rounded (by up to a thousandth of the distance, or
 * to single precision) count as the same.
 *
 * {@link asagi::Grid::getSize()} and {@link asagi::Grid::getCoordinate()} tell
 * the coordinates, e.g. for an interpolation between the array values. If
 * {@link asagi::Grid::isUniform()}, their distance is
 * {@link asagi::Grid::getDelta()}.
 *
 * The actual range of the grid can be obtained with
 * {@link asagi::Grid::getMin()}/{@link asagi::Grid::getMax()}. They also return
 * coordinates, not array indexes. It is erroneous to access values outside
 * range of the grid.
 *
 * The range of a dimension can be @f$(-\infty,\infty)@f$. This is the case if
 * the size of the dimension in the netCDF file is one.
 *
 * @section valuepos Value position
 *
 * ASAGI supports cell-centered and vertex-centered grids. The value position
 * can be switched with {@link asagi::Grid::setParam()}.
 *
 * @image html valueposition.svg "Cell-centered and vertex-centered grids"
 * @image latex valueposition.eps "Cell-centered and vertex-centered grids"
 *
 * @section netcdffiles NetCDF files
 *
 * All NetCDF files opened with ASAGI should respect the COARDS conventions
 * (http://ferret.wrc.noaa.gov/noaa_coop/coop_cdf_profile.html). However, ASAGI
 * has some further limitations:
 * @li The attributes <code>scale_factor</code> and <code>add_offset</code> are
 *  ignored. Besides conversion between data types, ASAGI does not modify the
 *  values.
 * @li Since ASAGI does not change the NetCDF file, all values have to be
 *  present in the file. Attributes, like <code>_FillValue</code> and
 *  <code>missing_value</code>, are not supported.
 * @li ASAGI is not aware of any units. It is up to the user of the library to
 *  interpret the values correctly.
 * @li Variables with more than three dimensions are not supported.
 *
 * It is possible to open a NetCDF file by different grids or levels at the same
 * time. This allows you, for example, to store all levels of one grid in a
 * single NetCDF file. In this case the levels must be distinguished by the
 * variable names.
 *
 * Files in a classic netCDF format (CDF-1, CDF-2, CDF-5) can only be read if
 * ASAGI was built with NetCDF (see @ref files). <code>nccopy -k nc4</code>
 * converts them to netCDF-4.
 *
 * @section hdf5files HDF5 files
 *
 * When built with HDF5, ASAGI also reads HDF5 files that were not written by
 * NetCDF. The variable is a dataset, given by its name or by its path in the
 * file. The first dimension scale attached to a dimension of the dataset takes
 * the role of a coordinate variable. Without a dimension scale, the coordinate
 * of a cell is its index.
 *
 * @section multithread Multi-thread support
 *
 * When compiled with <code>THREADSAFE=ON</code> (see section @ref Compilation)
 * all functions are thread-safe. However, there are some restrictions due to
 * MPI implementations. If your MPI library is not thread-safe, you have to add
 * the additional flag <code>THREADSAFE_MPI=ON</code> which will mare sure that
 * ASAGI does not call MPI functions from different threads at the same time.
 * However, in this case, you are not allowed to call MPI <b>and</b> ASAGI
 * functions at the same time.
 *
 * Multi-thread support is required if you want to use ASAGI's NUMA
 * functionality (see @ref NUMA).
 *
 * In addition, for ASAGI to work correctly, it has to now about all threads the
 * application is using. Use {@link asagi::Grid::setThreads()} to set the number
 * of threads and call {@link asagi::Grid::open()} from all threads.
 * {@link asagi::Grid::open()} is a collective operation for all threads.
 *
 * @section NUMA
 *
 * ASAGI is able to detect the NUMA domains of your node. If more than one NUMA
 * domain is detected, ASAGI will place a cache on each NUMA domain to increase
 * locality. You can control the NUMA detection, with the configuration parameter
 * <code>NUMA_COMMUNICATION</code> (see @ref Parameters).
 *
 * @subsection mpicommunication MPI Communication
 *
 * ASAGI supports two different MPI communication patterns: Via MPI remote
 * memory access (MPI windows) or a separate communication thread. The MPI
 * windows are used by default since they do not have any special requirement
 * and are easy to use. However, in some MPI libraries, RMA is poorly tested
 * and does not work well, especially with hybrid parallelization.
 *
 * Therefore, you can use the communication thread. In this mode, a separate
 * thread is required which is responsible for answering remote requests. You
 * have to start the thread with {@link asagi::Grid::startCommThread}
 * <b>before</b> any grid using the communication thread is opened. Multiple
 * grids will share one communication thread does you must not start more than
 * communication. However, you have to make sure that the MPI communicator
 * for the communication thread includes all grid communicators. Once the last
 * grid using the communication thread is closed, you should stop the
 * additional with {@link asagi::Grid::stopCommThread}. To use the
 * communication thread it is also necessary to have a thread-safe MPI
 * implementation.
 *
 * To disable MPI communication completely, set <code>MPI_COMMUNICATION</code>
 * to <code>OFF</code>
 *
 * @section Parameters
 *
 * ASAGI supports several parameters for each grid:
 *
 * <table>
 *  <tr>
 *   <th>Name</th>
 *   <th>Values</th>
 *   <th>Description</th>
 *   <th>Grid-global @ref gridglobal "(*)"</th>
 *  </tr>
 *  <tr>
 *   <td>GRID</td>
 *   <td>FULL | CACHE | PASS-THROUGH</td>
 *   <td>The grid type (see @ref gridtypes)</td>
 *   <td>yes</td>
 *  </tr>
 *  <tr>
 *   <td>NUMA_COMMUNICATION</td>
 *   <td>ON | OFF | CACHE</td>
 *   <td>Enable/disable NUMA detection. <code>CACHE</code> can be used in
 *    combination with the "full grid". It enables NUMA detection and in
 *    addition ASAGI will look into all node local NUMA caches before activating
 *    MPI communication. (default: <code>ON</code> if compiled with NUMA
 *    support)</td>
 *   <td>yes</td>
 *  </tr>
 *  <tr>
 *   <td>MPI_COMMUNICATION</td>
 *   <td>OFF | THREAD | WINDOW</td>
 *   <td>Use a communication thread or MPI RMA (windows) for MPI communication
 *    (default: WINDOW, see @ref mpicommunication)</td>
 *   <td>yes</td>
 *  </tr>
 *  <tr>
 *   <td>VALUE-POSITION</td>
 *   <td>CELL-CENTERED | VERTEX-CENTERED</td>
 *   <td>The value position (see @ref valuepos)</td>
 *   <td>yes</td>
 *  </tr>
 *  <tr>
 *   <td>TIME-DIMENSION</td>
 *   <td>int</td>
 *   <td>The dimension that holds the time (default is -1 which means no time
 *    dimension exists). ASAGI treats time dimension specially.</td>
 *   <td>yes</td>
 *  </tr>
 *  <tr>
 *   <td>VARIABLE</td>
 *   <td>string</td>
 *   <td>The variable name in the netCDf file. (default: z)</td>
 *   <td>no</td>
 *  </tr>
 *  <tr>
 *   <td>BLOCK-SIZE-<i>X</i></td>
 *   <td>int</td>
 *   <td>The size of a block in dimension <i>X</i>. Use a negative value to
 *    set the block size equal to the total number cells in this dimension.</td>
 *   <td>no</td>
 *  </tr>
 *  <tr>
 *   <td>CACHE-SIZE</td>
 *   <td>int</td>
 *   <td>The size of the cache (in blocks) on each CPU.</td>
 *   <td>no</td>
 *  </tr>
 *  <tr>
 *   <td>CACHE-HAND-SPREAD</td>
 *   <td>int</td>
 *   <td>ASAGI uses the clock algorithm to approx. LRU. This parameter
 *    specifies the difference of the 2 hands in the clock. Lower values
 *    result in a faster algorithm but a worse approximation.</td>
 *   <td>no</td>
 *  </tr>
 * </table>
 *
 * @anchor gridglobal (*) If yes, the parameter can only be set for all levels
 *  at the same time. Set the parameter <code>level</code> in
 *  {@link asagi::Grid::setParam()} to 0 to change value.
 *
 * @section accesscounter Access counters
 *
 * ASAGI supports several access counters to measure the throughput of the
 * library and get information about effectiveness of the caches:
 *
 * <table>
 *  <tr>
 *   <th>Name</th>
 *   <th>Description</th>
 *  </tr>
 *  <tr>
 *   <td>accesses</td>
 *   <td>Total number of data accesses</td>
 *  </tr>
 *  <tr>
 *    <td>numa_transfers</td>
 *    <td>Number of blocks transfered between CPUs</td>
 *  <tr>
 *   <td>mpi_transfers</td>
 *   <td>Number of blocks transfered between processes</td>
 *  </tr>
 *  <tr>
 *   <td>file_load</td>
 *   <td>Number of blocks loaded from file (after initialization)</td>
 *  </tr>
 *  <tr>
 *   <td>local_hits</td>
 *   <td>Number values that where already in local NUMA domain</td>
 *  </tr>
 *  <tr>
 *   <td>node_hits</td>
 *   <td>Number values that where already on the local node</td>
 *  </tr>
 *  <tr>
 *   <td>local_misses</td>
 *   <td>Number of values that where not already in local memory</td>
 *  </tr>
 * </table>
 *
 * @remark If more than one thread is used and ASAGI is not compiled with
 *  <code>THREADSAFE_COUNTER=ON</code>, the counters might be inaccurate.
 */
