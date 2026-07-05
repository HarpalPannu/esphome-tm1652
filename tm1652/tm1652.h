#pragma once

#include "esphome/components/display/display.h"
#include "esphome/components/uart/uart.h"
#include "esphome/core/component.h"
#include "esphome/core/helpers.h"
#include "esphome/core/time.h"

namespace esphome::tm1652 {

class TM1652Display;
using tm1652_writer_t = display::DisplayWriter<TM1652Display>;

class TM1652Display : public PollingComponent, public uart::UARTDevice {
 public:
  void setup() override;
  void dump_config() override;
  void update() override;
  float get_setup_priority() const override;

  void set_writer(tm1652_writer_t &&writer) { this->writer_ = writer; }
  void set_intensity(uint8_t intensity) { this->intensity_ = clamp<uint8_t>(intensity, 0, 15); }
  void set_drive_current(uint8_t drive_current) { this->drive_current_ = clamp<uint8_t>(drive_current, 1, 8); }
  void set_brightness(float brightness);

  uint8_t print(uint8_t pos, const char *str);
  uint8_t print(const char *str);
  uint8_t printf(uint8_t pos, const char *format, ...) __attribute__((format(printf, 3, 4)));
  uint8_t printf(const char *format, ...) __attribute__((format(printf, 2, 3)));
  uint8_t strftime(uint8_t pos, const char *format, ESPTime time) __attribute__((format(strftime, 3, 0)));
  uint8_t strftime(const char *format, ESPTime time) __attribute__((format(strftime, 2, 0)));

  void set_buffer(const uint8_t *data, uint8_t length);
  void clear();
  void display();

 protected:
  static uint8_t encode_char_(char value);
  void write_brightness_();

  uint8_t intensity_{7};
  uint8_t drive_current_{4};
  uint8_t buffer_[4]{};
  tm1652_writer_t writer_{};
};

}  // namespace esphome::tm1652
