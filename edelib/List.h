/*
 * $Id: List.h 3250 2012-04-15 15:26:53Z karijes $
 *
 * STL-like list class
 * Copyright (c) 2005-2007 edelib authors
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef __EDELIB_LIST_H__
#define __EDELIB_LIST_H__

#include "Debug.h"

#include <list>

EDELIB_NS_BEGIN

// Alias kept so existing code compiles unchanged; it is exactly std::list.
template <typename T>
using list = std::list<T>;

EDELIB_NS_END

#endif
