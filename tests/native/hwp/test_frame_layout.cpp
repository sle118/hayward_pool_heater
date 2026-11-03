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
// Compare production layouts with independent wire-byte positions. Synthetic
// patterns exercise representation only; they make no claims about heater settings.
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

#include <array>
#include <cassert>
#include <bitset>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <set>
#include <sstream>
#include <string>
#include <type_traits>
#include <vector>

namespace hwp = esphome::hwp;
size_t failures = 0;
std::string context;
std::set<std::string> reported;

void equal(unsigned actual, unsigned expected, const char* field) {
    if (actual == expected) return;
    if (reported.insert(field).second)
        std::fprintf(stderr, "%s: %s: got 0x%X, expected 0x%X\n",
            context.c_str(), field, actual, expected);
    ++failures;
}

class DispatchProbe : public hwp::BaseFrame {
  public:
    using hwp::BaseFrame::process;
};

// Each list explicitly specifies wire order, independently of offsetof(). All
// ten-byte payloads skip raw byte 0; short payloads must stop before checksum 8.
std::vector<unsigned> members(const hwp::clock_time_t& d) {
    return {d.id, d.reserved1, d.reserved2, d.year, d.month, d.day,
        d.hour, d.minute, d.reserved3, d.reserved4};
}
std::vector<unsigned> members(const hwp::conditions_1_t& d) {
    return {d.id, d.reserved_1.raw, d.reserved_2.raw, d.reserved_3.raw,
        d.reserved_4.raw, d.reserved_5.raw, d.reserved_6.raw, d.reserved_7.raw,
        d.t02_temperature.raw, d.reserved_8.raw};
}
std::vector<unsigned> members(const hwp::conditions_1b_t& d) {
    return {d.id, d.reserved_1.raw, d.reserved_2.raw, d.raw_byte_2.raw,
        d.reserved_4.raw, d.reserved_5.raw, d.reserved_6.raw, d.reserved_7.raw,
        d.t02_temperature.raw, d.reserved_8.raw};
}
std::vector<unsigned> members(const hwp::conditions2_t& d) {
    return {d.id, d.reserved_1.raw, d.reserved_2.raw, d.t03_temperature.raw,
        d.t06_temperature_exhaust.raw, d.t04_temperature_coil.raw, d.reserved_5.raw,
        d.temperature_4.raw, d.reserved_7.raw, d.reserved_8.raw};
}
std::vector<unsigned> members(const hwp::conditions2b_t& d) {
    return {d.reserved_1.raw, d.reserved_2.raw, d.reserved_3.raw, d.reserved_4.raw,
        d.reserved_5.raw, d.reserved_6.raw, d.reserved_7.raw};
}
// Only these seven bytes occur before the captured short DD checksum.
// sizeof() and tail-poison checks below catch additional out-of-payload members.
std::vector<unsigned> members(const hwp::cond_d_t& d) {
    return {d.id, d.unknown_1.raw, d.unknown_2.raw, d.unknown_3.raw,
        d.unknown_4.raw, d.unknown_5.raw, d.unknown_6.raw};
}
std::vector<unsigned> members(const hwp::conf_1_t& d) {
    return {d.id, d.mode.raw.raw, d.r01_setpoint_cooling.raw, d.r02_setpoint_heating.raw,
        d.r03_setpoint_auto.raw, d.r04_return_diff_cooling.raw,
        d.r05_shutdown_temp_diff_when_cooling.raw, d.r06_return_diff_heating.raw,
        d.r07_shutdown_diff_heating.raw, d.f12_min_fan_voltage_pct.raw};
}
std::vector<unsigned> members(const hwp::conf_2_t& d) {
    return {d.id, d.fan_mode.raw.raw, d.d01_defrost_start.raw, d.d02_defrost_end.raw,
        d.d03_defrosting_cycle_time_minutes.raw, d.d04_max_defrost_time_minutes.raw,
        d.unknown_5.raw, d.unknown_6.raw, d.unknown_7.raw, d.f13_max_fan_voltage_pct.raw};
}
std::vector<unsigned> members(const hwp::conf_3_t& d) {
    return {d.id, d.unknown_1.raw, d.unknown_2.raw, d.unknown_3.raw, d.unknown_4.raw,
        d.unknown_5.raw, d.r08_min_cool_setpoint.raw, d.r09_max_cooling_setpoint.raw,
        d.r10_min_heating_setpoint.raw, d.r11_max_heating_setpoint.raw};
}
std::vector<unsigned> members(const hwp::conf_4_t& d) {
    return {d.id, d.f02_fan_high_speed_cool_setpoint.raw,
        d.f03_fan_low_speed_temp_in_cooling_set_point.raw,
        d.f04_fan_stop_temp_in_cooling_set_point.raw,
        d.f05_fan_high_speed_temp_in_heating_set_point.raw,
        d.f06_fan_low_speed_temp_in_heating_set_point.raw,
        d.f07_fan_stop_temp_in_heating_set_point.raw,
        d.f08_fan_low_speed_running_time.raw, d.f09_fan_stop_low_speed_running_time.raw,
        d.unknown.raw};
}
std::vector<unsigned> members(const hwp::conf_5_t& d) {
    // Split the two-byte wire value independently of its host integer storage.
    const auto value = d.U02_pulses_per_liter.decode();
    return {d.id, d.flags_a.raw_byte_2.raw, d.d05_min_economy_defrost_time_minutes.raw,
        d.unknown_4.raw, d.unknown_5.raw, d.unknown_6.raw, d.unknown_7.raw,
        d.unknown_8.raw, static_cast<unsigned>(value >> 8),
        static_cast<unsigned>(value & 0xFF)};
}
std::vector<unsigned> members(const hwp::conf_6_t& d) {
    return {d.id, d.unknown_1.raw, d.unknown_2.raw, d.unknown_3.raw, d.unknown_4.raw,
        d.unknown_5.raw, d.unknown_6.raw, d.unknown_7.raw, d.unknown_8.raw, d.unknown_9.raw};
}

void bits(const hwp::bits_details_t& d, uint8_t raw) {
    const unsigned values[] = {d.unknown_1, d.unknown_2, d.unknown_3, d.unknown_4,
        d.unknown_5, d.unknown_6, d.unknown_7, d.unknown_8};
    for (size_t i = 0; i < 8; ++i) equal(values[i], (raw >> i) & 1, "bits_details bit");
}
void bits(const hwp::hp_mode_t& d, uint8_t raw) {
    const unsigned values[] = {d.power, d.h02_unknown, d.h02_enable_auto,
        d.h02_heating_only, d.heat, d.auto_mode, d.unknown_4, d.unknown_5};
    for (size_t i = 0; i < 8; ++i) equal(values[i], (raw >> i) & 1, "CONFIG_1 mode bit");
}
void bits(const hwp::fanmode_details_t& d, uint8_t raw) {
    equal(d.unknown_x, raw & 7, "CONFIG_2 low bits");
    equal(d.f10_speed_source, (raw >> 3) & 1, "CONFIG_2 F10 bit");
    equal(d.mode, raw >> 4, "CONFIG_2 F01 nibble");
}
void bits(const hwp::conf_5_byte_2_t& d, uint8_t raw) {
    const unsigned values[] = {d.unknown_1, d.unknown_2, d.U01_flow_meter,
        d.f11_speed_control_module_disabled, d.unknown_5, d.unknown_6,
        d.d06_defrost_eco_mode, d.unknown_8};
    for (size_t i = 0; i < 8; ++i) equal(values[i], (raw >> i) & 1, "CONFIG_5 flag bit");
}

template<typename T> void bit_fields(const T&, const hwp::hp_packetdata_t&) {}
void bit_fields(const hwp::conditions_1b_t& d, const hwp::hp_packetdata_t& p) {
    equal(d.bits_1, p.data[4] & 1, "COND_1B low bit");
    equal(d.S02_water_flow, (p.data[4] >> 1) & 1, "COND_1B water-flow bit");
    equal(d.bits_3_8, p.data[4] >> 2, "COND_1B upper bits");
}
void bit_fields(const hwp::conf_1_t& d, const hwp::hp_packetdata_t& p) { bits(d.mode, p.data[2]); }
void bit_fields(const hwp::conf_2_t& d, const hwp::hp_packetdata_t& p) { bits(d.fan_mode, p.data[2]); }
void bit_fields(const hwp::conf_5_t& d, const hwp::hp_packetdata_t& p) { bits(d.flags_a, p.data[2]); }

template<typename T> void check_payload(const T& data, const hwp::hp_packetdata_t& packet) {
    const auto bytes = members(data);
    equal(bytes.size(), packet.data_len - 2, "named payload byte count");
    equal(sizeof(T), packet.data_len - 2, "payload struct size excludes header/checksum");
    for (size_t i = 0; i < bytes.size() && i + 1 < packet.data_len - 1u; ++i) {
        const auto field = "named payload byte at raw[" + std::to_string(i + 1) + "]";
        equal(bytes[i], packet.data[i + 1], field.c_str());
    }
    bit_fields(data, packet);
}

template<typename Frame> void check_frame(Frame& frame, const hwp::BaseFrame& base) {
    using Payload = std::remove_reference_t<decltype(frame.data())>;
    assert(frame.data_.has_value());
    check_payload(frame.data(), base.packet);
    // Exercise explicit conversion separately from CLASS_DEFAULT_IMPL::stage().
    check_payload(base.packet.as_type<Payload>(), base.packet);
    frame.finalize();
    equal(frame.packet.data_len, base.packet.data_len, "finalize preserves packet length");
    for (size_t i = 0; i < sizeof(base.packet.data); ++i)
        equal(frame.packet.data[i], base.packet.data[i], "finalize preserves wire and unused tail bytes");
    assert(frame.packet.is_checksum_valid());

    // The same valid short wire packet with different unused backing bytes must
    // produce the same payload snapshot.
    auto poisoned = base;
    for (size_t i = base.packet.data_len; i < sizeof(base.packet.data); ++i)
        poisoned.packet.data[i] ^= 0xFF;
    Frame alternate;
    alternate.stage(poisoned);
    frame.stage(base);
    equal(std::memcmp(&alternate.data(), &frame.data(), sizeof(Payload)) == 0,
        1, "unused backing bytes excluded from decoded snapshot");

    // data_ is a snapshot, not a live view: raw mutation takes effect on stage.
    const Payload snapshot = frame.data();
    frame.packet.data[5] ^= 0x41;
    assert(std::memcmp(&frame.data(), &snapshot, sizeof(Payload)) == 0);

    // Transfer and re-stage must update the snapshot without aliasing old data.
    frame.stage(base);
    frame.transfer();
    auto changed = base;
    changed.packet.data[5] ^= 0x41;
    changed.packet.set_checksum();
    const Payload before = frame.data();
    frame.stage(changed);
    check_payload(frame.data(), changed.packet);
    assert(frame.prev_data_.has_value());
    assert(std::memcmp(&*frame.prev_data_, &before, sizeof(Payload)) == 0);
    check_payload(frame.data(), frame.packet);
}

bool dispatch_and_check(DispatchProbe& probe, std::set<size_t>& covered) {
    hwp::heat_pump_data_t data;
    auto base = static_cast<const hwp::BaseFrame&>(probe);
    auto frame = probe.process(data);
    assert(frame);
#define CHECK_FRAME(Type) \
    if (frame->get_type_id() == hwp::Type::class_type_id) { \
        auto typed = std::dynamic_pointer_cast<hwp::Type>(frame); \
        assert(typed); covered.insert(frame->get_type_id()); \
        check_frame(*typed, base); return true; \
    }
    CHECK_FRAME(FrameClock)
    CHECK_FRAME(FrameConditions1)
    CHECK_FRAME(FrameConditions1B)
    CHECK_FRAME(FrameConditions2)
    CHECK_FRAME(FrameConditions2B)
    CHECK_FRAME(FrameConditionsD)
    CHECK_FRAME(FrameConf1)
    CHECK_FRAME(FrameConf2)
    CHECK_FRAME(FrameConf3)
    CHECK_FRAME(FrameConf4)
    CHECK_FRAME(FrameConf5)
    CHECK_FRAME(FrameConf6)
#undef CHECK_FRAME
    return false;
}

void envelope(const hwp::hp_packetdata_t& p) {
    if (p.is_short_frame()) {
        equal(p.short_f.frame_type, p.data[0], "short.frame_type");
        for (size_t i = 0; i < 7; ++i)
            equal(p.short_f.payload[i], p.data[i + 1], "short.payload byte");
        equal(p.short_f.checksum, p.data[8], "short.checksum");
    } else {
        equal(p.long_f.frame_type, p.data[0], "long.frame_type");
        for (size_t i = 0; i < 10; ++i)
            equal(p.long_f.payload[i], p.data[i + 1], "long.payload byte");
        equal(p.long_f.checksum, p.data[11], "long.checksum");
    }
}

// These are address/layout contracts, so do not derive expected offsets from the
// members being tested. Runtime checks keep the known-bad baseline executable.
void envelope_offsets_and_writes() {
    context = "envelope offsets";
    equal(sizeof(hwp::short_frame_t), 9, "short envelope size");
    equal(sizeof(hwp::long_frame_t), 12, "long envelope size");
    equal(offsetof(hwp::short_frame_t, frame_type), 0, "short type offset");
    equal(offsetof(hwp::short_frame_t, payload), 1, "short payload offset");
    equal(offsetof(hwp::short_frame_t, checksum), 8, "short checksum offset");
    equal(offsetof(hwp::long_frame_t, frame_type), 0, "long type offset");
    equal(offsetof(hwp::long_frame_t, payload), 1, "long payload offset");
    equal(offsetof(hwp::long_frame_t, checksum), 11, "long checksum offset");
    equal(offsetof(hwp::hp_packetdata_t, data_len), 12, "packet length outside wire storage");
    for (unsigned length : {9, 12}) {
        for (size_t index = 0; index < length; ++index) {
            context = "named envelope write length " + std::to_string(length) +
                " byte " + std::to_string(index);
            hwp::hp_packetdata_t packet{};
            std::memset(packet.data, 0xA5, sizeof(packet.data));
            packet.data_len = length;
            if (length == 9) {
                if (index == 0) packet.short_f.frame_type = 0x3C;
                else if (index == 8) packet.short_f.checksum = 0x3C;
                else packet.short_f.payload[index - 1] = 0x3C;
            } else {
                if (index == 0) packet.long_f.frame_type = 0x3C;
                else if (index == 11) packet.long_f.checksum = 0x3C;
                else packet.long_f.payload[index - 1] = 0x3C;
            }
            for (size_t i = 0; i < sizeof(packet.data); ++i)
                equal(packet.data[i], i == index ? 0x3C : 0xA5,
                    "named write changes only intended wire byte");
            equal(packet.data_len, length, "named write preserves packet length");
        }
    }
}

unsigned independent_checksum(const hwp::hp_packetdata_t& packet) {
    unsigned sum = 0;
    for (size_t i = packet.data_len == 9 ? 1 : 0; i + 1 < packet.data_len; ++i)
        sum += packet.data[i];
    return sum & 0xFF;
}

void checksum_contracts(const hwp::hp_packetdata_t& packet) {
    const auto expected = independent_checksum(packet);
    equal(packet.calculate_checksum(), expected, "checksum sum contract");
    equal(packet.bus_checksum(), expected, "bus checksum contract");
    equal(&packet.get_checksum_byte_ref() == packet.data + packet.data_len - 1, 1,
        "const checksum reference position");
    auto changed = packet;
    equal(&changed.get_checksum_byte_ref() == changed.data + changed.data_len - 1, 1,
        "mutable checksum reference position");
    changed.data[2] ^= 1;
    equal(changed.is_checksum_valid(), 0, "payload corruption rejected");
    const auto before = changed;
    changed.set_checksum();
    equal(changed.data[changed.data_len - 1], independent_checksum(changed),
        "checksum repair value");
    equal(changed.is_checksum_valid(), 1, "checksum repair accepted");
    for (size_t i = 0; i < sizeof(changed.data); ++i)
        if (i != changed.data_len - 1u)
            equal(changed.data[i], before.data[i], "checksum repair changes only checksum");
    equal(changed.data_len, packet.data_len, "checksum repair preserves length");
    std::ostringstream suffix;
    suffix << "calculated:" << std::hex << std::setw(2) << std::setfill('0') << expected
        << " from struct " << std::setw(2) << expected;
    equal(packet.explain_checksum().find(suffix.str()) != std::string::npos, 1,
        "checksum explanation reports actual wire checksum");
}

std::string strip_ansi(const std::string& text) {
    std::string result;
    for (size_t i = 0; i < text.size(); ++i) {
        if (text[i] != '\033') { result += text[i]; continue; }
        if (i + 1 < text.size() && text[i + 1] == '[') {
            i += 2;
            while (i < text.size() && (text[i] < '@' || text[i] > '~')) ++i;
        }
    }
    return result;
}

// DD's ID is not printed as an unknown field. Only raw[2..7] belongs in this
// decoded formatter; raw[8] is checksum and raw[9..11] is not on the wire.
std::string expected_dd_format(const hwp::hp_packetdata_t& packet) {
    std::string result = "[";
    for (size_t i = 2; i <= 7; ++i) {
        if (i != 2) result += ", ";
        result += std::bitset<8>(packet.data[i]).to_string();
    }
    return result + "]";
}

void condd_contracts(const DispatchProbe& capture) {
    const auto saved_context = context;
    hwp::FrameConditionsD frame;
    for (unsigned length = 0; length <= 12; ++length) {
        auto candidate = capture;
        candidate.packet.data_len = length;
        context = "COND_D matcher length " + std::to_string(length);
        equal(frame.matches(candidate), length == 9, "COND_D matches only nine-byte packets");
    }
    auto wrong_type = capture;
    wrong_type.packet.data[0] = 0xD2;
    equal(frame.matches(wrong_type), 0, "COND_D rejects other short frame families");

    context = "COND_D payload equality and formatter";
    frame.stage(capture);
    equal(frame.is_changed(), 1, "COND_D first payload changed");
    frame.transfer();
    equal(frame.is_changed(), 0, "COND_D transferred payload unchanged");
    const auto expected = expected_dd_format(capture.packet);
    equal(strip_ansi(frame.format(true)) == expected, 1,
        "COND_D formatter excludes checksum and backing tail");
    equal(strip_ansi(frame.format_prev()) == expected, 1,
        "COND_D previous formatter excludes checksum and backing tail");
    // Stage directly to isolate payload equality from checksum validity; the
    // checksum corruption/repair contract above separately covers rejection.
    auto checksum_only = capture;
    checksum_only.packet.data[8] ^= 0x5A;
    frame.stage(checksum_only);
    equal(frame.is_changed(), 0, "COND_D checksum excluded from payload equality");
    equal(strip_ansi(frame.format()) == expected, 1,
        "COND_D formatter excludes changed checksum");
    auto poison = capture;
    for (size_t i = 9; i < sizeof(poison.packet.data); ++i) poison.packet.data[i] ^= 0xFF;
    frame.stage(poison);
    equal(frame.is_changed(), 0, "COND_D backing tail does not trigger changed state");
    equal(strip_ansi(frame.format()) == expected, 1,
        "COND_D formatter ignores backing tail");
    for (size_t i = 1; i <= 7; ++i) {
        auto changed = capture;
        changed.packet.data[i] ^= 0x80;
        changed.packet.set_checksum();
        frame.stage(capture);
        frame.transfer();
        frame.stage(changed);
        equal(frame.is_changed(), 1, "COND_D detects every actual payload byte change");
        equal(strip_ansi(frame.format_prev()) == expected, 1,
            "COND_D previous formatter retains old payload");
        equal(strip_ansi(frame.format()) == expected_dd_format(changed.packet), 1,
            "COND_D current formatter reflects changed payload only");
        if (i != 1)
            equal(frame.format().find(hwp::CS::invert) != std::string::npos, 1,
                "COND_D real field change highlighted");
        frame.transfer();
        equal(frame.is_changed(), 0, "COND_D transfer accepts new payload");
    }

    // Exercise the proposed long-DD generic fallback through production lookup,
    // alternating lengths so fallback registration cannot steal short dispatch.
    auto long_dd = capture;
    long_dd.packet.data_len = 12;
    for (size_t i = 8; i < 11; ++i) long_dd.packet.data[i] = 0x60 + i;
    long_dd.packet.set_checksum();
    hwp::heat_pump_data_t data;
    data.t02_temperature_inlet = 17.5f;
    auto& registry = hwp::BaseFrame::get_registry();
    const auto before_count = registry.size();
    std::shared_ptr<hwp::BaseFrame> fallback;
    for (auto source : {hwp::SOURCE_HEATER, hwp::SOURCE_CONTROLLER}) {
        for (unsigned repeat = 0; repeat < 2; ++repeat) {
            context = "COND_D long/short dispatch";
            auto short_dd = capture;
            short_dd.set_source(source);
            auto specialized = short_dd.process(data);
            equal(specialized->get_type_id(), hwp::FrameConditionsD::class_type_id,
                "short DD retains specialized dispatch");
            long_dd.set_source(source);
            auto generic = long_dd.process(data);
            if (!fallback) fallback = generic;
            equal(generic == fallback, 1, "long DD reuses fallback instance");
            equal(data.t02_temperature_inlet.value() == 17.5f, 1,
                "DD dispatch preserves previously decoded heater values");
            equal(generic->get_type_id() != hwp::FrameConditionsD::class_type_id, 1,
                "long DD dispatches to generic fallback");
            equal(std::string(generic->type_string()).find("TYPE_") == 0, 1,
                "long DD generic name");
            equal(std::memcmp(generic->packet.data, long_dd.packet.data, 12) == 0, 1,
                "long DD generic fallback retains all wire bytes");
            equal(generic->packet.data_len, 12, "long DD fallback retains length");
            equal(registry.size(), before_count + 1, "one long DD fallback registered");
        }
    }
    context = saved_context;
}

void exhaustive_union_checks() {
    for (unsigned raw = 0; raw <= 255; ++raw) {
        context = "exhaustive union value " + std::to_string(raw);
        hwp::bits_details_t generic{}; generic.raw = raw; bits(generic, raw);
        hwp::hp_mode_t mode{}; mode.raw.raw = raw; bits(mode, raw);
        hwp::fanmode_details_t fan{}; fan.raw.raw = raw; bits(fan, raw);
        hwp::conf_5_byte_2_t flags{}; flags.raw_byte_2.raw = raw; bits(flags, raw);
        hwp::conditions_1b_t flow{}; flow.raw_byte_2.raw = raw;
        equal(flow.S02_water_flow, (raw >> 1) & 1, "water-flow bit");
        hwp::temperature_t temperature{}; temperature.raw = raw;
        equal(temperature.decimal, raw & 1, "temperature decimal");
        equal(temperature.integer, (raw >> 1) & 31, "temperature integer");
        equal(temperature.offset, (raw >> 6) & 1, "temperature offset");
        equal(temperature.negative, raw >> 7, "temperature sign");
        hwp::temperature_extended_t extended{}; extended.raw = raw;
        equal(extended.decimal, raw & 1, "extended decimal");
        equal(extended.integer, raw >> 1, "extended integer");
        hwp::decimal_number_t decimal{}; decimal.raw = raw;
        equal(decimal.decimal, raw & 1, "decimal half");
        equal(decimal.integer, (raw >> 1) & 63, "decimal integer");
        equal(decimal.negative, raw >> 7, "decimal sign");

        // Writing a named member must preserve every unrelated bit.
        mode.heat ^= 1; equal(mode.raw.raw, raw ^ 0x10, "mode bit write");
        fan.f10_speed_source ^= 1; equal(fan.raw.raw, raw ^ 8, "F10 bit write");
        fan.mode = (raw >> 4) ^ 15;
        equal(fan.raw.raw, raw ^ 0xF8, "F01 nibble write");
        flags.d06_defrost_eco_mode ^= 1;
        equal(flags.raw_byte_2.raw, raw ^ 0x40, "D06 bit write");
        flow.S02_water_flow ^= 1;
        equal(flow.raw_byte_2.raw, raw ^ 2, "water-flow bit write");
    }
}

int main(int argc, char** argv) {
    assert(argc == 2);
    exhaustive_union_checks();
    envelope_offsets_and_writes();
    std::ifstream fixtures(argv[1]);
    assert(fixtures.is_open());
    size_t packets = 0, skipped = 0;
    bool checked_dd_contracts = false;
    std::set<size_t> captured, synthetic;
    std::string line;
    while (std::getline(fixtures, line)) {
        std::istringstream input(line);
        std::string source;
        unsigned length, value;
        input >> context >> source >> length;
        assert(input && (length == 9 || length == 12));
        DispatchProbe probe;
        // Poison unused backing bytes: short packets must not interpret these.
        std::memset(probe.packet.data, 0xA5, sizeof(probe.packet.data));
        probe.packet.data_len = length;
        for (size_t i = 0; i < length; ++i) {
            input >> std::hex >> value;
            assert(input && value <= 255);
            probe.packet.data[i] = value;
        }
        probe.set_source(source == "controller" ? hwp::SOURCE_CONTROLLER : hwp::SOURCE_HEATER);
        assert(probe.packet.is_checksum_valid());
        envelope(probe.packet);
        checksum_contracts(probe.packet);
        if (context == "hwp_hardware_log_2025_06_24/hardware-cond-d-short") {
            condd_contracts(probe);
            checked_dd_contracts = true;
        }
        if (dispatch_and_check(probe, captured)) ++packets; else ++skipped;
    }
    assert(checked_dd_contracts);
    equal(captured.size(), 12, "captured specialized class coverage");

    // Distinct bytes including 0x1A at raw[10] exercise the issue's comparison
    // shape without claiming this fabricated packet came from the reporter.
    const std::array<uint8_t, 12> types = {0xCF, 0xD1, 0xD1, 0xD2, 0xD2,
        0xDD, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86};
    for (size_t kind = 0; kind < types.size(); ++kind) {
        for (uint8_t poison : {0x00, 0xA5, 0xFF}) {
            context = "synthetic class " + std::to_string(kind) + " tail " + std::to_string(poison);
            DispatchProbe probe;
            std::memset(probe.packet.data, poison, sizeof(probe.packet.data));
            probe.packet.data_len = kind == 4 || kind == 5 ? 9 : 12;
            probe.packet.data[0] = types[kind];
            for (size_t i = 1; i < probe.packet.data_len - 1u; ++i)
                probe.packet.data[i] = static_cast<uint8_t>(0x21 + i * 13);
            if (kind == 1) probe.packet.data[2] = 5;
            if (kind == 2) probe.packet.data[2] = 0;
            if (probe.packet.data_len == 12) probe.packet.data[10] = 0x1A;
            probe.packet.set_checksum();
            probe.set_source(hwp::SOURCE_HEATER);
            envelope(probe.packet);
            assert(dispatch_and_check(probe, synthetic));
        }
    }
    equal(synthetic.size(), 12, "synthetic specialized class coverage");
    std::fprintf(stderr, "Frame layout: %zu fixture packets, %zu generic packets, "
        "%zu classes, 36 synthetic packets, 256 union patterns; %zu failures\n",
        packets, skipped, captured.size(), failures);
    assert(failures == 0);
}
