import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import display
from esphome.const import CONF_ID, CONF_LAMBDA
from esphome.pins import gpio_output_pin_schema

CONF_NTT = "ntt"

DEPENDENCIES = ["xl9535"]
CODEOWNERS = ["@alexandration"]

ntt_ns = cg.esphome_ns.namespace("ntt")
Device = ntt_ns.class_("Device", cg.PollingComponent)
DeviceRef = Device.operator("ref")
expander = cg.esphome_ns.namespace("xl9535").class_("Device", cg.Component)

CONF_EXPANDER = "expander"
CONF_ANODE_PIN = "anode_enable"
CONF_CATHODE_PIN = "cathode_enable"

CONFIG_SCHEMA = display.BASIC_DISPLAY_SCHEMA.extend(
    {
        cv.GenerateID(): cv.declare_id(Device),
        cv.Required(CONF_EXPANDER): cv.use_id(expander),
        cv.Required(CONF_ANODE_PIN): gpio_output_pin_schema,
        cv.Required(CONF_CATHODE_PIN): gpio_output_pin_schema,
    }
).extend(cv.polling_component_schema("1s"))


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    parent = await cg.get_variable(config[CONF_EXPANDER])

    await cg.register_component(var, config)
    await cg.register_parented(var, parent)

    cg.add(var.set_anode_pin(await cg.gpio_pin_expression(config[CONF_ANODE_PIN])))
    cg.add(var.set_cathode_pin(await cg.gpio_pin_expression(config[CONF_CATHODE_PIN])))

    if CONF_LAMBDA in config:
        lambda_ = await cg.process_lambda(
            config[CONF_LAMBDA], [(DeviceRef, "it")], return_type=cg.void
        )
        cg.add(var.set_writer(lambda_))
