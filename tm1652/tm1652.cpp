#include "tm1652.h"

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <cstring>

#include "esphome/core/helpers.h"
#include "esphome/core/log.h"

namespace esphome::tm1652 {

static const char *const TAG = "display.tm1652";
static const uint8_t TM1652_CMD_ADDRESS = 0x08;
static const uint8_t TM1652_CMD_CONTROL = 0x18;
static const uint8_t TM1652_DOT = 0x80;

// 0-9, A-Z, blank, dash, degree. Segment order is DP,G,F,E,D,C,B,A.
static const uint8_t TM1652_FONT[] PROGMEM = {
    0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F,
    0x77, 0x7C, 0x39, 0x5E, 0x79, 0x71, 0x3D, 0x76, 0x06, 0x1E,
    0x76, 0x38, 0x55, 0x54, 0x3F, 0x73, 0x67, 0x50, 0x6D, 0x78,
    0x3E, 0x1C, 0x2A, 0x76, 0x6E, 0x5B, 0x00, 0x40, 0x63,
};

void TM1652Display::setup() {
  this->check_uart_settings(19200, 1, uart::UART_CONFIG_PARITY_ODD, 8);
  this->clear();
  this->display();
  this->write_brightness_();
}

void TM1652Display::dump_config() {
  ESP_LOGCONFIG(TAG, "TM1652:");
  ESP_LOGCONFIG(TAG, "  Intensity: %u", this->intensity_);
  ESP_LOGCONFIG(TAG, "  Drive current: %u", this->drive_current_);
  LOG_UPDATE_INTERVAL(this);
}

float TM1652Display::get_setup_priority() const { return setup_priority::PROCESSOR; }

void TM1652Display::update() {
  this->clear();
  if (this->writer_.has_value())
    (*this->writer_)(*this);
  this->display();
}

void TM1652Display::clear() { memset(this->buffer_, 0, sizeof(this->buffer_)); }

void TM1652Display::display() {
  uint8_t data[5] = {TM1652_CMD_ADDRESS, this->buffer_[0], this->buffer_[1], this->buffer_[2], this->buffer_[3]};
  ESP_LOGVV(TAG, "Display %02X %02X %02X %02X", this->buffer_[0], this->buffer_[1], this->buffer_[2],
            this->buffer_[3]);
  this->write_array(data, sizeof(data));
  this->flush();
  delay(3);
}

void TM1652Display::write_brightness_() {
  // 1. Grid drive duty ratio (B7..B4) mapping from intensity (0..15)
  uint8_t duty = this->intensity_;
  uint8_t duty_bits = ((duty & 0x01) << 7) |
                      ((duty & 0x02) << 5) |
                      ((duty & 0x04) << 3) |
                      ((duty & 0x08) << 1);

  // 2. Segment drive current (B3..B1) mapping from drive_current (1..8 -> code 0..7)
  uint8_t current = this->drive_current_ - 1;
  uint8_t current_bits = ((current & 0x01) << 3) |
                         ((current & 0x02) << 1) |
                         ((current & 0x04) >> 1);

  // 3. Display mode (B0) is 0 for 8 segments x 5 grids
  uint8_t mode_bits = 0;

  uint8_t control_byte = duty_bits | current_bits | mode_bits;
  uint8_t data[2] = {TM1652_CMD_CONTROL, control_byte};
  this->write_array(data, sizeof(data));
  this->flush();
  delay(3);
}

void TM1652Display::set_brightness(float brightness) {
  this->set_intensity(static_cast<uint8_t>(clamp(brightness, 0.0f, 1.0f) * 15.0f));
  this->write_brightness_();
}

uint8_t TM1652Display::encode_char_(char value) {
  if (value >= '0' && value <= '9')
    return progmem_read_byte(&TM1652_FONT[value - '0']);
  if (value >= 'A' && value <= 'Z')
    return progmem_read_byte(&TM1652_FONT[10 + value - 'A']);
  if (value >= 'a' && value <= 'z')
    return progmem_read_byte(&TM1652_FONT[10 + value - 'a']);
  if (value == ' ')
    return progmem_read_byte(&TM1652_FONT[36]);
  if (value == '-')
    return progmem_read_byte(&TM1652_FONT[37]);
  if (value == '*' || value == '~')
    return progmem_read_byte(&TM1652_FONT[38]);
  return 0;
}

uint8_t TM1652Display::print(uint8_t start_pos, const char *str) {
  uint8_t pos = start_pos;
  while (*str != '\0') {
    if (*str == '.') {
      if (pos > start_pos)
        this->buffer_[pos - 1] |= TM1652_DOT;
      str++;
      continue;
    }
    if (*str == ':') {
      if (pos > start_pos) {
        this->buffer_[pos - 1] |= TM1652_DOT;
        if (pos < sizeof(this->buffer_))
          this->buffer_[pos] |= TM1652_DOT;
      }
      str++;
      continue;
    }

    if (pos >= sizeof(this->buffer_)) {
      ESP_LOGW(TAG, "String is too long for the four-digit display");
      break;
    }

    uint8_t data = this->encode_char_(*str);
    if (data == 0 && *str != ' ')
      ESP_LOGW(TAG, "Character '%c' has no TM1652 representation", *str);
    this->buffer_[pos] = data | (this->buffer_[pos] & TM1652_DOT);
    pos++;
    str++;
  }
  return pos - start_pos;
}

uint8_t TM1652Display::print(const char *str) { return this->print(0, str); }

void TM1652Display::set_buffer(const uint8_t *data, uint8_t length) {
  uint8_t len = std::min(length, static_cast<uint8_t>(sizeof(this->buffer_)));
  memcpy(this->buffer_, data, len);
}

uint8_t TM1652Display::printf(uint8_t pos, const char *format, ...) {
  va_list args;
  va_start(args, format);
  char buffer[64];
  int result = vsnprintf(buffer, sizeof(buffer), format, args);
  va_end(args);
  return result > 0 ? this->print(pos, buffer) : 0;
}

uint8_t TM1652Display::printf(const char *format, ...) {
  va_list args;
  va_start(args, format);
  char buffer[64];
  int result = vsnprintf(buffer, sizeof(buffer), format, args);
  va_end(args);
  return result > 0 ? this->print(buffer) : 0;
}

uint8_t TM1652Display::strftime(uint8_t pos, const char *format, ESPTime time) {
  char buffer[64];
  size_t result = time.strftime(buffer, sizeof(buffer), format);
  return result > 0 ? this->print(pos, buffer) : 0;
}

uint8_t TM1652Display::strftime(const char *format, ESPTime time) { return this->strftime(0, format, time); }

}  // namespace esphome::tm1652
