#include "xl9535.h"

#include <numeric>

#include "esphome/core/log.h"

namespace esphome::xl9535
{
  static constexpr auto TAG = "xl9535";

  static consteval auto GEN_PIN_PORTS(uint8_t start)
  {
    std::array<uint8_t, 8> arr{};
    std::iota(arr.begin(), arr.end(), start);
    return arr;
  }

  static auto to_underlying(Device::Registers_e value) -> uint8_t { return static_cast<uint8_t>(value); }

  static constexpr auto PORT_0_PINS = GEN_PIN_PORTS(0);
  static constexpr auto PORT_1_PINS = GEN_PIN_PORTS(10);

  bool Device::check_pin(uint8_t pin)
  {
    return std::find(PORT_0_PINS.begin(), PORT_0_PINS.end(), pin) != PORT_0_PINS.end() ||
           std::find(PORT_1_PINS.begin(), PORT_1_PINS.end(), pin) != PORT_1_PINS.end();
  }

  template <Device::Registers_e first, Device::Registers_e second>
  Device::Registers_e get_register(uint8_t pin)
  {
    return pin > PORT_0_PINS.back() ? second : first;
  }

  Device::Registers_e Device::get_input_register(uint8_t pin)
  {
    return get_register<Device::Registers_e::INPUT_PORT_0_REGISTER, Device::Registers_e::INPUT_PORT_1_REGISTER>(pin);
  }

  Device::Registers_e Device::get_output_register(uint8_t pin)
  {
    return get_register<Device::Registers_e::OUTPUT_PORT_0_REGISTER, Device::Registers_e::OUTPUT_PORT_1_REGISTER>(pin);
  }

  Device::Registers_e Device::get_config_register(uint8_t pin)
  {
    return get_register<Device::Registers_e::CONFIG_PORT_0_REGISTER, Device::Registers_e::CONFIG_PORT_1_REGISTER>(pin);
  }

  void Device::setup()
  {
    // Check to see if the device can read from the register
    uint8_t port = 0;
    if (this->read_register(to_underlying(Registers_e::INPUT_PORT_0_REGISTER), &port, 1) != i2c::ERROR_OK)
    {
      this->mark_failed();
      return;
    }
  }

  void Device::dump_config()
  {
    ESP_LOGCONFIG(TAG, "XL9535:");
    LOG_I2C_DEVICE(this);

    if (this->is_failed())
    {
      ESP_LOGE(TAG, ESP_LOG_MSG_COMM_FAIL);
    }
  }

  bool Device::digital_read(uint8_t pin)
  {
    assert(check_pin(pin));

    bool state = false;
    uint8_t register_data = 0;

    if (this->read_register(to_underlying(get_input_register(pin)), &register_data, sizeof(register_data)) != i2c::ERROR_OK)
    {
      this->status_set_warning();
      state = false;
    }
    else
    {
      this->status_clear_warning();
      state = (register_data & (1U << (pin % PORT_1_PINS.front()))) != 0;
    }

    return state;
  }

  void Device::digital_write(uint8_t pin, bool value)
  {
    assert(check_pin(pin));

    uint8_t register_data = 0;

    if (this->read_register(to_underlying(get_input_register(pin)), &register_data, 1) != i2c::ERROR_OK)
    {
      this->status_set_warning();
    }
    else
    {
      register_data &= ~(1 << (pin % PORT_1_PINS.front()));
      register_data |= value << (pin % PORT_1_PINS.front());
      if (this->write_register(to_underlying(get_output_register(pin)), &register_data, sizeof(register_data)) != i2c::ERROR_OK)
      {
        this->status_set_warning();
      }
      else
      {
        this->status_clear_warning();
      }
    }
  }

  void Device::pin_mode(uint8_t pin, gpio::Flags mode)
  {
    assert(check_pin(pin));

    uint8_t register_data = 0;

    if (this->read_register(to_underlying(get_config_register(pin)), &register_data, sizeof(register_data)) != i2c::ERROR_OK)
    {
      this->status_set_warning();
    }
    else
    {
      const auto mask = 1 << (pin % PORT_1_PINS.front());
      if (mode == gpio::FLAG_INPUT)
      {
        register_data |= mask;
      }
      else if (mode == gpio::FLAG_OUTPUT)
      {
        register_data &= ~mask;
      }
      if (this->write_register(to_underlying(get_config_register(pin)), &register_data, sizeof(register_data)) != i2c::ERROR_OK)
      {
        this->status_set_warning();
      }
      else
      {
        this->status_clear_warning();
      }
    }
  }

  uint16_t Device::read_ports()
  {
    uint16_t ports = 0;
    if (this->read_register(to_underlying(Registers_e::INPUT_PORT_0_REGISTER), reinterpret_cast<uint8_t *>(&ports), sizeof(uint8_t)) != i2c::ERROR_OK)
    {
      this->status_set_warning();
    }
    else
    {
      if (this->read_register(to_underlying(Registers_e::INPUT_PORT_1_REGISTER), reinterpret_cast<uint8_t *>(&ports) + 1U, sizeof(uint8_t)) != i2c::ERROR_OK)
      {
        this->status_set_warning();
      }
      else
      {
        this->status_clear_warning();
      }
    }
    return ports;
  }

  void Device::write_ports(uint16_t value)
  {
    if (this->write_register(to_underlying(Registers_e::OUTPUT_PORT_0_REGISTER), reinterpret_cast<uint8_t *>(&value), sizeof(uint8_t)) != i2c::ERROR_OK)
    {
      this->status_set_warning();
    }
    else
    {
      if (this->write_register(to_underlying(Registers_e::OUTPUT_PORT_1_REGISTER), reinterpret_cast<uint8_t *>(&value) + 1U, sizeof(uint8_t)) != i2c::ERROR_OK)
      {
        this->status_set_warning();
      }
      else
      {
        this->status_clear_warning();
      }
    }
  }

  void Pin::setup() { this->pin_mode(this->flags_); }

  size_t Pin::dump_summary(char *buffer, size_t len) const
  {
    return buf_append_printf(buffer, len, 0, "%u via XL9535", this->pin_);
  }

  void Pin::pin_mode(gpio::Flags flags) { this->parent_->pin_mode(this->pin_, flags); }
  bool Pin::digital_read() { return this->parent_->digital_read(this->pin_) != this->inverted_; }
  void Pin::digital_write(bool value) { this->parent_->digital_write(this->pin_, value != this->inverted_); }

} // namespace esphome::xl9535
