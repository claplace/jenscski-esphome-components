#include "aw9523.h"
#include "output/aw9523_float_output.h"
#include "esphome/core/helpers.h"
#include "esphome/core/log.h"

#include <cmath>

template <class T>
inline std::string format_binary(T x)
{
    char b[sizeof(T) * 8 + 1] = {0};

    for (size_t z = 0; z < sizeof(T) * 8; z++)
        b[sizeof(T) * 8 - 1 - z] = ((x >> z) & 0x1) ? '1' : '0';

    return std::string(b);
}

namespace esphome
{
    namespace aw9523
    {

        static const char *const TAG = "aw9523";

        void AW9523Component::setup()
        {
            ESP_LOGCONFIG(TAG, "Setting up AW9523...");

            if (this->reg(AW9523_REG_CHIPID).get() != 0x23)
            {
                this->mark_failed();
                return;
            }

            // reset
            this->reg(AW9523_REG_SOFTRESET) = 0x00;

            // all inputs
            this->reg(AW9523_REG_CONFIG0) = 0xff;
            this->reg(AW9523_REG_CONFIG1) = 0xff;

            // all GPIO mode
            this->reg(AW9523_REG_LEDMODE0) = 0xff;
            this->reg(AW9523_REG_LEDMODE1) = 0xff;

            // push pull
            this->reg(AW9523_REG_GCR) |= 0b00010000;

            // set divider
            this->reg(AW9523_REG_GCR) |= (this->divider_ & 0x03);

            // no interupt
            this->reg(AW9523_REG_INTENABLE0) = 0xff;
            this->reg(AW9523_REG_INTENABLE1) = 0xff;
        }

        void AW9523Component::loop()
        {
            if (this->is_failed() || !this->latch_inputs_)
                return;

            auto input0 = this->reg(AW9523_REG_INPUT0).get();
            auto input1 = this->reg(AW9523_REG_INPUT1).get();

            // uint16_t old = this->value_;
            this->value_ = input0 | (input1 << 8);

            // if (old != this->value_)
            //     ESP_LOGD(TAG, "Loop, value %s", format_binary(value_).c_str());
        }

        void AW9523Component::dump_config()
        {
            ESP_LOGCONFIG(TAG, "AW9523:");
            if (this->is_failed())
            {
                ESP_LOGE(TAG, "Setting up AW9523 failed!");
            }
            LOG_I2C_DEVICE(this)
            ESP_LOGCONFIG(TAG, "  Divider: %d", this->divider_);
            ESP_LOGCONFIG(TAG, "  Max current: %.2f", this->get_max_current());
            if (this->has_max_total_current_)
            {
                ESP_LOGCONFIG(TAG, "  Max total current: %.2f mA", this->max_total_current_);
            }
            if (this->has_max_ratio_)
            {
                ESP_LOGCONFIG(TAG, "  Max ratio: %.0f%%", this->max_ratio_ * 100.0f);
            }
            else if (this->has_ratio_number_)
            {
                ESP_LOGCONFIG(TAG, "  Max ratio: Home Assistant number");
            }

            ESP_LOGCONFIG(TAG, "GCR  %s", format_binary((uint8_t)this->reg(AW9523_REG_GCR)).c_str());

            ESP_LOGCONFIG(TAG, "CFG %s%s",
                          format_binary((uint8_t)this->reg(AW9523_REG_CONFIG1)).c_str(),
                          format_binary((uint8_t)this->reg(AW9523_REG_CONFIG0)).c_str());

            ESP_LOGCONFIG(TAG, "LED %s%s",
                          format_binary((uint8_t)this->reg(AW9523_REG_LEDMODE1)).c_str(),
                          format_binary((uint8_t)this->reg(AW9523_REG_LEDMODE0)).c_str());

            ESP_LOGCONFIG(TAG, "INT %s%s",
                          format_binary((uint8_t)this->reg(AW9523_REG_INTENABLE1)).c_str(),
                          format_binary((uint8_t)this->reg(AW9523_REG_INTENABLE0)).c_str());
        }

        float AW9523Component::get_max_current()
        {
            return (37.0 / 4) * (4 - this->divider_);
        }

        void AW9523Component::set_max_ratio(float max_ratio)
        {
            this->max_ratio_ = clamp(max_ratio, 0.0f, 1.0f);
            this->has_max_ratio_ = true;
            this->update_led_currents();
        }

        void AW9523Component::update_led_currents()
        {
            const float max_ratio = clamp(this->max_ratio_, 0.0f, 1.0f);
            float requested = 0.0f;
            for (auto *channel : this->channels_)
            {
                if (!channel->is_current_ready())
                    continue;
                requested += channel->get_requested_level() * channel->get_channel_max_current() * max_ratio;
            }

            float budget = 1.0f;
            if (this->has_max_total_current_ && requested > this->max_total_current_ && requested > 0.0f)
            {
                budget = this->max_total_current_ / requested;
            }
            if (fabsf(budget - this->last_budget_ratio_) > 0.01f)
            {
                if (budget < 0.999f)
                {
                    ESP_LOGD(TAG, "LED current %.2f mA over %.2f mA after max ratio %.0f%%, scale %.3f",
                             requested, this->max_total_current_, max_ratio * 100.0f, budget);
                }
                this->last_budget_ratio_ = budget;
            }

            const float global_scale = max_ratio * budget;
            for (auto *channel : this->channels_)
            {
                if (!channel->is_current_ready())
                    continue;
                const uint8_t duty = channel->duty_for(global_scale);
                if (channel->has_last_duty() && channel->get_last_duty() == duty)
                    continue;
                this->set_pin_value(channel->get_pin(), duty);
                channel->set_last_duty(duty);
            }
        }

        void AW9523Component::set_divider(uint8_t divider)
        {
            this->divider_ = divider;
        }

        uint8_t AW9523Component::get_divider()
        {
            return this->divider_;
        }

        void AW9523Component::set_pin_value(uint8_t pin, uint8_t val)
        {
            if (this->is_failed())
                return;

            uint8_t reg{};

            // See Table 13. 256 step dimming control register
            if (pin <= 7)
            {
                reg = 0x24 + pin;
            }
            if ((pin >= 8) && (pin <= 11))
            {
                reg = 0x20 + pin - 8;
            }
            if ((pin >= 12) && (pin <= 15))
            {
                reg = 0x2C + pin - 12;
            }

            this->reg(reg) = val;
        }

        void AW9523Component::led_driver(uint8_t pin)
        {
            if (this->is_failed())
                return;

            if (pin < 8)
            {
                this->reg(AW9523_REG_CONFIG0) &= ~(1 << pin);
                this->reg(AW9523_REG_LEDMODE0) &= ~(1 << pin);
            }
            else if (pin < 16)
            {
                this->reg(AW9523_REG_CONFIG1) &= ~(1 << (pin - 8));
                this->reg(AW9523_REG_LEDMODE1) &= ~(1 << (pin - 8));
            }

            this->set_pin_value(pin, 0x00);
        }

        void AW9523Component::pin_mode(uint8_t pin, gpio::Flags flags)
        {
            if (this->is_failed())
                return;

            if (pin < 8)
            {
                if (flags == gpio::Flags::FLAG_OUTPUT)
                    this->reg(AW9523_REG_CONFIG0) &= ~(1 << pin);
                else
                    this->reg(AW9523_REG_CONFIG0) |= (1 << pin);

                this->reg(AW9523_REG_LEDMODE0) |= (1 << pin);
            }
            else if (pin < 16)
            {
                if (flags == gpio::Flags::FLAG_OUTPUT)
                    this->reg(AW9523_REG_CONFIG1) &= ~(1 << (pin - 8));
                else
                    this->reg(AW9523_REG_CONFIG1) |= (1 << (pin - 8));

                this->reg(AW9523_REG_LEDMODE1) |= (1 << (pin - 8));
            }
        }

        void AW9523Component::digital_write(uint8_t pin, bool bit_value)
        {
            if (this->is_failed())
                return;

            if (pin < 8)
            {
                uint8_t value = (1 << pin);
                if (bit_value)
                    this->reg(AW9523_REG_OUTPUT0) |= value;
                else
                    this->reg(AW9523_REG_OUTPUT0) &= ~value;
            }
            else if (pin < 16)
            {
                uint8_t value = (1 << (pin - 8));
                if (bit_value)
                    this->reg(AW9523_REG_OUTPUT1) |= value;
                else
                    this->reg(AW9523_REG_OUTPUT1) &= ~value;
            }
        }

        bool AW9523Component::digital_read(uint8_t pin)
        {
            if (this->latch_inputs_) {
                uint16_t value = (1 << pin);
                return this->value_ & value;
            } else {
                if (!this->is_failed()) {
                    if (pin < 8)
                    {
                        uint8_t value = (1 << pin);
                        return this->reg(AW9523_REG_INPUT0).get() & value;
                    }
                    else if (pin < 16)
                    {
                        uint8_t value = (1 << (pin - 8));
                        return this->reg(AW9523_REG_INPUT1).get() & value;
                    }
                }
                return false;
            }
        }

    } // namespace aw9523
} // namespace esphome
