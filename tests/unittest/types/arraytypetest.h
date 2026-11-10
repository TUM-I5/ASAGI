/**
 * SPDX-License-Identifier: LGPL-3.0-or-later
 *
 * SPDX-FileCopyrightText: 2012 Sebastian Rettenberger <rettenbs@in.tum.de>
 */

#include "globaltest.h"
#include "testdefines.h"

#include "io/reader.h"
#include "types/arraytype.h"

class ArrayTypeTest : public CxxTest::TestSuite {
  io::Reader* file;

  public:
  void setUp(void) {
    TS_ASSERT_EQUALS(io::openReader("../../" NC_1D, "z", 0, file), asagi::Grid::SUCCESS);
  }

  void tearDown(void) { delete file; }

  void testGetSize(void) {
    types::ArrayType<float> type;
    type.check(*file);

    TS_ASSERT_EQUALS(type.size(), sizeof(float));
  }
};
