#pragma once

#include "esphome/core/component.h"
#include "esphome/core/hal.h"
#include "esphome/components/i2c/i2c.h"

#include <vector>

#define AW9523_REG_CHIPID 0x10
#define AW9523_REG_SOFTRESET 0x7F
#define AW9523_REG_INPUT0 0x00
#define AW9523_REG_INPUT1 0x01
#define AW9523_REG_OUTPUT0 0x02
#define AW9523_REG_OUTPUT1 0x03
#define AW9523_REG_CONFIG0 0x04
#define AW9523_REG_CONFIG1 0x05
#define AW9523_REG_INTENABLE0 0x06
#define AW9523_REG_INTENABLE1 0x07
#define AW9523_REG_GCR 0x11
#define AW9523_REG_LEDMODE0 0x12
#define AW9523_REG_LEDMODE1 0x13

namespace esphome
{
    namespace aw9523
    {

        class AW9523FloatOutputChannel;

        class AW9523Component : public Component, public i2c::I2CDevice
        {
        public:
            AW9523Component() = default;

            float get_setup_priority() const override { return setup_priority::IO; }

            void setup() override;
            void dump_config() override;

            void loop() override;

            void set_divider(uint8_t divider);
            uint8_t get_divider();

            void set_latch_inputs(bool latch_inputs) { this->latch_inputs_ = latch_inputs; }

            // Optional total budget in mA. Absent means no total cap.
            void set_max_total_current(float max_total_current)
            {
                this->max_total_current_ = max_total_current;
                this->has_max_total_current_ = true;
            }
            // Fraction from 0 to 1 applied to every channel before the total cap.
            void set_max_ratio(float max_ratio);
            void set_has_ratio_number(bool has_ratio_number) { this->has_ratio_number_ = has_ratio_number; }

            void add_channel(AW9523FloatOutputChannel *channel) { this->channels_.push_back(channel); }
            void update_led_currents();

            float get_max_current();

            void led_driver(uint8_t pin);
            void set_pin_value(uint8_t pin, uint8_t val);

            void pin_mode(uint8_t pin, gpio::Flags flags);
            void digital_write(uint8_t pin, bool bit_value);
            bool digital_read(uint8_t pin);

        private:
            uint16_t value_{};
            uint8_t divider_{};
            bool latch_inputs_{};
            float max_total_current_{0};
            bool has_max_total_current_{false};
            float max_ratio_{1.0f};
            bool has_max_ratio_{false};
            bool has_ratio_number_{false};
            float last_budget_ratio_{1.0f};
            std::vector<AW9523FloatOutputChannel *> channels_{};
        };

    } // namespace aw9523
} // namespace esphome
