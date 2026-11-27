#include "ntt.h"

#include "esphome/core/log.h"

using namespace esphome::ntt;

static constexpr auto TAG = "NTT";

static constexpr uint16_t UNKNOWN_SYMBOL = 0x0000U;

static consteval uint16_t get_mask(std::initializer_list<char> list)
{
	constexpr std::array PAIRS =
		{
			'F',
			'I',
			'1',
			'D',
			'C',
			'2',
			'H',
			'3',
			'A',
			'G',
			'P',
			'4',
			'E',
			'5',
			'B'};

	uint16_t mask = 0;
	for (const auto &c : list)
	{
		const auto it = std::find(PAIRS.begin(), PAIRS.end(), c);
		if (it != PAIRS.end())
		{
			mask |= (1 << (it - PAIRS.begin()));
		}
	}
	return mask;
}

static constexpr std::array TUBE_MASK =
	{
		get_mask({'1'}), // TUBE-1
		get_mask({'2'}), // TUBE-2
		get_mask({'3'}), // TUBE-3
		get_mask({'4'}), // TUBE-4
		get_mask({'5'}), // TUBE-5
};
static_assert(TUBE_MASK.size() == Device::TUBES, "TUBE_MASK size must match Device::TUBES");

static constexpr std::array SYMBOLS = {
	// 0x20 - 0x2F: Space and special characters
	UNKNOWN_SYMBOL,		  // ' ', 0x20
	UNKNOWN_SYMBOL,		  // '!', 0x21
	UNKNOWN_SYMBOL,		  // '"', 0x22
	UNKNOWN_SYMBOL,		  // '#', 0x23
	UNKNOWN_SYMBOL,		  // '$', 0x24
	UNKNOWN_SYMBOL,		  // '%', 0x25
	UNKNOWN_SYMBOL,		  // '&', 0x26
	UNKNOWN_SYMBOL,		  // ''', 0x27
	UNKNOWN_SYMBOL,		  // '(', 0x28
	UNKNOWN_SYMBOL,		  // ')', 0x29
	UNKNOWN_SYMBOL,		  // '*', 0x2A
	UNKNOWN_SYMBOL,		  // '+', 0x2B
	UNKNOWN_SYMBOL,		  // ',', 0x2C
	get_mask({'G'}),	  // '-', 0x2D (minus sign)
	get_mask({'P'}),	  // '.', 0x2E
	get_mask({'H', 'I'}), // '/', 0x2F

	// 0x30 - 0x39: Digits 0-9
	get_mask({'A', 'B', 'C', 'D', 'E', 'F'}),	   // '0', 0x30
	get_mask({'B', 'C'}),						   // '1', 0x31
	get_mask({'A', 'B', 'G', 'E', 'D'}),		   // '2', 0x32
	get_mask({'A', 'B', 'C', 'D', 'G'}),		   // '3', 0x33
	get_mask({'F', 'G', 'B', 'C'}),				   // '4', 0x34
	get_mask({'A', 'F', 'G', 'C', 'D'}),		   // '5', 0x35
	get_mask({'A', 'F', 'E', 'D', 'C', 'G'}),	   // '6', 0x36
	get_mask({'A', 'B', 'C'}),					   // '7', 0x37
	get_mask({'A', 'B', 'C', 'D', 'E', 'F', 'G'}), // '8', 0x38
	get_mask({'A', 'B', 'C', 'D', 'F', 'G'}),	   // '9', 0x39

	// 0x3A - 0x40: Special characters
	UNKNOWN_SYMBOL, // ':', 0x3A
	UNKNOWN_SYMBOL, // ';', 0x3B
	UNKNOWN_SYMBOL, // '<', 0x3C
	UNKNOWN_SYMBOL, // '=', 0x3D
	UNKNOWN_SYMBOL, // '>', 0x3E
	UNKNOWN_SYMBOL, // '?', 0x3F
	UNKNOWN_SYMBOL, // '@', 0x40

	// 0x41 - 0x46: Letters A-F
	get_mask({'A', 'B', 'C', 'E', 'F', 'G'}), // 'A', 0x41
	get_mask({'C', 'D', 'E', 'F', 'G'}),	  // 'B', 0x42
	get_mask({'A', 'D', 'E', 'F'}),			  // 'C', 0x43
	get_mask({'B', 'C', 'D', 'E', 'G'}),	  // 'D', 0x44
	get_mask({'A', 'D', 'E', 'F', 'G'}),	  // 'E', 0x45
	get_mask({'A', 'E', 'F', 'G'}),			  // 'F', 0x46

	// 0x47 - 0x5A: Letters G-Z
	get_mask({'A', 'C', 'D', 'E', 'F'}),	  // 'G', 0x47
	get_mask({'B', 'C', 'E', 'F', 'G'}),	  // 'H', 0x48
	get_mask({'E', 'F'}),					  // 'I', 0x49
	get_mask({'B', 'C', 'D', 'E'}),			  // 'J', 0x4A
	get_mask({'A', 'E', 'F', 'G'}),			  // 'K', 0x4B (shown as F)
	get_mask({'D', 'E', 'F'}),				  // 'L', 0x4C
	UNKNOWN_SYMBOL,							  // 'M', 0x4D
	UNKNOWN_SYMBOL,							  // 'N', 0x4E
	get_mask({'A', 'B', 'C', 'D', 'E', 'F'}), // 'O', 0x4F (shown as 0)
	get_mask({'A', 'B', 'E', 'F', 'G'}),	  // 'P', 0x50
	UNKNOWN_SYMBOL,							  // 'Q', 0x51
	UNKNOWN_SYMBOL,							  // 'R', 0x52
	get_mask({'A', 'C', 'D', 'F', 'G'}),	  // 'S', 0x53 (shown as 5)
	get_mask({'D', 'E', 'F', 'G'}),			  // 'T', 0x54 (shown as t)
	get_mask({'B', 'C', 'D', 'E', 'F'}),	  // 'U', 0x55 (shown as u)
	UNKNOWN_SYMBOL,							  // 'V', 0x56
	UNKNOWN_SYMBOL,							  // 'W', 0x57
	UNKNOWN_SYMBOL,							  // 'X', 0x58
	get_mask({'B', 'C', 'D', 'F', 'G'}),	  // 'Y', 0x59
	get_mask({'A', 'B', 'D', 'E', 'G'}),	  // 'Z', 0x5A (shown as 2)

	// 0x5B - 0x60: Special characters
	get_mask({'A', 'D', 'E', 'F'}), // '[', 0x5B
	UNKNOWN_SYMBOL,					// '\', 0x5C
	get_mask({'A', 'B', 'C', 'D'}), // ']', 0x5D
	UNKNOWN_SYMBOL,					// '^', 0x5E
	get_mask({'D'}),				// '_', 0x5F
	UNKNOWN_SYMBOL,					// '`', 0x60

	// 0x61 - 0x7A: Lowercase letters a-z
	get_mask({'A', 'B', 'C', 'D', 'E', 'F', 'G'}), // 'a', 0x61 (shown as 8)
	get_mask({'C', 'D', 'E', 'F', 'G'}),		   // 'b', 0x62
	get_mask({'A', 'D', 'E', 'F'}),				   // 'c', 0x63
	get_mask({'B', 'C', 'D', 'E', 'G'}),		   // 'd', 0x64
	get_mask({'A', 'D', 'E', 'F', 'G'}),		   // 'e', 0x65
	get_mask({'A', 'E', 'F', 'G'}),				   // 'f', 0x66
	get_mask({'A', 'C', 'D', 'E', 'F'}),		   // 'g', 0x67
	get_mask({'B', 'C', 'E', 'F', 'G'}),		   // 'h', 0x68
	get_mask({'E', 'F'}),						   // 'i', 0x69
	get_mask({'B', 'C', 'D', 'E'}),				   // 'j', 0x6A
	get_mask({'A', 'E', 'F', 'G'}),				   // 'k', 0x6B (shown as F)
	UNKNOWN_SYMBOL,								   // 'l', 0x6C
	UNKNOWN_SYMBOL,								   // 'm', 0x6D
	get_mask({'C', 'E', 'G'}),					   // 'n', 0x6E
	get_mask({'C', 'D', 'E', 'G'}),				   // 'o', 0x6F
	get_mask({'A', 'B', 'E', 'F', 'G'}),		   // 'p', 0x70
	UNKNOWN_SYMBOL,								   // 'q', 0x71
	UNKNOWN_SYMBOL,								   // 'r', 0x72
	get_mask({'A', 'C', 'D', 'F', 'G'}),		   // 's', 0x73 (shown as 5)
	get_mask({'D', 'E', 'F', 'G'}),				   // 't', 0x74
	get_mask({'B', 'C', 'D', 'E', 'F'}),		   // 'u', 0x75
	UNKNOWN_SYMBOL,								   // 'v', 0x76
	UNKNOWN_SYMBOL,								   // 'w', 0x77
	UNKNOWN_SYMBOL,								   // 'x', 0x78
	get_mask({'B', 'C', 'D', 'F', 'G'}),		   // 'y', 0x79
	get_mask({'A', 'B', 'D', 'E', 'G'}),		   // 'z', 0x7A (shown as 2)

	// 0x7B - 0x7E: Special characters
	UNKNOWN_SYMBOL, // '{', 0x7B
	UNKNOWN_SYMBOL, // '|', 0x7C
	UNKNOWN_SYMBOL, // '}', 0x7D
	UNKNOWN_SYMBOL	// '~', 0x7E
};

static uint16_t get_tube_3_mask(char c)
{
	uint16_t output = 0U;
	switch (c)
	{
	case '.':
		output = get_mask({'F'});
		break;
	case '-':
		output = get_mask({'A'});
		break;
	default:
		output = 0;
	}

	return output;
}

void Device::setup()
{
	const auto setup_output_pin = [](GPIOPin *pin, bool initial)
	{
		pin->setup();
		pin->pin_mode(esphome::gpio::Flags::FLAG_OUTPUT);
		pin->digital_write(initial);
	};
	ESP_LOGCONFIG(TAG, "Setting up NTT...");

	setup_output_pin(cathode_pin_, true);
	setup_output_pin(anode_pin_, false);

	this->set_timeout("heat", 1000, [this]()
					  {
						ESP_LOGCONFIG(TAG, "Cathode ready");
						anode_pin_->digital_write(true);
						this->allow_output(); });

	this->set_interval("update", this->update_interval_.count(), [this]()
					   { this->update_tubes(); });
}

void Device::update()
{
	if (this->writer_ != nullptr)
		this->writer_(*this);
}

void Device::dump_config() {}

void Device::update_tubes()
{
	expander_->write_ports(0);

	const auto symbol = std::clamp(buffer_[current_tube_] - 0x20, 0, static_cast<int>(SYMBOLS.size() - 1));
	uint16_t output{0};
	if (current_tube_ == 2U) /* Dot on TUBE-3 */
	{
		output = get_tube_3_mask(buffer_[current_tube_]);
	}
	else
	{
		output = SYMBOLS[symbol];
	}
	output |= TUBE_MASK[current_tube_];

	output &= output_mask_;
	expander_->write_ports(output);
	next_tube();
}

void Device::next_tube()
{
	current_tube_ = (current_tube_ + 1) % TUBE_MASK.size();
}

void Device::strftime(const char *format,
					  ESPTime time)
{
	std::array<char, TUBES + sizeof('\0')> buffer;
	time.strftime(buffer.data(), buffer.size(), format);
	memcpy(buffer_.data(), buffer.data(), buffer_.size());
	if (buffer_.front() == '0')
	{ /* Ignore leading zero */
		buffer_.front() = ' ';
	}
}

void Device::printf(const char *format, ...)
{
	va_list args;
	va_start(args, format);
	std::array<char, TUBES + sizeof('\0')> buffer;
	vsnprintf(buffer.data(), buffer.size(), format, args);
	memcpy(buffer_.data(), buffer.data(), buffer_.size());
	va_end(args);
}