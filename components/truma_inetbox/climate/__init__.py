# SPDX-License-Identifier: GPL-3.0-only
# Part of a fork of esphome-truma_inetbox by Fabian Schmidt - https://github.com/Fabian-Schmidt/esphome-truma_inetbox
# Modified since March 2026. Copyright 2026 Havanti and contributors - https://github.com/havanti/esphome-truma
# Additional term under GPL-3.0 section 7(b) for the parts by Havanti: see NOTICE in the root of the repository above.

from esphome.components import climate
import esphome.config_validation as cv
import esphome.codegen as cg
from esphome.const import (
    CONF_ID,
    CONF_TYPE,
)
from esphome.components.climate import ClimateMode
from .. import truma_inetbox_ns, CONF_TRUMA_INETBOX_ID, TrumaINetBoxApp

DEPENDENCIES = ["truma_inetbox"]
CODEOWNERS = ["@Fabian-Schmidt"]

TrumaClimate = truma_inetbox_ns.class_(
    "TrumaClimate", climate.Climate, cg.Component)

CLIMATE_MODES = {
    "OFF": ClimateMode.CLIMATE_MODE_OFF,
    "HEAT": ClimateMode.CLIMATE_MODE_HEAT,
    "COOL": ClimateMode.CLIMATE_MODE_COOL,
    "HEAT_COOL": ClimateMode.CLIMATE_MODE_HEAT_COOL,
    "FAN_ONLY": ClimateMode.CLIMATE_MODE_FAN_ONLY,
}

CONF_SUPPORTED_TYPE = {
    "ROOM": truma_inetbox_ns.class_("TrumaRoomClimate", climate.Climate, cg.Component),
    "WATER": truma_inetbox_ns.class_("TrumaWaterClimate", climate.Climate, cg.Component),
    "AIRCON": truma_inetbox_ns.class_("TrumaAirconClimate", climate.Climate, cg.Component),
    # AUTO on the CP Plus. Experimental, not confirmed on hardware yet.
    "AIRCON_AUTO": truma_inetbox_ns.class_("TrumaAirconAutoClimate", climate.Climate, cg.Component),
}

AIRCON_DEFAULT_MODES = ["OFF", "COOL", "HEAT", "HEAT_COOL", "FAN_ONLY"]


def set_default_based_on_type():
    def set_defaults_(config):
        config[CONF_ID].type = CONF_SUPPORTED_TYPE[config[CONF_TYPE]]
        return config

    return set_defaults_


CONFIG_SCHEMA = climate._CLIMATE_SCHEMA.extend(
    {
        cv.GenerateID(): cv.declare_id(TrumaClimate),
        cv.GenerateID(CONF_TRUMA_INETBOX_ID): cv.use_id(TrumaINetBoxApp),
        cv.Required(CONF_TYPE): cv.enum(CONF_SUPPORTED_TYPE, upper=True),
        cv.Optional("supported_modes"): cv.ensure_list(cv.enum(CLIMATE_MODES, upper=True)),
    }
).extend(cv.COMPONENT_SCHEMA)
FINAL_VALIDATE_SCHEMA = set_default_based_on_type()


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await climate.register_climate(var, config)
    await cg.register_parented(var, config[CONF_TRUMA_INETBOX_ID])

    if config[CONF_TYPE] == "AIRCON":
        modes = config.get("supported_modes", [CLIMATE_MODES[m] for m in AIRCON_DEFAULT_MODES])
        cg.add(var.set_supported_modes(modes))
