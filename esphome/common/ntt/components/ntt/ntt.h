#pragma once

#include <chrono>

#include "esphome/core/component.h"
#include "esphome/core/time.h"

#include "esphome/components/xl9535/xl9535.h"

namespace esphome::ntt
{
	class Device : public PollingComponent
	{
	public:
		static constexpr size_t TUBES = 5;

		/* PollingComponent */
		void setup() override;
		void update() override;
		void dump_config() override;

	protected:
		void update_tubes();
		void next_tube();

		size_t current_tube_{0};
		uint16_t output_mask_{0};
		std::chrono::milliseconds update_interval_{3};
		xl9535::Device *expander_{nullptr};
		void (*writer_)(Device &it){nullptr};
		GPIOPin *anode_pin_{nullptr};
		GPIOPin *cathode_pin_{nullptr};
		std::array<char, TUBES> buffer_{};

	public:
		/* user functions */
		void allow_output() { this->output_mask_ = std::numeric_limits<decltype(output_mask_)>::max(); }
		void strftime(const char *format, ESPTime time);
		void printf(const char *format, ...);
		/* for codegen */
		void set_parent(decltype(expander_) expander) { this->expander_ = expander; }
		void set_writer(decltype(writer_) writer) { this->writer_ = writer; }
		void set_anode_pin(decltype(anode_pin_) anode_pin) { this->anode_pin_ = anode_pin; }
		void set_cathode_pin(decltype(cathode_pin_) cathode_pin) { this->cathode_pin_ = cathode_pin; }
	};
}