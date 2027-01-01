/**
 * SPDX-License-Identifier: LGPL-3.0-or-later
 *
 * SPDX-FileCopyrightText: 2012-2015 Sebastian Rettenberger <rettenbs@in.tum.de>
 * SPDX-FileCopyrightText: 2026 SeisSol Group
 */

#ifndef GRID_LEVEL_AXIS_H
#define GRID_LEVEL_AXIS_H

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <limits>
#include <vector>

#include "grid/constants.h"

namespace grid {

namespace level {

/**
 * @brief The coordinates of the cells in one dimension of a grid
 *
 * Usually, the cells have the same distance everywhere, and the cell of a
 * coordinate can be computed. If the distances differ, the cell is searched
 * for by bisection.
 */
class Axis {
  private:
  /** Number of cells */
  size_t m_size = 0;

  /** The coordinate of the first cell */
  double m_offset = 0;

  /**
   * The distance between two cells, or the average of the distances if they
   * differ. Negative if the coordinates descend.
   */
  double m_scaling = 0;

  /**
   * 1/scaling in most cases (exception: scaling = inf),
   * used to convert coordinates to indices
   */
  double m_scalingInv = 0;

  /** Minimum possible coordinate */
  double m_min = 0;
  /** Maximum possible coordinate */
  double m_max = 0;

  /** The coordinates of all cells if their distances differ, empty otherwise */
  std::vector<double> m_coordinates;

  public:
  /**
   * Sets the coordinates
   *
   * @param size The number of cells
   * @param coordinates The coordinates of the cells. If they are empty, the
   *  cells are numbered, starting at 0.
   * @return False if the coordinates neither ascend nor descend
   */
  bool init(size_t size, const std::vector<double>& coordinates, ValuePosition valuePos) {
    assert(coordinates.empty() || coordinates.size() == size);

    m_size = size;
    m_offset = coordinates.empty() ? 0 : coordinates.front();
    m_coordinates.clear();

    if (size == 1) {
      // The same value everywhere
      m_scaling = std::numeric_limits<double>::infinity();
      m_scalingInv = 0;
      m_min = -std::numeric_limits<double>::infinity();
      m_max = std::numeric_limits<double>::infinity();
      return true;
    }

    m_scaling = coordinates.empty() ? 1 : (coordinates.back() - coordinates.front()) / (size - 1);
    if (m_scaling == 0)
      return false;
    m_scalingInv = 1 / m_scaling;

    double last = m_offset + m_scaling * (size - 1);
    double firstDistance = m_scaling;
    double lastDistance = m_scaling;
    if (!haveEqualDistances(coordinates, m_scaling)) {
      if (!areMonotonic(coordinates))
        return false;

      m_coordinates = coordinates;
      last = coordinates.back();
      firstDistance = coordinates[1] - coordinates[0];
      lastDistance = coordinates[size - 1] - coordinates[size - 2];
    }

    double first = m_offset;
    if (valuePos == CELL_CENTERED) {
      // Add half a cell on both ends
      first -= firstDistance * (0.5 - NUMERIC_PRECISION);
      last += lastDistance * (0.5 - NUMERIC_PRECISION);
    }

    m_min = std::min(first, last);
    m_max = std::max(first, last);
    return true;
  }

  /**
   * @return The number of cells
   */
  size_t size() const { return m_size; }

  /**
   * @return The minimum of the range of the axis
   */
  double min() const { return m_min; }

  /**
   * @return The maximum of the range of the axis
   */
  double max() const { return m_max; }

  /**
   * @return The distance between two cells, or the average of the distances if
   *  they differ
   */
  double delta() const { return std::abs(m_scaling); }

  /**
   * @return True if all cells have the same distance
   */
  bool isUniform() const { return m_coordinates.empty(); }

  /**
   * @return The <code>i</code>-th lowest coordinate of the cells
   */
  double coordinate(size_t i) const {
    assert(i < m_size);

    if (m_size == 1)
      return m_offset;

    // The index in the file
    const size_t cell = m_scaling < 0 ? m_size - i - 1 : i;
    return isUniform() ? m_offset + m_scaling * cell : m_coordinates[cell];
  }

  /**
   * Finds the cell that is the closest one to a coordinate
   *
   * @param x The coordinate
   * @param cell The index of the cell in the file. If the coordinate is out of
   *  range, this is the first or the last cell.
   * @return False if the coordinate is out of range by more than half a cell
   */
  bool findCell(double x, size_t& cell) const {
    if (!isUniform())
      return searchCell(x, cell);

    // Round to nearest
    const double index = std::floor((x - m_offset) * m_scalingInv + 0.5);
    const bool inside = !(index < 0 || index >= m_size);
    cell = inside ? static_cast<size_t>(index) : (index < 0 ? 0 : m_size - 1);
    return inside;
  }

  private:
  /** The smallest number we can represent in a double */
  static constexpr double NUMERIC_PRECISION = 1e-10;

  /** Deviation that is still taken for a rounding of the coordinates, relative to their distance */
  static constexpr double ROUNDING = 1e-3;

  /**
   * @copydoc findCell
   */
  bool searchCell(double x, size_t& cell) const {
    size_t first = 0;
    size_t last = m_size - 1;
    while (first < last) {
      // Two cells meet halfway between their coordinates
      const size_t middle = first + (last - first) / 2;
      if (isBefore(x, 0.5 * (m_coordinates[middle] + m_coordinates[middle + 1])))
        last = middle;
      else
        first = middle + 1;
    }
    cell = first;

    const double begin = 1.5 * m_coordinates[0] - 0.5 * m_coordinates[1];
    const double end = 1.5 * m_coordinates[m_size - 1] - 0.5 * m_coordinates[m_size - 2];
    return !isBefore(x, begin) && isBefore(x, end);
  }

  /**
   * @return True if <code>x</code> comes before <code>y</code> along the axis
   */
  bool isBefore(double x, double y) const { return m_scaling < 0 ? x > y : x < y; }

  /**
   * @return True if <code>x</code> is a single precision number
   */
  static bool isSingle(double x) {
    return std::abs(x) <= std::numeric_limits<float>::max() &&
           static_cast<double>(static_cast<float>(x)) == x;
  }

  /**
   * @return The largest error of a number that was rounded to the single
   *  precision number <code>x</code>
   */
  static double singleRounding(double x) {
    const float value = std::abs(static_cast<float>(x));
    const float next = std::nextafter(value, std::numeric_limits<float>::infinity());
    return 0.5 * (static_cast<double>(next) - static_cast<double>(value));
  }

  /**
   * Whether all cells have the same distance, up to rounding: the coordinates
   * in a file are often single precision numbers or have a few digits only.
   *
   * Comparing the positions is not enough. For UTM coordinates in meters, the
   * rounding of single precision numbers can be as large as a quarter of the
   * distance, and a missing cell shifts the others by half a distance at most.
   * But next to that cell, the distance is twice as large.
   */
  static bool haveEqualDistances(const std::vector<double>& coordinates, double scaling) {
    if (coordinates.empty())
      return true;

    const bool areSingle = std::all_of(coordinates.begin(), coordinates.end(), isSingle);
    const auto rounding = [areSingle](double x) { return areSingle ? singleRounding(x) : 0.; };

    // The first and the last coordinate, which define the scaling, are rounded, too
    const double ends = std::max(rounding(coordinates.front()), rounding(coordinates.back()));
    const double endsPerCell = 2 * ends / (coordinates.size() - 1);
    const double digits = ROUNDING * std::abs(scaling);

    for (size_t i = 0; i < coordinates.size(); i++) {
      const double error = digits + rounding(coordinates[i]);
      if (!(std::abs(coordinates[i] - (coordinates.front() + scaling * i)) <= error + ends))
        return false;
      if (i > 0 && !(std::abs(coordinates[i] - coordinates[i - 1] - scaling) <=
                     error + digits + rounding(coordinates[i - 1]) + endsPerCell))
        return false;
    }
    return true;
  }

  /**
   * Whether the coordinates ascend or descend
   */
  static bool areMonotonic(const std::vector<double>& coordinates) {
    const bool ascending = coordinates.front() < coordinates.back();
    for (size_t i = 1; i < coordinates.size(); i++) {
      if (!(ascending ? coordinates[i - 1] < coordinates[i] : coordinates[i - 1] > coordinates[i]))
        return false;
    }
    return true;
  }
};

} // namespace level

} // namespace grid

#endif // GRID_LEVEL_AXIS_H
