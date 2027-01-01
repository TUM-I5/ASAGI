/**
 * SPDX-License-Identifier: LGPL-3.0-or-later
 *
 * SPDX-FileCopyrightText: 2026 SeisSol Group
 */

#include "globaltest.h"

#include <cmath>
#include <limits>
#include <vector>

#undef NDEBUG

#include "grid/level/axis.h"

class AxisTest : public CxxTest::TestSuite {
  public:
  void testNumbered(void) {
    grid::level::Axis axis;
    TS_ASSERT(axis.init(5, {}, grid::VERTEX_CENTERED));
    TS_ASSERT(axis.isUniform());
    TS_ASSERT_EQUALS(axis.size(), 5u);
    TS_ASSERT_EQUALS(axis.min(), 0.);
    TS_ASSERT_EQUALS(axis.max(), 4.);
    TS_ASSERT_EQUALS(axis.delta(), 1.);
    for (size_t i = 0; i < 5; i++)
      TS_ASSERT_EQUALS(axis.coordinate(i), static_cast<double>(i));

    checkCell(axis, 0, 0);
    checkCell(axis, 1.49, 1);
    checkCell(axis, 1.5, 2);
    checkCell(axis, 4, 4);
  }

  void testUniform(void) {
    // Neither the ascending nor the descending axis needs its coordinates
    grid::level::Axis axis;
    TS_ASSERT(axis.init(5, {-2, -1.5, -1, -0.5, 0}, grid::CELL_CENTERED));
    TS_ASSERT(axis.isUniform());
    TS_ASSERT_DELTA(axis.min(), -2.25, 1e-9);
    TS_ASSERT_DELTA(axis.max(), 0.25, 1e-9);
    TS_ASSERT_EQUALS(axis.delta(), 0.5);
    TS_ASSERT_EQUALS(axis.coordinate(1), -1.5);
    checkCell(axis, -1.6, 1);
    checkOutside(axis, -2.26, 0);
    checkOutside(axis, 0.25, 4);

    TS_ASSERT(axis.init(5, {0, -0.5, -1, -1.5, -2}, grid::VERTEX_CENTERED));
    TS_ASSERT(axis.isUniform());
    TS_ASSERT_EQUALS(axis.min(), -2.);
    TS_ASSERT_EQUALS(axis.max(), 0.);
    TS_ASSERT_EQUALS(axis.delta(), 0.5);
    TS_ASSERT_EQUALS(axis.coordinate(1), -1.5);
    checkCell(axis, -1.6, 3);
    checkOutside(axis, -2.25, 4);
    checkOutside(axis, 0.26, 0);
  }

  void testRounded(void) {
    // 60 arc seconds, with 5 digits after the decimal point
    std::vector<double> degrees;
    for (int i = 0; i < 1000; i++)
      degrees.push_back(std::round((138 + i / 60.) * 1e5) / 1e5);
    grid::level::Axis axis;
    TS_ASSERT(axis.init(degrees.size(), degrees, grid::VERTEX_CENTERED));
    TS_ASSERT(axis.isUniform());

    // UTM coordinates in single precision, where neighbors differ by 0.5 m
    std::vector<double> utm;
    for (int i = 0; i < 1000; i++)
      utm.push_back(static_cast<float>(4.5e6 + i * 92.6));
    TS_ASSERT(axis.init(utm.size(), utm, grid::VERTEX_CENTERED));
    TS_ASSERT(axis.isUniform());

    // Closer than the single precision numbers there: some coordinates are the same
    std::vector<double> close;
    for (int i = 0; i < 1000; i++)
      close.push_back(static_cast<float>(5.3e6 + i * 0.3));
    TS_ASSERT(axis.init(close.size(), close, grid::VERTEX_CENTERED));
    TS_ASSERT(axis.isUniform());

    // In double precision, such differences are no rounding
    utm.front() += 0.1;
    TS_ASSERT(axis.init(utm.size(), utm, grid::VERTEX_CENTERED));
    TS_ASSERT(!axis.isUniform());
  }

  void testMissingCell(void) {
    // Also where the neighbors of a single precision number differ by half a distance
    for (double start : {0., 5.3e6, 5300000.5}) {
      for (double sign : {1., -1.}) {
        std::vector<double> coordinates;
        for (int i = 0; i <= 100; i++) {
          if (i != 50)
            coordinates.push_back(sign * (start + i));
        }
        grid::level::Axis axis;
        TS_ASSERT(axis.init(coordinates.size(), coordinates, grid::VERTEX_CENTERED));
        TSM_ASSERT(start, !axis.isUniform());
        for (size_t i = 0; i < coordinates.size(); i++)
          checkCell(axis, coordinates[i], i);
      }
    }
  }

  void testRectilinear(void) {
    const std::vector<double> ascending = {-1, 0, 4, 5, 25};
    const std::vector<double> descending(ascending.rbegin(), ascending.rend());

    for (bool descends : {false, true}) {
      grid::level::Axis axis;
      TS_ASSERT(axis.init(5, descends ? descending : ascending, grid::VERTEX_CENTERED));
      TS_ASSERT(!axis.isUniform());
      TS_ASSERT_EQUALS(axis.size(), 5u);
      TS_ASSERT_EQUALS(axis.min(), -1.);
      TS_ASSERT_EQUALS(axis.max(), 25.);
      TS_ASSERT_EQUALS(axis.delta(), 6.5);
      for (size_t i = 0; i < 5; i++)
        TS_ASSERT_EQUALS(axis.coordinate(i), ascending[i]);

      const auto check = [&](double x, size_t cell) {
        checkCell(axis, x, descends ? 4 - cell : cell);
      };
      for (size_t i = 0; i < 5; i++)
        check(ascending[i], i);

      // Cells meet halfway between their coordinates
      check(-0.51, 0);
      check(-0.49, 1);
      check(1.99, 1);
      check(2.01, 2);
      check(4.49, 2);
      check(4.51, 3);
      check(14.99, 3);
      check(15.01, 4);

      // Half a cell more on both ends
      check(-1.49, 0);
      check(34.99, 4);
      checkOutside(axis, -1.51, descends ? 4 : 0);
      checkOutside(axis, 35.01, descends ? 0 : 4);

      TS_ASSERT(axis.init(5, descends ? descending : ascending, grid::CELL_CENTERED));
      TS_ASSERT_DELTA(axis.min(), -1.5, 1e-8);
      TS_ASSERT_DELTA(axis.max(), 35., 1e-8);
    }
  }

  /**
   * Bisection and computation find the same cells
   */
  void testAgreement(void) {
    for (double sign : {1., -1.}) {
      std::vector<double> coordinates;
      for (int i = 0; i < 17; i++)
        coordinates.push_back(sign * i);
      grid::level::Axis uniform;
      TS_ASSERT(uniform.init(17, coordinates, grid::VERTEX_CENTERED));

      // One coordinate elsewhere, and the cells apart from it are the same
      coordinates[8] += sign * 0.25;
      grid::level::Axis rectilinear;
      TS_ASSERT(rectilinear.init(17, coordinates, grid::VERTEX_CENTERED));
      TS_ASSERT(uniform.isUniform());
      TS_ASSERT(!rectilinear.isUniform());

      for (int i = -8; i < 17 * 8 + 8; i++) {
        const double x = sign * i / 8.;
        if (i >= 7 * 8 && i <= 9 * 8)
          continue;
        size_t expected = 99;
        size_t cell = 99;
        TS_ASSERT_EQUALS(rectilinear.findCell(x, cell), uniform.findCell(x, expected));
        TS_ASSERT_EQUALS(cell, expected);
      }
    }
  }

  void testInvalid(void) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const std::vector<std::vector<double>> examples = {{1, 1, 1},
                                                       {0, 2, 1, 3},
                                                       {0, 1, 1, 3},
                                                       {3, 1, 2, 0},
                                                       {0, 1, 5, 0},
                                                       {0, nan, 2},
                                                       {nan, 1, 2}};
    for (const std::vector<double>& coordinates : examples) {
      grid::level::Axis axis;
      TS_ASSERT(!axis.init(coordinates.size(), coordinates, grid::CELL_CENTERED));
    }
  }

  void testOneCell(void) {
    grid::level::Axis axis;
    TS_ASSERT(axis.init(1, {3}, grid::CELL_CENTERED));
    TS_ASSERT(axis.isUniform());
    TS_ASSERT_EQUALS(axis.min(), -std::numeric_limits<double>::infinity());
    TS_ASSERT_EQUALS(axis.max(), std::numeric_limits<double>::infinity());
    TS_ASSERT_EQUALS(axis.coordinate(0), 3.);
    checkCell(axis, -1e30, 0);
    checkCell(axis, 1e30, 0);
  }

  private:
  void checkCell(const grid::level::Axis& axis, double x, size_t expected) {
    size_t cell = 99;
    TSM_ASSERT(x, axis.findCell(x, cell));
    TSM_ASSERT_EQUALS(x, cell, expected);
  }

  void checkOutside(const grid::level::Axis& axis, double x, size_t expected) {
    size_t cell = 99;
    TSM_ASSERT(x, !axis.findCell(x, cell));
    TSM_ASSERT_EQUALS(x, cell, expected);
  }
};
