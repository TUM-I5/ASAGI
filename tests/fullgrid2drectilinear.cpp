/**
 * SPDX-License-Identifier: LGPL-3.0-or-later
 *
 * SPDX-FileCopyrightText: 2026 SeisSol Group
 */

#include "asagi.h"

// Do not abort to get real failure
#define LOG_ABORT
#include "utils/logger.h"

#include "testdefines.h"

using namespace asagi;

/**
 * Reads the grid whose coordinates have different distances
 *
 * @see RECTILINEAR_X, RECTILINEAR_Y
 */
int main(int argc, char** argv) {
  Grid* grid = Grid::create();
  grid->setParam("VALUE_POSITION", "VERTEX_CENTERED");

  if (grid->open(NC_2DRECTILINEAR) != Grid::SUCCESS) {
    logError() << "Could not open file";
    return 1;
  }

  if (grid->isUniform(0) || grid->isUniform(1) || grid->getSize(0) != WIDTH ||
      grid->getSize(1) != LENGTH || grid->getMin(0) != RECTILINEAR_X(0) ||
      grid->getMax(0) != RECTILINEAR_X(WIDTH - 1) || grid->getMin(1) != RECTILINEAR_Y(LENGTH - 1) ||
      grid->getMax(1) != RECTILINEAR_Y(0)) {
    logError() << "Wrong axes";
    return 1;
  }

  double coords[2];
  for (int i = 0; i < WIDTH; i++) {
    for (int j = 0; j < LENGTH; j++) {
      // The coordinates of y descend in the file
      coords[0] = grid->getCoordinate(0, i);
      coords[1] = asagi_grid_coordinate(grid, 1, LENGTH - j - 1, 0);
      if (coords[0] != RECTILINEAR_X(i) || coords[1] != RECTILINEAR_Y(j)) {
        logError() << "Wrong coordinates" << coords[0] << coords[1] << "at" << i << j;
        return 1;
      }

      // At the coordinates, and somewhat apart from them
      const int value = j + i * LENGTH;
      for (int k = -1; k <= 1; k++) {
        coords[0] = RECTILINEAR_X(i + 0.4 * k);
        coords[1] = RECTILINEAR_Y(j + 0.4 * k);
        if (grid->getInt(coords) != value) {
          logError() << "Value at" << i << j << "should be" << value << "but is"
                     << grid->getInt(coords);
          return 1;
        }
      }
    }
  }

  delete grid;

  return 0;
}
