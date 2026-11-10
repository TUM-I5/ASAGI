/**
 * SPDX-License-Identifier: LGPL-3.0-or-later
 *
 * SPDX-FileCopyrightText: 2026 SeisSol Group
 */

#ifndef IO_READER_H
#define IO_READER_H

#include "asagi.h"

#include <cstddef>
#include <type_traits>

#include "threads/mutex.h"

/**
 * @brief Classes for reading files
 */
namespace io {

/**
 * Provides access to <b>one</b> grid in a file
 *
 * Dimensions are numbered as in the file, the slowest-varying dimension first.
 */
class Reader {
  public:
  virtual ~Reader() = default;

  /**
   * Opens the file and finds the variable that is read later
   *
   * @param varname The name of the variable
   */
  virtual asagi::Grid::Error open(const char* varname) = 0;

  /**
   * @return The number of dimensions
   */
  virtual unsigned int dimensions() const = 0;

  /**
   * @return The size of the grid in i-th direction
   */
  virtual unsigned long getSize(int i) const = 0;

  /**
   * @return The offset of the grid in i-th direction
   */
  virtual double getOffset(int i) const = 0;

  /**
   * @return The scaling (the real distance between two cells)
   *  in i-th direction
   */
  virtual double getScaling(int i) const = 0;

  /**
   * @return The size of one cell in bytes
   */
  virtual unsigned int getVarSize() const = 0;

  /**
   * \brief Reads a block of cells from the file. The type is converted
   *  to T; with T = void, the cells are copied as they are stored in memory.
   *
   * @param block The buffer where the values are written to
   * @param offset Offset of the block (at least {@link dimensions()} values)
   * @param size Size of the block (at least {@link dimensions()} values).
   *  Only the cells inside the grid are read; the values of the other
   *  cells of the block are undefined.
   */
  template <typename T>
  void getBlock(void* block, const size_t* offset, const size_t* size) {
    readBlock(valueType<T>(), block, offset, size);
  }

  protected:
  /**
   * The types the cells can be read as
   */
  enum class ValueType { UnsignedChar, Int, Long, Float, Double, Raw };

  /**
   * Reads a block of cells as the given type
   *
   * @see getBlock
   */
  virtual void readBlock(ValueType type, void* block, const size_t* offset, const size_t* size) = 0;

  /**
   * Serializes the calls into the file libraries. NetCDF reads through
   * HDF5, and neither library needs to be thread-safe.
   */
  static threads::Mutex libraryLock;

  private:
  template <typename T>
  static constexpr ValueType valueType() {
    if constexpr (std::is_same_v<T, unsigned char>) {
      return ValueType::UnsignedChar;
    } else if constexpr (std::is_same_v<T, int>) {
      return ValueType::Int;
    } else if constexpr (std::is_same_v<T, long>) {
      return ValueType::Long;
    } else if constexpr (std::is_same_v<T, float>) {
      return ValueType::Float;
    } else if constexpr (std::is_same_v<T, double>) {
      return ValueType::Double;
    } else {
      static_assert(std::is_void_v<T>,
                    "Cells can be read as unsigned char, int, long, float, "
                    "double or as they are (void)");
      return ValueType::Raw;
    }
  }
};

/**
 * Opens a variable of a file with a reader for the format of the file
 *
 * @param filename The name of the file
 * @param varname The name of the variable
 * @param rank The rank of this MPI process
 * @param reader Points to the reader if the variable was opened,
 *  is <code>nullptr</code> otherwise
 */
asagi::Grid::Error openReader(const char* filename, const char* varname, int rank, Reader*& reader);

} // namespace io

#endif // IO_READER_H
