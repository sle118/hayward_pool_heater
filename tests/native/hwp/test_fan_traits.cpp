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

#include "FrameConf2.h"
#include <cassert>

namespace hwp = esphome::hwp;
namespace climate = esphome::climate;

int main() {
    hwp::FrameConf2 frame;
    hwp::heat_pump_data_t data;
    climate::ClimateTraits empty;
    frame.traits(empty, data);
    assert(empty.get_supported_fan_modes().empty());
    for (auto mode : {hwp::FanMode::LOW_SPEED, hwp::FanMode::HIGH_SPEED}) {
        data.fan_mode = hwp::FanMode(mode);
        climate::ClimateTraits traits;
        frame.traits(traits, data);
        const auto& modes = traits.get_supported_fan_modes();
        assert(modes.size() == 2);
        assert(modes.count(climate::ClimateFanMode::CLIMATE_FAN_LOW) == 1);
        assert(modes.count(climate::ClimateFanMode::CLIMATE_FAN_HIGH) == 1);
    }
}
