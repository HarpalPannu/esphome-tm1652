import esphome.codegen as cg
from esphome.components import display, uart
import esphome.config_validation as cv
from esphome.const import CONF_ID, CONF_INTENSITY, CONF_LAMBDA

CONF_DRIVE_CURRENT = "drive_current"

DEPENDENCIES = ["uart"]

tm1652_ns = cg.esphome_ns.namespace("tm1652")
TM1652Display = tm1652_ns.class_(
    "TM1652Display", cg.PollingComponent, uart.UARTDevice
)
TM1652DisplayRef = TM1652Display.operator("ref")

CONFIG_SCHEMA = (
    display.BASIC_DISPLAY_SCHEMA.extend(
        {
            cv.GenerateID(): cv.declare_id(TM1652Display),
            cv.Optional(CONF_INTENSITY, default=7): cv.All(
                cv.uint8_t, cv.Range(min=0, max=15)
            ),
            cv.Optional(CONF_DRIVE_CURRENT, default=4): cv.All(
                cv.uint8_t, cv.Range(min=1, max=8)
            ),
        }
    )
    .extend(cv.polling_component_schema("1s"))
    .extend(uart.UART_DEVICE_SCHEMA)
)

FINAL_VALIDATE_SCHEMA = uart.final_validate_device_schema(
    "tm1652",
    baud_rate=19200,
    require_tx=True,
    data_bits=8,
    parity="ODD",
    stop_bits=1,
)


async def to_code(config):
    var = cg.new_Pvariable(config[CONF_ID])
    await uart.register_uart_device(var, config)
    await display.register_display(var, config)

    cg.add(var.set_intensity(config[CONF_INTENSITY]))
    cg.add(var.set_drive_current(config[CONF_DRIVE_CURRENT]))

    if CONF_LAMBDA in config:
        lambda_ = await cg.process_lambda(
            config[CONF_LAMBDA], [(TM1652DisplayRef, "it")], return_type=cg.void
        )
        cg.add(var.set_writer(lambda_))
