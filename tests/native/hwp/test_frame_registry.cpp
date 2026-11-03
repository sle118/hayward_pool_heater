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

// Keep this executable free of concrete frame-class references. Otherwise the
// test itself could pull missing registrars out of the static archive.
#include "base_frame.h"
#include <cassert>
#include <cmath>
#include <cstring>
#include <set>
#include <string>
#include <vector>

namespace hwp = esphome::hwp;
namespace protocol = hwp::protocol;

class RegistryProbe : public hwp::BaseFrame {
  public:
    using hwp::BaseFrame::process;
};

struct Case {
    const char* name;
    std::vector<uint8_t> bytes;
};

// Packets shared with the fixture-backed test_frame_contracts contracts.
const Case cases[] = {
    {"CLOCK     ", {0xCF,0xB1,0,0,0x15,3,5,0x11,6,0,0,0xB4}},
    {"COND_1    ", {0xD1,0xB1,5,0,0,0,0,0x78,0x5E,0x77,0x1B,0xEF}},
    {"COND_1B   ", {0xD1,0xB1,0,2,0x0F,0,0,0x78,0x5E,0x77,0x1B,0xFB}},
    {"COND_2    ", {0xD2,0xB1,0x11,0x5E,0x77,0x6E,0x78,0,0x64,0,0,0xB3}},
    {"COND_2_B  ", {0xD2,0x1B,0x1D,0x28,0x15,0x0D,0xA0,0xEA,0x0C}},
    {"COND_D    ", {0xDD,0x1D,0x1D,0x19,0x11,0x1E,0,0,0x82}},
    {"CONFIG_1  ", {0x81,0xB1,0x1A,0x72,0x48,0x72,0x3D,0x3D,0x3D,0x3D,0x37,0xA3}},
    {"CONFIG_2  ", {0x82,0xB1,0x46,0x2A,0x56,0x50,0x10,0x1E,3,1,0x64,0xDF}},
    {"CONFIG_3  ", {0x83,0xB1,0x46,0x23,0x0A,0x23,0x23,0x4C,0x82,0x46,0x8C,0x8D}},
    {"CONFIG_4  ", {0x84,0xB1,0x8F,0x5A,0x50,0x50,0x64,0x78,0,0,0x78,0x12}},
    {"CONFIG_5  ", {0x85,0xB1,8,6,0x1E,0x16,0,8,0,0,0xCD,0x4D}},
    {"CONFIG_6  ", {0x86,0xB1,0,0,0,0,0,0,0,0,0,0x37}},
};

std::shared_ptr<hwp::BaseFrame> process(const Case& item, hwp::heat_pump_data_t& data) {
    RegistryProbe probe;
    std::memcpy(probe.packet.data, item.bytes.data(), item.bytes.size());
    probe.packet.data_len = item.bytes.size();
    probe.set_source(hwp::SOURCE_HEATER);
    assert(probe.packet.is_checksum_valid());
    return probe.process(data);
}

void assert_close(float a, float b) { assert(std::fabs(a-b) < 0.01f); }

int main() {
    auto& registry = hwp::BaseFrame::get_registry();
    std::fprintf(stderr, "Initial specialized registry size: %zu\n", registry.size());
    assert(registry.size() == 12);
    std::set<const hwp::BaseFrame*> identities;
    std::set<std::string> names;
    for (const auto& entry : registry) {
        assert(entry.instance);
        identities.insert(entry.instance.get());
        names.insert(entry.instance->type_string());
    }
    assert(identities.size() == 12 && names.size() == 12);

    hwp::heat_pump_data_t data;
    esphome::climate::ClimateTraits initial_traits;
    for (const auto& entry : registry) entry.instance->traits(initial_traits, data);
    assert(initial_traits.get_supported_fan_modes().empty());
    for (const auto& item : cases) {
        auto frame = process(item, data);
        assert(frame && std::strcmp(frame->type_string(), item.name) == 0);
        assert(identities.count(frame.get()) == 1);
        assert(frame->has_previous_data());
        // Repeated access must not recreate an instance or clear staged data.
        hwp::BaseFrame::initialize_registry();
        assert(&registry == &hwp::BaseFrame::get_registry());
        auto again = process(item, data);
        assert(again == frame);
        assert(registry.size() == 12);
    }
    assert(data.time.has_value());
    assert_close(data.t02_temperature_inlet.value(),
        protocol::read_cond1_inlet_temperature(cases[2].bytes.data(), 12).value());
    assert_close(data.t03_temperature_outlet.value(),
        protocol::read_cond2_temperature(cases[3].bytes.data(), 12, 3).value());
    assert_close(data.t04_temperature_coil.value(),
        protocol::read_cond2_temperature(cases[3].bytes.data(), 12, 4).value());
    assert(data.S02_water_flow.has_value());
    assert(data.fan_mode->to_raw() ==
        protocol::read_conf2_f01_fan_mode(cases[7].bytes.data(), 12).value());
    assert_close(data.f12_min_fan_voltage_pct.value(),
        protocol::read_conf1_f12_min_fan_voltage_pct(cases[6].bytes.data(), 12).value());
    assert_close(data.r09_max_cooling_setpoint.value(), 35.0f);
    assert_close(data.f02_fan_high_speed_cool_setpoint.value(),
        protocol::read_conf4_fan_parameter(cases[9].bytes.data(), 12, 2).value());
    assert_close(data.d05_min_economy_defrost_time_minutes.value(),
        protocol::read_conf5_d05_min_economy_defrost_time_minutes(cases[10].bytes.data(), 12).value());
    assert(data.d06_defrost_eco_mode.has_value());

    const float outlet = data.t03_temperature_outlet.value();
    Case unknown{"", {0xAB,0xB1,0,0,0,0,0,0,0,0,0,0}};
    RegistryProbe checksum;
    std::memcpy(checksum.packet.data, unknown.bytes.data(), unknown.bytes.size());
    checksum.packet.data_len = unknown.bytes.size();
    checksum.packet.set_checksum();
    unknown.bytes.back() = checksum.packet.data[11];
    auto fallback = process(unknown, data);
    assert(fallback && std::string(fallback->type_string()).find("TYPE_") == 0);
    hwp::BaseFrame::initialize_registry();
    assert(registry.size() == 13);
    assert(process(unknown, data) == fallback);
    assert(registry.size() == 13);
    assert_close(data.t03_temperature_outlet.value(), outlet);
    assert(identities.count(process(cases[3], data).get()) == 1);
    assert(registry.size() == 13);
}
