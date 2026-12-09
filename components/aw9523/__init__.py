import esphome.codegen as cg
import esphome.config_validation as cv
from esphome import pins
from esphome.components import i2c, number
from esphome.const import (
    CONF_ID,
    CONF_INITIAL_VALUE,
    CONF_INPUT,
    CONF_NAME,
    CONF_NUMBER,
    CONF_MODE,
    CONF_INVERTED,
    CONF_OUTPUT,
    CONF_RESTORE_VALUE,
)

CONF_AW9523 = "aw9523"
CONF_LATCH_INPUTS = "latch_inputs"
CONF_MAX_TOTAL_CURRENT = "max_total_current"
CONF_MAX_RATIO = "max_ratio"

DEPENDENCIES = ["i2c"]
AUTO_LOAD = ["number"]
MULTI_CONF = True

aw9523_ns = cg.esphome_ns.namespace("aw9523")

AW9523Component = aw9523_ns.class_("AW9523Component", cg.Component, i2c.I2CDevice)
AW9523GPIOPin = aw9523_ns.class_("AW9523GPIOPin", cg.GPIOPin)
AW9523RatioNumber = aw9523_ns.class_("AW9523RatioNumber", number.Number, cg.Component)

# A block creates a Home Assistant number. A bare percentage stays a fixed
# ratio and must not run number_schema: that schema always declares an ID.
_MAX_RATIO_NUMBER_SCHEMA = number.number_schema(
    AW9523RatioNumber,
    unit_of_measurement="%",
    icon="mdi:percent",
    entity_category="config",
).extend(
    {
        cv.Optional(CONF_INITIAL_VALUE, default=1.0): cv.percentage,
        cv.Optional(CONF_RESTORE_VALUE, default=True): cv.boolean,
    }
)


def _validate_max_ratio(value):
    if isinstance(value, dict):
        validated = _MAX_RATIO_NUMBER_SCHEMA(value)
        if CONF_NAME not in validated:
            raise cv.Invalid(
                "name is required to expose max_ratio in Home Assistant. "
                "Use a percentage such as 80% for a fixed ratio."
            )
        return validated
    return cv.percentage(value)


CONFIG_SCHEMA = (
    cv.Schema(
        {
            cv.Required(CONF_ID): cv.declare_id(AW9523Component),
            cv.Optional("divider", default=0): cv.int_range(min=0, max=3),
            cv.Optional(CONF_LATCH_INPUTS, default=True): cv.boolean,
            cv.Optional(CONF_MAX_TOTAL_CURRENT): cv.All(
                cv.float_with_unit("current", "(mA)", optional_unit=True),
                cv.float_range(min=0.001, max=1000),
            ),
            cv.Optional(CONF_MAX_RATIO): _validate_max_ratio,
        }
    )
    .extend(cv.COMPONENT_SCHEMA)
    .extend(i2c.i2c_device_schema(0x58))
)

async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await i2c.register_i2c_device(var, config)
    cg.add(var.set_divider(config["divider"]))
    cg.add(var.set_latch_inputs(config[CONF_LATCH_INPUTS]))
    if CONF_MAX_TOTAL_CURRENT in config:
        cg.add(var.set_max_total_current(config[CONF_MAX_TOTAL_CURRENT]))
    if CONF_MAX_RATIO in config:
        ratio_conf = config[CONF_MAX_RATIO]
        if isinstance(ratio_conf, dict):
            ratio = cg.new_Pvariable(ratio_conf[CONF_ID])
            await cg.register_component(ratio, ratio_conf)
            await number.register_number(
                ratio, ratio_conf, min_value=0.0, max_value=100.0, step=1.0
            )
            cg.add(ratio.set_parent(var))
            cg.add(ratio.set_initial_value(ratio_conf[CONF_INITIAL_VALUE] * 100.0))
            cg.add(ratio.set_restore_value(ratio_conf[CONF_RESTORE_VALUE]))
            cg.add(var.set_has_ratio_number(True))
        else:
            cg.add(var.set_max_ratio(ratio_conf))
    return var

def validate_mode(value):
    if not (value[CONF_INPUT] or value[CONF_OUTPUT]):
        raise cv.Invalid("Mode must be either input or output")
    if value[CONF_INPUT] and value[CONF_OUTPUT]:
        raise cv.Invalid("Mode must be either input or output")
    return value

CONF_AW9523 = "aw9523"
AW9523_PIN_SCHEMA = cv.All(
    {
        cv.GenerateID(): cv.declare_id(AW9523GPIOPin),
        cv.Required(CONF_AW9523): cv.use_id(AW9523Component),
        cv.Required(CONF_NUMBER): cv.int_range(min=0, max=15),
        cv.Optional(CONF_MODE, default={}): cv.All(
            {
                cv.Optional(CONF_INPUT, default=False): cv.boolean,
                cv.Optional(CONF_OUTPUT, default=False): cv.boolean,
            },
            validate_mode,
        ),
        cv.Optional(CONF_INVERTED, default=False): cv.boolean,
    }
)


@pins.PIN_SCHEMA_REGISTRY.register(CONF_AW9523, AW9523_PIN_SCHEMA)
async def aw9523_pin_to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    parent = await cg.get_variable(config[CONF_AW9523])
    cg.add(var.set_parent(parent))

    num = config[CONF_NUMBER]
    cg.add(var.set_pin(num))
    cg.add(var.set_inverted(config[CONF_INVERTED]))
    cg.add(var.set_flags(pins.gpio_flags_expr(config[CONF_MODE])))
    return var
