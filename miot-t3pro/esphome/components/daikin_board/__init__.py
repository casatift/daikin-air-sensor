import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components.esp32 import include_builtin_idf_component, require_adc_oneshot_iram
from esphome.const import CONF_ID

DEPENDENCIES = ["esp32", "i2c", "sensor"]
AUTO_LOAD = ["adc", "voltage_sampler", "hdc1080", "sgp30", "sensirion_common"]

Board = cg.esphome_ns.namespace("daikin_board").class_("Board", cg.Component)


def validate_adc(config):
    require_adc_oneshot_iram()
    return config


CONFIG_SCHEMA = cv.All(
    cv.Schema({cv.GenerateID(): cv.declare_id(Board)}).extend(cv.COMPONENT_SCHEMA),
    validate_adc,
)


async def to_code(config):
    include_builtin_idf_component("esp_adc")
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
