#pragma once

#include "esphome/core/component.h"
#include "esphome/components/i2c/i2c.h"
#include "esphome/core/hal.h"

namespace esphome::xl9535
{
  class Device : public Component, public i2c::I2CDevice
  {
  public:
    enum class Registers_e : uint8_t
    {
      INPUT_PORT_0_REGISTER = 0x00,
      INPUT_PORT_1_REGISTER = 0x01,
      OUTPUT_PORT_0_REGISTER = 0x02,
      OUTPUT_PORT_1_REGISTER = 0x03,
      INVERSION_PORT_0_REGISTER = 0x04,
      INVERSION_PORT_1_REGISTER = 0x05,
      CONFIG_PORT_0_REGISTER = 0x06,
      CONFIG_PORT_1_REGISTER = 0x07,
    };

    bool digital_read(uint8_t pin);
    void digital_write(uint8_t pin, bool value);
    void pin_mode(uint8_t pin, gpio::Flags mode);
    uint16_t read_ports();
    void write_ports(uint16_t value);

    void setup() override;
    void dump_config() override;
    float get_setup_priority() const override { return setup_priority::IO; }

  protected:
    bool check_pin(uint8_t pin);
    Registers_e get_input_register(uint8_t pin);
    Registers_e get_output_register(uint8_t pin);
    Registers_e get_config_register(uint8_t pin);
  };

  class Pin : public GPIOPin
  {
  public:
    void set_parent(Device *parent) { this->parent_ = parent; }
    void set_pin(uint8_t pin) { this->pin_ = pin; }
    void set_inverted(bool inverted) { this->inverted_ = inverted; }
    void set_flags(gpio::Flags flags) { this->flags_ = flags; }

    gpio::Flags get_flags() const override { return this->flags_; }

    void setup() override;
    size_t dump_summary(char *buffer, size_t len) const override;
    void pin_mode(gpio::Flags flags) override;
    bool digital_read() override;
    void digital_write(bool value) override;

  protected:
    Device *parent_;

    uint8_t pin_;
    bool inverted_;
    gpio::Flags flags_;
  };

} // namespace esphome::xl9535
