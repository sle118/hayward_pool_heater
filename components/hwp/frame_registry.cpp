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

#include "base_frame.h"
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

namespace esphome {
namespace hwp {

void BaseFrame::initialize_registry() {
    // Runtime references retain every frame translation unit in ordinary archive
    // links. get_registry() also uses this entry point for early trait discovery.
    static const bool initialized = []() {
        FrameClock::class_type_id = register_frame_class(&FrameClock::create, &FrameClock::matches);
        FrameConditions1::class_type_id = register_frame_class(&FrameConditions1::create, &FrameConditions1::matches);
        FrameConditions1B::class_type_id = register_frame_class(&FrameConditions1B::create, &FrameConditions1B::matches);
        FrameConditions2::class_type_id = register_frame_class(&FrameConditions2::create, &FrameConditions2::matches);
        FrameConditions2B::class_type_id = register_frame_class(&FrameConditions2B::create, &FrameConditions2B::matches);
        FrameConditionsD::class_type_id = register_frame_class(&FrameConditionsD::create, &FrameConditionsD::matches);
        FrameConf1::class_type_id = register_frame_class(&FrameConf1::create, &FrameConf1::matches);
        FrameConf2::class_type_id = register_frame_class(&FrameConf2::create, &FrameConf2::matches);
        FrameConf3::class_type_id = register_frame_class(&FrameConf3::create, &FrameConf3::matches);
        FrameConf4::class_type_id = register_frame_class(&FrameConf4::create, &FrameConf4::matches);
        FrameConf5::class_type_id = register_frame_class(&FrameConf5::create, &FrameConf5::matches);
        FrameConf6::class_type_id = register_frame_class(&FrameConf6::create, &FrameConf6::matches);
        return true;
    }();
    (void) initialized;
}

} // namespace hwp
} // namespace esphome
