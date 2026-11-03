/**
 *
 * Copyright (c) 2024 S. Leclerc (sle118@hotmail.com)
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

#pragma once
#include <cstring>
#include "base_frame.h"
#include "hwp_logger_adapter.h"
#include "hwp_rmt_adapter.h"


namespace esphome {
  namespace hwp {
    static constexpr char TAG_DECODING[] = "hwp.decoding";
    class Decoder : public BaseFrame {
    public:
      Decoder();
      Decoder(const Decoder& other);
      Decoder& operator=(const Decoder& other);

      void reset(const char* msg = "");
      std::shared_ptr<BaseFrame> finalize(heat_pump_data_t& hp_data);
      bool is_valid() const;
      void append_bit(bool long_duration);
      void start_new_frame();
      static int32_t get_high_duration(const hwp_pulse_symbol_t* item);
      static uint32_t get_low_duration(const hwp_pulse_symbol_t* item);
      static bool matches_duration(uint32_t target_us, uint32_t actual_us);
      static bool is_start_frame(const hwp_pulse_symbol_t* item);
      static bool is_long_bit(const hwp_pulse_symbol_t* item);
      static bool is_short_bit(const hwp_pulse_symbol_t* item);
      static bool is_frame_end(const hwp_pulse_symbol_t* item);
      bool is_started() const;
      void set_started(bool value);
      void debug(const char* msg = "");
      bool is_complete() const;
      using BaseFrame::is_changed;
      void is_changed(const BaseFrame& frame);
      uint32_t passes_count;
      bool is_finalized() const { return finalized; }
    private:
      uint8_t current_byte_value;
      uint8_t bit_current_index;
      bool started;
    };

  }  // namespace hwp
}  // namespace esphome
