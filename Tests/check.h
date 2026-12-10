/*
 * check.h
 * Created by xhz <xhzer@outlook.com>
 * Copyright (c) 2026 XMZ Studio and xhz <xhzer@outlook.com>
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 3 of the License.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, see
 * <https://www.gnu.org/licenses/lgpl-3.0.html>.
 */

#ifndef _LIBXMZ_TESTS_CHECK_H
#define _LIBXMZ_TESTS_CHECK_H
#include <stdio.h>
inline int g_fails = 0;
inline int g_passes = 0;
#define CHECK(cond, msg)                                                       \
  do {                                                                         \
    if (!(cond)) {                                                             \
      fprintf(stderr, "[FAIL] %s:%d: %s (%s)\n", __FILE__, __LINE__, (msg),    \
              #cond);                                                          \
      g_fails++;                                                               \
    } else {                                                                   \
      fprintf(stderr, "[PASS] %s\n", (msg));                                   \
      g_passes++;                                                              \
    }                                                                          \
  } while (0)
#endif /* _LIBXMZ_TESTS_CHECK_H */
