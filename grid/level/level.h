/**
 * SPDX-License-Identifier: LGPL-3.0-or-later
 *
 * SPDX-FileCopyrightText: 2012-2015 Sebastian Rettenberger <rettenbs@in.tum.de>
 */

#ifndef GRID_LEVEL_LEVEL_H
#define GRID_LEVEL_LEVEL_H

#include "asagi.h"

#include <cassert>

#include "utils/logger.h"

#include "axis.h"
#include "grid/constants.h"
#include "io/reader.h"
#include "mpi/mpicomm.h"
#include "numa/numacomm.h"
#include "perf/counter.h"

namespace grid {

/**
 * Contains implementations for one grid level
 */
namespace level {

/**
 * @brief Base class for a grid level
 *
 * @warning This class also helps mapping from the Fortran order of the
 *  internal representation to the C order of the public interface.
 */
template <class Type>
class Level {
  private:
  /** The MPI Communicator used for this level */
  mpi::MPIComm* m_mpiComm;

  /** NUMA communicator for this level */
  numa::NumaComm* m_numaComm;

  /** The NUMA domain identifier for this instance */
  unsigned int m_numaDomainId;

  /**
   * The type of values we save in the grid.
   * This class implements all type specific operations.
   */
  Type* m_type;

  /** The size of the type */
  unsigned int m_typeSize;

  /** The file that contains this grid */
  io::Reader* m_inputFile;

  /** Total number of dimensions */
  unsigned int m_dims;

  /** The coordinates in each dimension */
  Axis m_axes[MAX_DIMENSIONS];

  /** Access counters for this grid (level) */
  perf::Counter m_counter;

  public:
  /**
   * Specialized copy constructor
   */
  Level(const Level& other)
      : m_mpiComm(other.m_mpiComm), m_numaComm(other.m_numaComm->copy()),
        m_numaDomainId(other.m_numaDomainId), m_type(other.m_type), m_typeSize(other.m_typeSize),
        m_inputFile(other.m_inputFile), m_dims(other.m_dims) {
    assert(m_numaDomainId == m_numaComm->domainId());
  }

  /**
   * Constructs a new grid level
   */
  Level(mpi::MPIComm& comm, const numa::Numa& numa, Type& type)
      : m_mpiComm(&comm), m_numaComm(numa.createComm()), m_numaDomainId(numa.domainId()),
        m_type(&type), m_typeSize(0L), m_inputFile(0L), m_dims(0) {}

  virtual ~Level() {
    delete m_inputFile;
    if (m_numaDomainId == 0)
      delete m_numaComm;
  }

  /**
   * Get the current counter for a specific type
   */
  unsigned long getCounter(perf::Counter::CounterType type) const { return m_counter.get(type); }

  /**
   * @return The number of dimensions
   */
  unsigned int dimensions() const { return m_dims; }

  /**
   * The minimum range of the grid in dimension <code>n</code>
   *
   * @warning Dimensions are in C order
   */
  double min(unsigned int n) const { return axis(n).min(); }

  /**
   * The maximum range of the grid in dimension <code>n</code>
   *
   * @warning Dimensions are in C order
   */
  double max(unsigned int n) const { return axis(n).max(); }

  /**
   * The difference between to variables in dimension <code>n</code>
   *
   * @warning Dimensions are in C order
   */
  double delta(unsigned int n) const {
    if (!axis(n).isUniform())
      logWarning(comm().rank()) << "ASAGI: The distances of the cells differ in dimension" << n
                                << ". Only their average is returned.";

    return axis(n).delta();
  }

  /**
   * The coordinates in dimension <code>n</code>
   *
   * @warning Dimensions are in C order
   */
  const Axis& axis(unsigned int n) const {
    assert(n < dimensions());

    return m_axes[dimensions() - n - 1];
  }

  protected:
  /**
   * Initialize the grid level
   */
  asagi::Grid::Error open(const char* filename, const char* varname, grid::ValuePosition valuePos) {
    // Check for NUMA errors from the constructor
    if (m_numaComm == 0L)
      return asagi::Grid::THREAD_ERROR;

    asagi::Grid::Error err;

    // Open the file
    if ((err = io::openReader(filename, varname, comm().rank(), m_inputFile)) !=
        asagi::Grid::SUCCESS)
      return err;

    m_dims = m_inputFile->dimensions();

    for (unsigned int i = 0; i < m_dims; i++) {
      if (!m_axes[i].init(m_inputFile->getSize(i), m_inputFile->getCoordinates(i), valuePos)) {
        logWarning(comm().rank()) << "ASAGI: The coordinates in dimension" << (m_dims - i - 1)
                                  << "of" << filename << "neither ascend nor descend.";
        return asagi::Grid::INVALID_COORDINATES;
      }
    }

    // Init type
    err = m_type->check(*m_inputFile);
    if (err != asagi::Grid::SUCCESS)
      return err;

    m_typeSize = m_type->size();

    return asagi::Grid::SUCCESS;
  }

  /**
   * @return The MPI communicator
   */
  mpi::MPIComm& comm() { return *m_mpiComm; }

  /**
   * @return The MPI communicator
   */
  const mpi::MPIComm& comm() const { return *m_mpiComm; }

  /**
   * @return False if creating the NUMA communicator has failed; do not call numa() then
   */
  bool hasNuma() const { return m_numaComm != 0L; }

  /**
   * @return The NUMA communicator
   */
  numa::NumaComm& numa() { return *m_numaComm; }

  /**
   * @copydoc numa()
   */
  const numa::NumaComm& numa() const { return *m_numaComm; }

  /**
   * @return The domain ID on which this level was created.
   *  Should be the same as <code>numa().domainId()</code>
   *  except for the destructor.
   */
  unsigned int numaDomainId() const { return m_numaDomainId; }

  /**
   * @return The type for this grid
   */
  const Type& type() const { return *m_type; }

  /**
   * Does the same as <code>type().size()</code> but faster
   *
   * @return The size of the type
   */
  unsigned int typeSize() const { return m_typeSize; }

  /**
   * @return The input file used for this grid
   */
  io::Reader& inputFile() const { return *m_inputFile; }

  /**
   * @return The number of cells in dimension n
   */
  unsigned long size(unsigned int n) const { return m_axes[n].size(); }

  /**
   * Converts from the real world coordinates to the indices
   * of the file.
   *
   * @param pos The real world coordinates (in C order)
   * @param index The indices in the file (in Fortran order)
   */
  void pos2index(const double* pos, size_t* index) {
    for (int i = m_dims - 1; i >= 0; i--) {
      if (!m_axes[i].findCell(pos[m_dims - i - 1], index[i]))
        logWarning() << "ASAGI: Coordinate in dimension" << (m_dims - i - 1)
                     << " is out of range. Fixing.";
    }
  }

  /**
   * Close the input file immediately
   */
  void closeInputFile() {
    delete m_inputFile;
    m_inputFile = 0L;
  }

  /**
   * Used by subclasses to increment counter
   */
  void incCounter(perf::Counter::CounterType type) { m_counter.inc(type); }
};

} // namespace level

} // namespace grid

#endif // GRID_LEVEL_LEVEL_H
