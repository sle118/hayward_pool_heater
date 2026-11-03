/**
 *
 * Copyright (c) 2024 S. Leclerc (sle118@hotmail.com)
 *
 * This file is part of the Pool Heater Controller component project.
 *
 * @project Pool Heater Controller Component
 * @developer S. Leclerc (sle118@hotmail.com)
 *
 * @license MIT License
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 *
 * @disclaimer Use at your own risk. The developer assumes no responsibility
 * for any damage or loss caused by the use of this software.
 */

#include "FrameClock.h"
#include "FrameConditions1.h"
#include "FrameConditions1B.h"
#include "FrameConditions2.h"
#include "FrameConditions2B.h"
#include "FrameConditionsD.h"
#include "FrameConf1.h"
#include "FrameConf2.h"
#include "FrameConf3.h"
#include "FrameConf4.h"
#include "FrameConf5.h"
#include "FrameConf6.h"
#include <cassert>
#include <set>

namespace hwp = esphome::hwp;

template <typename T> void check(std::set<size_t>& ids) {
    const auto instance = hwp::BaseFrame::get<T>();
    assert(instance);
    const auto id = T::class_type_id;
    assert(ids.insert(id).second);
    assert(instance == hwp::BaseFrame::get_registry().at(id).instance);
    assert(hwp::BaseFrame::get_registry().at(id).factory == &T::create);
    assert(instance->get_type_id() == id);
}

int main() {
    std::set<size_t> ids;
    check<hwp::FrameClock>(ids);
    check<hwp::FrameConditions1>(ids);
    check<hwp::FrameConditions1B>(ids);
    check<hwp::FrameConditions2>(ids);
    check<hwp::FrameConditions2B>(ids);
    check<hwp::FrameConditionsD>(ids);
    check<hwp::FrameConf1>(ids);
    check<hwp::FrameConf2>(ids);
    check<hwp::FrameConf3>(ids);
    check<hwp::FrameConf4>(ids);
    check<hwp::FrameConf5>(ids);
    check<hwp::FrameConf6>(ids);
    assert(ids.size() == 12);
}
