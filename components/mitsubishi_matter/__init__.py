import esphome.codegen as cg
import esphome.config_validation as cv
from esphome.components import climate
from esphome.components.matter.types import MatterComponent
from esphome.const import CONF_ID
from esphome.core import CORE
from esphome.coroutine import CoroPriority, coroutine_with_priority
import esphome.final_validate as fv

DEPENDENCIES = ["climate", "matter"]

CONF_CLIMATE_ID = "climate_id"
CONF_MATTER_ID = "matter_id"
CONF_THERMOSTAT_ENDPOINT = "thermostat_endpoint"
CONF_FAN_ENDPOINT = "fan_endpoint"

bridge_ns = cg.esphome_ns.namespace("mitsubishi_matter")
MitsubishiMatter = bridge_ns.class_("MitsubishiMatter", cg.Component)
endpoint_id = cv.int_range(min=1, max=65534)
CONFIG_SCHEMA = cv.Schema(
    {
        cv.GenerateID(): cv.declare_id(MitsubishiMatter),
        cv.Required(CONF_CLIMATE_ID): cv.use_id(climate.Climate),
        cv.Required(CONF_MATTER_ID): cv.use_id(MatterComponent),
        cv.Optional(CONF_THERMOSTAT_ENDPOINT, default=1): endpoint_id,
        cv.Optional(CONF_FAN_ENDPOINT, default=2): endpoint_id,
    }
).extend(cv.COMPONENT_SCHEMA)


def _validate(config):
    full = fv.full_config.get()
    endpoints = full["matter"]["endpoints"]
    thermostat = config[CONF_THERMOSTAT_ENDPOINT]
    fan = config[CONF_FAN_ENDPOINT]
    if thermostat == fan:
        raise cv.Invalid("Thermostat and fan endpoints must be distinct")
    if "fan" not in endpoints.get(fan, {}):
        raise cv.Invalid(f"Declare fan on Matter endpoint {fan}")
    features = endpoints.get(thermostat, {}).get("thermostat", {}).get("with_features", [])
    if not {"heating", "cooling", "auto_mode"}.issubset(features):
        raise cv.Invalid(f"Endpoint {thermostat} requires thermostat with heating, cooling and auto_mode")
    path = full.get_path_for_id(config[CONF_CLIMATE_ID])
    device = full.get_config_for_path(path[:-1])
    if device.get("supports", {}).get("fan_speeds") != 3:
        raise cv.Invalid("Configure supports.fan_speeds: 3 on the CN105 climate")
    return config


FINAL_VALIDATE_SCHEMA = _validate


@coroutine_with_priority(CoroPriority.FINAL)
async def to_code(config):
    matter = await cg.get_variable(config[CONF_MATTER_ID])
    hp = await cg.get_variable(config[CONF_CLIMATE_ID])
    fan = config[CONF_FAN_ENDPOINT]

    # The pinned Matter generator enables Fan Control via the YAML endpoint.
    # Its first registration wins. Insert ours before the generated builders,
    # after Matter construction, and fail closed if the generator changes.
    prefix = f"{matter}->register_endpoint("
    registrations = [
        i for i, stmt in enumerate(CORE.main_statements) if str(stmt).startswith(prefix)
    ]
    if not any(str(CORE.main_statements[i]).startswith(f"{prefix}{fan},") for i in registrations):
        raise cv.Invalid("Missing generated Matter fan registration; check the pinned Matter revision")
    custom = matter.register_endpoint(fan, bridge_ns.build_fan)
    CORE.main_statements.insert(registrations[0], cg.statement(custom))

    var = cg.new_Pvariable(config[CONF_ID], hp, matter, config[CONF_THERMOSTAT_ENDPOINT], fan)
    await cg.register_component(var, config)
