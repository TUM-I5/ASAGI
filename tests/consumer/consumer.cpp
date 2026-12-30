/**
 * SPDX-License-Identifier: LGPL-3.0-or-later
 *
 * SPDX-FileCopyrightText: 2026 SeisSol Group
 */

#include <asagi.h>

#include "../testdefines.h"

/**
 * Reads a value of the 2d grid that the test "prepare" writes
 */
int main(int argc, char** argv) {
  asagi::Grid* grid = asagi::Grid::create();

  if (argc != 2 || grid->open(argv[1]) != asagi::Grid::SUCCESS)
    return 1;

  const double position[2] = {3, 2};
  const int value = grid->getInt(position);

  delete grid;

  return value == 2 + 3 * LENGTH ? 0 : 1;
}
