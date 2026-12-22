# SPDX-License-Identifier: GPL-3.0-only
# Part of a fork of esphome-truma_inetbox by Fabian Schmidt - https://github.com/Fabian-Schmidt/esphome-truma_inetbox
# Modified since March 2026. Copyright 2026 Havanti and contributors - https://github.com/havanti/esphome-truma
# Additional term under GPL-3.0 section 7(b) for the parts by Havanti: see NOTICE in the root of the repository above.

from esphome.components import time
import esphome.config_validation as cv
import esphome.codegen as cg
from esphome.const import (
    CONF_ID,
    CONF_TYPE,
)
from .. import truma_inetbox_ns, CONF_TRUMA_INETBOX_ID, TrumaINetBoxApp

DEPENDENCIES = ["truma_inetbox"]
CODEOWNERS = ["@Fabian-Schmidt"]

CONF_AUTO_DISABLE = "auto_disable"

TrumaTime = truma_inetbox_ns.class_(
    "TrumaTime", time.RealTimeClock, cg.Component)

CONFIG_SCHEMA = time.TIME_SCHEMA.extend(
    {
        cv.GenerateID(): cv.declare_id(TrumaTime),
        cv.GenerateID(CONF_TRUMA_INETBOX_ID): cv.use_id(TrumaINetBoxApp),
        cv.Optional(CONF_AUTO_DISABLE, default=True): cv.boolean,
    }
).extend(cv.polling_component_schema("never"))


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await cg.register_component(var, config)
    await time.register_time(var, config)
    await cg.register_parented(var, config[CONF_TRUMA_INETBOX_ID])

    if config[CONF_AUTO_DISABLE]:
        cg.add(var.set_auto_disable(config[CONF_AUTO_DISABLE]))
