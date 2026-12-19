import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.const import CONF_ID

DEPENDENCIES = ["openthread", "esp32"]

ThreadSrpDns = cg.esphome_ns.namespace("thread_srp_dns").class_(
    "ThreadSrpDns", cg.Component
)
CONFIG_SCHEMA = cv.Schema(
    {cv.GenerateID(): cv.declare_id(ThreadSrpDns)}
).extend(cv.COMPONENT_SCHEMA)


async def to_code(config):
    await cg.register_component(cg.new_Pvariable(config[CONF_ID]), config)
