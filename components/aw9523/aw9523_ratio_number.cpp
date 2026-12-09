#include "aw9523_ratio_number.h"
#include "esphome/core/helpers.h"
#include "esphome/core/log.h"

namespace esphome
{
    namespace aw9523
    {

        static const char *const TAG = "aw9523.ratio";

        void AW9523RatioNumber::setup()
        {
            float value = this->initial_value_;
            if (this->restore_value_)
            {
                this->pref_ = this->make_entity_preference<float>();
                float restored;
                if (this->pref_.load(&restored))
                    value = restored;
            }
            value = clamp(value, 0.0f, 100.0f);
            this->publish_state(value);
            this->parent_->set_max_ratio(value / 100.0f);
        }

        void AW9523RatioNumber::control(float value)
        {
            this->publish_state(value);
            if (this->restore_value_)
                this->pref_.save(&value);
            this->parent_->set_max_ratio(value / 100.0f);
        }

        void AW9523RatioNumber::dump_config()
        {
            LOG_NUMBER("", "AW9523 Max Ratio", this);
            ESP_LOGCONFIG(TAG, "  Restore Value: %s", YESNO(this->restore_value_));
        }

    } // namespace aw9523
} // namespace esphome
