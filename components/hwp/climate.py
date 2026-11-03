# *
#  @file climate.py
#  @brief
#
#  Copyright (c) 2024 S. Leclerc (sle118@hotmail.com)
#
#  This file is part of the Pool Heater Controller component project.
#
#  @project Pool Heater Controller Component
#  @developer S. Leclerc (sle118@hotmail.com)
#
#  @license MIT License
#
#  Permission is hereby granted, free of charge, to any person obtaining a copy
#  of this software and associated documentation files (the "Software"), to deal
#  in the Software without restriction, including without limitation the rights
#  to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
#  copies of the Software, and to permit persons to whom the Software is
#  furnished to do so, subject to the following conditions:
#
#  The above copyright notice and this permission notice shall be included in all
#  copies or substantial portions of the Software.
#
#  THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
#  IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
#  FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
#  AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
#  LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
#  OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
#  SOFTWARE.
#
#  @disclaimer Use at your own risk. The developer assumes no responsibility
#  for any damage or loss caused by the use of this software.
#
import esphome.codegen as cg
import logging
import json
import re
import esphome.config_validation as cv
import esphome.final_validate as fv
from esphome.components import (
    climate,
    esp32,
    sensor,
    text_sensor,
    switch,
    binary_sensor,
    number,
    select,
    button,
    web_server,
)

from esphome import pins, core
from esphome.const import (
    CONF_ID,
    CONF_NAME,
    CONF_SENSORS,
    CONF_INPUT,
    DEVICE_CLASS_TEMPERATURE,
    DEVICE_CLASS_DURATION,
    ENTITY_CATEGORY_CONFIG,
    STATE_CLASS_MEASUREMENT,
    UNIT_CELSIUS,
    UNIT_MINUTE,
    CONF_OUTPUT,
    CONF_INPUT,
    CONF_FILTERS,
    ENTITY_CATEGORY_DIAGNOSTIC,
    CONF_NUMBER,
    CONF_WEB_SERVER,
)
from esphome.const import CONF_UPDATE_INTERVAL

logger = logging.getLogger(__name__)


CODEOWNERS = ["@sle118"]
COMPONENT_VERSION = "2026.11.03.1"

AUTO_LOAD = [
    "climate",
    "select",
    "sensor",
    "binary_sensor",
    "button",
    "text_sensor",
    "time",
    "number",
    "switch",
    "watchdog",
]

CONF_THROTTLE_AVERAGE = "throttle_average"

DEPENDENCIES = ["climate", "esp32"]
CONF_ACTIVE_MODE_SWITCH = "active_mode_switch"
CONF_UPDATE_SENSORS_SWITCH = "update_sensors_switch"
CONF_OPTIMIZED = "optimized"
CONF_GENERATE_CODE_BUTTON = "generate_code"
CONF_START_BUS_ON_SETUP = "start_bus_on_setup"
CONF_WEB_UI = "web_ui"
CONF_ENABLED = "enabled"
CONF_PATH = "path"
CONF_PACKET_BUFFER_SIZE = "packet_buffer_size"
CONF_GRAPH_HISTORY_SIZE = "graph_history_size"

WEB_UI_PATH_RE = re.compile(r"^/[A-Za-z0-9_./-]*$")


def validate_web_ui_path(value):
    if not WEB_UI_PATH_RE.match(value):
        raise cv.Invalid(
            "web_ui.path must start with '/' and contain only URL-safe path characters"
        )
    return value

CONF_GPIO_NETPIN = "pin_txrx"
CONF_TEMPERATURE_SUCTION = "suction_temperature_T01"
CONF_TEMPERATURE_OUTLET = "outlet_temperature_T03"
CONF_TEMPERATURE_COIL = "coil_temperature_T04"
CONF_TEMPERATURE_AMBIENT = "ambient_temperature_T05"
CONF_TEMPERATURE_EXHAUST = "exhaust_temperature_T06"
CONF_ACTUAL_STATUS = "actual_status"
CONF_HEATER_STATUS_CODE = "heater_status_code"
CONF_HEATER_STATUS_DESCRIPTION = "heater_status_description"
CONF_HEATER_STATUS_SOLUTION = "heater_status_solution"


# D: Parameters of defrost
CONF_D01_DEFROST_START = "d01_defrost_start"
CONF_D02_DEFROST_END = "d02_defrost_end"
CONF_D03_DEFROSTING_CYCLE_TIME = "d03_defrosting_cycle_time_minutes"
CONF_D04_MAX_DEFROST_TIME = "d04_max_defrost_time_minutes"
CONF_D05_MIN_ECONOMY_DEFROST_TIME = "d05_min_economy_defrost_time_minutes"
CONF_D06_DEFROST_ECO_MODE = "d06_defrost_eco_mode"
CONF_D06_DEFROST_ECO_MODE_OPTIONS= ["Eco", "Normal"]


# R: Parameters of temperature
CONF_R04_RETURN_DIFF_COOLING = "r04_return_diff_cooling"
CONF_R05_SHUTDOWN_TEMP_DIFF_WHEN_COOLING = "r05_shutdown_temp_diff_when_cooling"
CONF_R06_RETURN_DIFF_HEATING = "r06_return_diff_heating"
CONF_R07_SHUTDOWN_DIFF_HEATING = "r07_shutdown_diff_heating"

# read only parameters. We don't allow changing them here
# as they are system critical and could cause damage to the unit
# if misused. They are still modifiable via the heat pump
# keypad settings and should be modified with care.
CONF_R08_MIN_COOL_SETPOINT = "r08_min_cool_setpoint"
CONF_R09_MAX_COOLING_SETPOINT = "r09_max_cooling_setpoint"
CONF_R10_MIN_HEATING_SETPOINT = "r10_min_heating_setpoint"
CONF_R11_MAX_HEATING_SETPOINT = "r11_max_heating_setpoint"

# F: Parameters of fan

# F01 - Fan mode is merged with climate fan mode and supports
# low speed, high speed, Ambient, Time, Ambient and Time
# This is handled via the climate component's custom fan modes
CONF_F02_FAN_HIGH_SPEED_COOL_SETPOINT = "f02_fan_high_speed_cool_setpoint"
CONF_F03_FAN_LOW_SPEED_TEMP_IN_COOLING_SET_POINT = (
    "f03_fan_low_speed_temp_in_cooling_set_point"
)
CONF_F04_FAN_STOP_TEMP_IN_COOLING_SET_POINT = (
    "f04_fan_stop_temp_in_cooling_set_point"
)
CONF_F05_FAN_HIGH_SPEED_TEMP_IN_HEATING_SET_POINT = (
    "f05_fan_high_speed_temp_in_heating_set_point"
)
CONF_F06_FAN_LOW_SPEED_TEMP_IN_HEATING_SET_POINT = (
    "f06_fan_low_speed_temp_in_heating_set_point"
)
CONF_F07_FAN_STOP_TEMP_IN_HEATING_SET_POINT = (
    "f07_fan_stop_temp_in_heating_set_point"
)
CONF_F08_FAN_LOW_SPEED_RUNNING_TIME = "f08_fan_low_speed_running_time"
CONF_F09_FAN_STOP_LOW_SPEED_RUNNING_TIME = "f09_fan_stop_low_speed_running_time"
CONF_F10_FAN_SPEED_CONTROL_TEMP = "f10_fan_speed_control_temp"
CONF_F10_FAN_SPEED_CONTROL_TEMP_OPTIONS = ["Coil Temperature", "Ambient Temperature"]
CONF_F11_SPEED_CONTROL_MODULE = "f11_speed_control_module"
CONF_F11_SPEED_CONTROL_MODULE_OPTIONS = ["Enabled", "Disabled"]
CONF_F12_MIN_FAN_VOLTAGE_PCT = "f12_min_fan_voltage_pct"
CONF_F13_MAX_FAN_VOLTAGE_PCT = "f13_max_fan_voltage_pct"

# U: Parameters of water flow
CONF_U01_FLOW_METER = "u01_flow_meter"
CONF_U01_FLOW_METER_OPTIONS = ["Enabled", "Disabled"]

CONF_U02_PULSES_PER_LITER = "u02_pulses_per_liter"

# H: System and system protection parameters
CONF_H02_MODE_RESTRICTIONS = "h02_mode_restrictions"
CONF_H02_MODE_RESTRICTIONS_OPTIONS=["Cooling Only", "Heating Only", "Any Mode"]

# State sensor
CONF_S02_WATER_FLOW = "s02_water_flow"

# Dynamically calculated sensors, based on selected options/configuration
# CONF_MIN_TARGET_TEMPERATURE = "min_target_temperature"
# CONF_MAX_TARGET_TEMPERATURE = "max_target_temperature"

# the PC1001 board has 3 setpoints. The driver handles
# their assignments based on the current mode.
CONF_R01_SETPOINT_COOLING = "r01_setpoint_cooling"
CONF_R02_SETPOINT_HEATING = "r02_setpoint_heating"
CONF_R03_SETPOINT_AUTO = "r03_setpoint_auto"


hwp_ns = cg.esphome_ns.namespace("hwp")
PoolHeater = hwp_ns.class_("PoolHeater", climate.Climate, cg.PollingComponent)
ActiveModeSwitch = hwp_ns.class_("ActiveModeSwitch", switch.Switch, cg.Component)
UpdateStatusSwitch = hwp_ns.class_("UpdateStatusSwitch", switch.Switch, cg.Component)
GenerateCodeButton = hwp_ns.class_(
    "GenerateCodeButton", button.Button, cg.Component, cg.Parented
)


def create_throttle_avg_filter(sensor_name):
    return {
        CONF_FILTERS: [
            {
                CONF_THROTTLE_AVERAGE: "60s",
            }
        ]
    }


BASE_SCHEMA = climate.climate_schema(PoolHeater).extend(
    cv.polling_component_schema("30s")
).extend(
    {
        cv.Required(CONF_GPIO_NETPIN): pins.gpio_pin_schema(
            {CONF_OUTPUT: True, CONF_INPUT: True}
        ),
        cv.Optional(CONF_NAME, default="Pool Heater"): cv.Any(
            cv.All(
                cv.none,
                cv.requires_friendly_name(
                    "Name cannot be None when esphome->friendly_name is not set!"
                ),
            ),
            cv.string,
        ),
        cv.Optional(
            CONF_ACTIVE_MODE_SWITCH, default={"name": "Active Mode"}
        ): switch.switch_schema(
            ActiveModeSwitch,
            entity_category=ENTITY_CATEGORY_CONFIG,
            default_restore_mode="RESTORE_DEFAULT_OFF",
            icon="mdi:upload-network",
        ),
        cv.Optional(
            CONF_UPDATE_SENSORS_SWITCH, default={"name": "Update Sensors"}
        ): switch.switch_schema(
            UpdateStatusSwitch,
            entity_category=ENTITY_CATEGORY_CONFIG,
            default_restore_mode="RESTORE_DEFAULT_OFF",
            icon="mdi:upload-network",
        ),
        cv.Optional(
            CONF_GENERATE_CODE_BUTTON, default={"name": "Generate Code"}
        ): button.button_schema(
            GenerateCodeButton,
            entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
            icon="mdi:code-tags",
        ),
        cv.Optional(CONF_START_BUS_ON_SETUP, default=True): cv.boolean,
        cv.Optional(CONF_WEB_UI, default={}): cv.Schema(
            {
                cv.Optional(CONF_ENABLED): cv.boolean,
                cv.Optional(CONF_PATH, default="/hwp"): cv.All(
                    cv.string_strict,
                    cv.Length(min=1),
                    validate_web_ui_path,
                ),
                cv.Optional(CONF_PACKET_BUFFER_SIZE, default=80): cv.All(
                    cv.int_, cv.Range(min=1, max=240)
                ),
                cv.Optional(CONF_GRAPH_HISTORY_SIZE, default=240): cv.All(
                    cv.int_, cv.Range(min=1, max=480)
                ),
            }
        ),
        cv.Optional(CONF_UPDATE_INTERVAL, default="30s"): cv.All(
            cv.positive_time_period_milliseconds,
            cv.Range(min=core.TimePeriod(seconds=10), max=core.TimePeriod(seconds=1800)),
        ),
    }
)


def validate_web_ui(config):
    web_ui = dict(config.get(CONF_WEB_UI, {}))
    full_config = core.CORE.config
    has_web_server = full_config is not None and CONF_WEB_SERVER in full_config
    enabled = web_ui.get(CONF_ENABLED)
    if enabled is None and full_config is not None:
        web_ui[CONF_ENABLED] = has_web_server
    elif enabled and not has_web_server and getattr(core.CORE, "testing_mode", False):
        raise cv.Invalid("web_ui.enabled requires an ESPHome web_server: component")
    config[CONF_WEB_UI] = web_ui
    return config


def final_validate_web_ui(config):
    web_ui = dict(config.get(CONF_WEB_UI, {}))
    full_config = fv.full_config.get()
    has_web_server = CONF_WEB_SERVER in full_config
    enabled = web_ui.get(CONF_ENABLED)
    if enabled is None:
        web_ui[CONF_ENABLED] = has_web_server
    elif enabled and not has_web_server:
        raise cv.Invalid("web_ui.enabled requires an ESPHome web_server: component")
    config[CONF_WEB_UI] = web_ui
    return config


FINAL_VALIDATE_SCHEMA = final_validate_web_ui
INPUT_TYPES_TEMPLATE = dict[str, dict](
    {
        CONF_NUMBER: {
            "schema": number.number_schema,
            "registration_function": number.register_number,
            "class_": number.Number,
            "suffix": CONF_NUMBER,
        },
        "select": {
            "schema": select.select_schema,
            "registration_function": select.register_select,
            "class_": select.Select,
            "suffix": "select",
        },
    }
)


INPUTS = dict[str, tuple[cv.Schema, callable]](
    {
        CONF_D01_DEFROST_START: (
            "Defost start temperature",
            CONF_NUMBER,
            {
                "icon": "mdi:thermometer-chevron-up",
                "unit_of_measurement": UNIT_CELSIUS,
                "device_class": DEVICE_CLASS_TEMPERATURE,
            },
            {"min_value": -30, "max_value": 0, "step": 0.5},
        ),
        CONF_D02_DEFROST_END: (
            "Defrost end temperature",
            CONF_NUMBER,
            {
                "icon": "mdi:thermometer-chevron-down",
                "unit_of_measurement": UNIT_CELSIUS,
                "device_class": DEVICE_CLASS_TEMPERATURE,
            },
            {"min_value": 0, "max_value": 30, "step": 0.5},
        ),
        CONF_D03_DEFROSTING_CYCLE_TIME: (
            "Defrosting cycle time",
            CONF_NUMBER,
            {
                "icon": "mdi:timer-marker",
                "unit_of_measurement": UNIT_MINUTE,
                "device_class": DEVICE_CLASS_DURATION,
            },
            {"min_value": 0, "max_value": 90, "step": 1},
        ),
        CONF_D04_MAX_DEFROST_TIME: (
            "Max Defrost Time",
            CONF_NUMBER,
            {
                "icon": "mdi:timer-marker",
                "unit_of_measurement": UNIT_MINUTE,
                "device_class": DEVICE_CLASS_DURATION,
            },
            {"min_value": 0, "max_value": 20, "step": 1},
        ),
        CONF_D05_MIN_ECONOMY_DEFROST_TIME: (
            "Min Economy Defrost Time",
            CONF_NUMBER,
            {
                "icon": "mdi:timer-marker",
                "unit_of_measurement": UNIT_MINUTE,
                "device_class": DEVICE_CLASS_DURATION,
            },
            {"min_value": 0, "max_value": 20, "step": 1},
        ),
        CONF_D06_DEFROST_ECO_MODE: (
            "Defrost Eco Mode",
            "select",
            {
                "icon": "mdi:sprout",
            },
            {"options": CONF_D06_DEFROST_ECO_MODE_OPTIONS},
        ),
        CONF_R04_RETURN_DIFF_COOLING: (
            "Return Diff Cooling",
            CONF_NUMBER,
            {
                "icon": "mdi:thermometer-chevron-up",
                "unit_of_measurement": UNIT_CELSIUS,
                "device_class": DEVICE_CLASS_TEMPERATURE,
            },
            {"min_value": 0, "max_value": 10, "step": 0.5},
        ),
        CONF_R05_SHUTDOWN_TEMP_DIFF_WHEN_COOLING: (
            "Shutdown Temp Diff When Cooling",
            CONF_NUMBER,
            {
                "icon": "mdi:thermometer-chevron-down",
                "unit_of_measurement": UNIT_CELSIUS,
                "device_class": DEVICE_CLASS_TEMPERATURE,
            },
            {"min_value": 0, "max_value": 10, "step": 0.5},
        ),
        CONF_R06_RETURN_DIFF_HEATING: (
            "Return Diff Heating",
            CONF_NUMBER,
            {
                "icon": "mdi:thermometer",
                "unit_of_measurement": UNIT_CELSIUS,
                "device_class": DEVICE_CLASS_TEMPERATURE,
            },
            {"min_value": 0, "max_value": 10, "step": 0.5},
        ),
        CONF_R07_SHUTDOWN_DIFF_HEATING: (
            "Shutdown Temp Diff When Heating",
            CONF_NUMBER,
            {
                "icon": "mdi:thermometer-off",
                "unit_of_measurement": UNIT_CELSIUS,
                "device_class": DEVICE_CLASS_TEMPERATURE,
            },
            {"min_value": 0, "max_value": 10, "step": 0.5},
        ),
        CONF_U02_PULSES_PER_LITER: (
            "Pulses Per Liter",
            CONF_NUMBER,
            {
                "icon": "mdi:speedometer",
            },
            {"min_value": 0, "max_value": 300, "step": 1},
        ),
        CONF_U01_FLOW_METER: (
            "Flow Meter",
            "select",
            {
                "icon": "mdi:water-sync",
            },
            {"options": CONF_U01_FLOW_METER_OPTIONS},
        ),
        CONF_H02_MODE_RESTRICTIONS: (
            "Mode Restrictions",
            "select",
            {"icon": "mdi:clipboard-check-multiple"},
            {"options": CONF_H02_MODE_RESTRICTIONS_OPTIONS},
        ),
        CONF_F02_FAN_HIGH_SPEED_COOL_SETPOINT: (
            "Fan High Speed Cool Setpoint",
            CONF_NUMBER,
            {
                "icon": "mdi:fan-speed-3",
                "unit_of_measurement": UNIT_CELSIUS,
                "device_class": DEVICE_CLASS_TEMPERATURE,
            },
            {"min_value": -30, "max_value": 60, "step": 0.5},
        ),
        CONF_F03_FAN_LOW_SPEED_TEMP_IN_COOLING_SET_POINT: (
            "Fan Low Speed Cooling Temp",
            CONF_NUMBER,
            {
                "icon": "mdi:fan-speed-1",
                "unit_of_measurement": UNIT_CELSIUS,
                "device_class": DEVICE_CLASS_TEMPERATURE,
            },
            {"min_value": -30, "max_value": 60, "step": 0.5},
        ),
        CONF_F04_FAN_STOP_TEMP_IN_COOLING_SET_POINT: (
            "Fan Stop Cooling Temp",
            CONF_NUMBER,
            {
                "icon": "mdi:fan-off",
                "unit_of_measurement": UNIT_CELSIUS,
                "device_class": DEVICE_CLASS_TEMPERATURE,
            },
            {"min_value": -30, "max_value": 60, "step": 0.5},
        ),
        CONF_F05_FAN_HIGH_SPEED_TEMP_IN_HEATING_SET_POINT: (
            "Fan High Speed Heating Temp",
            CONF_NUMBER,
            {
                "icon": "mdi:fan-speed-3",
                "unit_of_measurement": UNIT_CELSIUS,
                "device_class": DEVICE_CLASS_TEMPERATURE,
            },
            {"min_value": -30, "max_value": 60, "step": 0.5},
        ),
        CONF_F06_FAN_LOW_SPEED_TEMP_IN_HEATING_SET_POINT: (
            "Fan Low Speed Heating Temp",
            CONF_NUMBER,
            {
                "icon": "mdi:fan-speed-1",
                "unit_of_measurement": UNIT_CELSIUS,
                "device_class": DEVICE_CLASS_TEMPERATURE,
            },
            {"min_value": -30, "max_value": 60, "step": 0.5},
        ),
        CONF_F07_FAN_STOP_TEMP_IN_HEATING_SET_POINT: (
            "Fan Stop Heating Temp",
            CONF_NUMBER,
            {
                "icon": "mdi:fan-off",
                "unit_of_measurement": UNIT_CELSIUS,
                "device_class": DEVICE_CLASS_TEMPERATURE,
            },
            {"min_value": -30, "max_value": 60, "step": 0.5},
        ),
        CONF_F08_FAN_LOW_SPEED_RUNNING_TIME: (
            "Fan Low Speed Running Time",
            CONF_NUMBER,
            {
                "icon": "mdi:timer-outline",
                "unit_of_measurement": UNIT_MINUTE,
                "device_class": DEVICE_CLASS_DURATION,
            },
            {"min_value": 0, "max_value": 255, "step": 1},
        ),
        CONF_F09_FAN_STOP_LOW_SPEED_RUNNING_TIME: (
            "Fan Stop Low Speed Running Time",
            CONF_NUMBER,
            {
                "icon": "mdi:timer-off-outline",
                "unit_of_measurement": UNIT_MINUTE,
                "device_class": DEVICE_CLASS_DURATION,
            },
            {"min_value": 0, "max_value": 255, "step": 1},
        ),
        CONF_F10_FAN_SPEED_CONTROL_TEMP: (
            "Fan Speed Control Temperature",
            "select",
            {"icon": "mdi:thermometer-lines"},
            {"options": CONF_F10_FAN_SPEED_CONTROL_TEMP_OPTIONS},
        ),
        CONF_F11_SPEED_CONTROL_MODULE: (
            "Speed Control Module",
            "select",
            {"icon": "mdi:fan-cog"},
            {"options": CONF_F11_SPEED_CONTROL_MODULE_OPTIONS},
        ),
        CONF_F12_MIN_FAN_VOLTAGE_PCT: (
            "Min Fan Voltage",
            CONF_NUMBER,
            {
                "icon": "mdi:sine-wave",
                "unit_of_measurement": "%",
            },
            {"min_value": 0, "max_value": 100, "step": 1},
        ),
        CONF_F13_MAX_FAN_VOLTAGE_PCT: (
            "Max Fan Voltage",
            CONF_NUMBER,
            {
                "icon": "mdi:sine-wave",
                "unit_of_measurement": "%",
            },
            {"min_value": 0, "max_value": 100, "step": 1},
        ),
      
    }
)

SENSORS = dict[str, tuple[str, cv.Schema, callable]](
    {
        CONF_S02_WATER_FLOW: (
            "Water Flow",
            binary_sensor.binary_sensor_schema(
                icon="mdi:water",
                entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
            ),
            binary_sensor.register_binary_sensor,
            None,
        ),
        CONF_R01_SETPOINT_COOLING: (
            "Cooling Setpoint",
            sensor.sensor_schema(
                unit_of_measurement=UNIT_CELSIUS,
                device_class=DEVICE_CLASS_TEMPERATURE,
                # state_class=STATE_CLASS_MEASUREMENT,
                accuracy_decimals=1,
                icon="mdi:thermostat",
            ),
            sensor.register_sensor,
            create_throttle_avg_filter,
        ),
        CONF_R02_SETPOINT_HEATING: (
            "Heating Setpoint",
            sensor.sensor_schema(
                unit_of_measurement=UNIT_CELSIUS,
                device_class=DEVICE_CLASS_TEMPERATURE,
                # state_class=STATE_CLASS_MEASUREMENT,
                accuracy_decimals=1,
                icon="mdi:thermostat",
            ),
            sensor.register_sensor,
            create_throttle_avg_filter,
        ),
        CONF_R03_SETPOINT_AUTO: (
            "Auto Setpoint",
            sensor.sensor_schema(
                unit_of_measurement=UNIT_CELSIUS,
                device_class=DEVICE_CLASS_TEMPERATURE,
                # state_class=STATE_CLASS_MEASUREMENT,
                accuracy_decimals=1,
                icon="mdi:thermostat-auto",
            ),
            sensor.register_sensor,
            create_throttle_avg_filter,
        ),
        CONF_TEMPERATURE_OUTLET: (
            "Outlet Temperature",
            sensor.sensor_schema(
                unit_of_measurement=UNIT_CELSIUS,
                device_class=DEVICE_CLASS_TEMPERATURE,
                state_class=STATE_CLASS_MEASUREMENT,
                accuracy_decimals=1,
                icon="mdi:sun-thermometer-outline",
            ),
            sensor.register_sensor,
            create_throttle_avg_filter,
        ),
        CONF_R08_MIN_COOL_SETPOINT: (
            "Min Cool Setpoint",
            sensor.sensor_schema(
                unit_of_measurement=UNIT_CELSIUS,
                device_class=DEVICE_CLASS_TEMPERATURE,
                # state_class=STATE_CLASS_MEASUREMENT,
                accuracy_decimals=1,
                icon="mdi:thermostat",
            ),
            sensor.register_sensor,
            create_throttle_avg_filter,
        ),
        CONF_R09_MAX_COOLING_SETPOINT: (
            "Max Cooling Setpoint",
            sensor.sensor_schema(
                unit_of_measurement=UNIT_CELSIUS,
                device_class=DEVICE_CLASS_TEMPERATURE,
                # state_class=STATE_CLASS_MEASUREMENT,
                accuracy_decimals=1,
                icon="mdi:thermostat",
            ),
            sensor.register_sensor,
            create_throttle_avg_filter,
        ),
        CONF_R10_MIN_HEATING_SETPOINT: (
            "Min Heating Setpoint",
            sensor.sensor_schema(
                unit_of_measurement=UNIT_CELSIUS,
                device_class=DEVICE_CLASS_TEMPERATURE,
                # state_class=STATE_CLASS_MEASUREMENT,
                accuracy_decimals=1,
                icon="mdi:thermostat",
            ),
            sensor.register_sensor,
            create_throttle_avg_filter,
        ),
        CONF_R11_MAX_HEATING_SETPOINT: (
            "Max Heating Setpoint",
            sensor.sensor_schema(
                unit_of_measurement=UNIT_CELSIUS,
                device_class=DEVICE_CLASS_TEMPERATURE,
                # state_class=STATE_CLASS_MEASUREMENT,
                accuracy_decimals=1,
                icon="mdi:thermostat",
            ),
            sensor.register_sensor,
            create_throttle_avg_filter,
        ),
        CONF_TEMPERATURE_SUCTION: (
            "Suction Temperature",
            sensor.sensor_schema(
                unit_of_measurement=UNIT_CELSIUS,
                device_class=DEVICE_CLASS_TEMPERATURE,
                state_class=STATE_CLASS_MEASUREMENT,
                accuracy_decimals=1,
                icon="mdi:sun-thermometer-outline",
            ),
            sensor.register_sensor,
            create_throttle_avg_filter,
        ),
        CONF_TEMPERATURE_COIL: (
            "Coil Temperature",
            sensor.sensor_schema(
                unit_of_measurement=UNIT_CELSIUS,
                device_class=DEVICE_CLASS_TEMPERATURE,
                state_class=STATE_CLASS_MEASUREMENT,
                accuracy_decimals=1,
                icon="mdi:air-conditioner",
            ),
            sensor.register_sensor,
            create_throttle_avg_filter,
        ),
        CONF_TEMPERATURE_AMBIENT: (
            "Ambient Temperature",
            sensor.sensor_schema(
                unit_of_measurement=UNIT_CELSIUS,
                device_class=DEVICE_CLASS_TEMPERATURE,
                state_class=STATE_CLASS_MEASUREMENT,
                accuracy_decimals=1,
                icon="mdi:thermometer",
            ),
            sensor.register_sensor,
            create_throttle_avg_filter,
        ),
        CONF_TEMPERATURE_EXHAUST: (
            "Exhaust Temperature",
            sensor.sensor_schema(
                unit_of_measurement=UNIT_CELSIUS,
                device_class=DEVICE_CLASS_TEMPERATURE,
                state_class=STATE_CLASS_MEASUREMENT,
                accuracy_decimals=1,
                icon="mdi:smoke-detector",
            ),
            sensor.register_sensor,
            create_throttle_avg_filter,
        ),
        CONF_ACTUAL_STATUS: (
            "Actual Status",
            text_sensor.text_sensor_schema(
                icon="mdi:heat",
                entity_category=ENTITY_CATEGORY_DIAGNOSTIC,

            ),
            text_sensor.register_text_sensor,
            None,
        ),
        CONF_HEATER_STATUS_CODE: (
            "Heater Status",
            text_sensor.text_sensor_schema(
                icon="mdi:alert-circle-outline",
                entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
            ),
            text_sensor.register_text_sensor,
            None,
        ),
        CONF_HEATER_STATUS_DESCRIPTION: (
            "Status Description",
            text_sensor.text_sensor_schema(
                icon="mdi:information-outline",
                entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
            ),
            text_sensor.register_text_sensor,
            None,
        ),
        CONF_HEATER_STATUS_SOLUTION: (
            "Status Solution",
            text_sensor.text_sensor_schema(
                icon="mdi:toolbox-outline",
                entity_category=ENTITY_CATEGORY_DIAGNOSTIC,
            ),
            text_sensor.register_text_sensor,
            None,
        ),
    }
)

SENSORS_SCHEMA = cv.All(
    {
        cv.Optional(
            sensor_designator,
            default={
                "name": f"{sensor_name}",
                "disabled_by_default": "false",
                **(filter_creation(sensor_designator) if filter_creation else {}),
            },
        ): sensor_schema
        for sensor_designator, (
            sensor_name,
            sensor_schema,
            _,
            filter_creation,
        ) in SENSORS.items()
    }
)

# for each inputs item in the list, declare the associated class name in the 
# heat pump name space and update the list
for sensor_designator, (
    sensor_name,
    schema_name,
    schema_options,
    register_options,
) in INPUTS.items():
    schema_registry = INPUT_TYPES_TEMPLATE[schema_name]
    schema_options["class_"] = (
        hwp_ns.class_(
            f'{sensor_designator}_{schema_registry["suffix"]}',
            schema_registry["class_"],
        )
        if len(schema_registry["suffix"]) > 0
        else schema_registry["class_"]
    )
    schema_options["entity_category"] = ENTITY_CATEGORY_CONFIG
    INPUTS[sensor_designator] = (
        sensor_name,
        schema_name,
        schema_options,
        register_options,
    )

# create the overall input schema from all the inputs, each with its schema type, 
# assigning the name and passing schema creation options when specified
INPUTS_SCHEMA = cv.All(
    {
        cv.Optional(sensor_designator, default={"name": f"{sensor_name}"}): INPUT_TYPES_TEMPLATE[
            schema_name
        ]["schema"](**schema_options)
        for sensor_designator, (
            sensor_name,
            schema_name,
            schema_options,
            _,
        ) in INPUTS.items()
    }
)

# extend the base schema with the overall input schema and the sensor schema
CONFIG_SCHEMA = cv.All(
    BASE_SCHEMA.extend(
    {
        cv.Optional(CONF_SENSORS, default={}): SENSORS_SCHEMA,
        cv.Optional(CONF_INPUT, default={}): INPUTS_SCHEMA,
    }
    ),
    validate_web_ui,
)


def include_esp_driver_rmt():
    include_builtin_idf_component = getattr(
        esp32, "include_builtin_idf_component", None
    )
    if include_builtin_idf_component is None:
        return
    include_builtin_idf_component("esp_driver_rmt")


async def to_code(config):

    include_esp_driver_rmt()

    pin_component = await cg.gpio_pin_expression(config[CONF_GPIO_NETPIN])
    # max_buffer_count = config[CONF_MAX_BUFFER_COUNT]
    heater_component = cg.new_Pvariable(config[CONF_ID], pin_component)
    cg.add(heater_component.set_start_bus_on_setup(config[CONF_START_BUS_ON_SETUP]))
    web_ui = config[CONF_WEB_UI]
    web_ui_enabled = web_ui.get(CONF_ENABLED, False)
    cg.add(heater_component.set_web_dashboard_enabled(web_ui_enabled))
    cg.add(heater_component.set_web_dashboard_path(web_ui[CONF_PATH]))
    cg.add(
        heater_component.set_web_dashboard_packet_buffer_size(
            web_ui[CONF_PACKET_BUFFER_SIZE]
        )
    )
    cg.add(
        heater_component.set_web_dashboard_graph_history_size(
            web_ui[CONF_GRAPH_HISTORY_SIZE]
        )
    )
    if web_ui_enabled:
        web_server_component = await cg.get_variable(
            core.CORE.config[CONF_WEB_SERVER][CONF_ID]
        )
        cg.add(heater_component.set_web_server(web_server_component))

    await cg.register_component(heater_component, config)
    await climate.register_climate(heater_component, config)

    # Sensors
    for sensor_designator, (_, _, registration_function, _) in SENSORS.items():
        sensor_conf = config[CONF_SENSORS][sensor_designator]
        sensor_component = cg.new_Pvariable(sensor_conf[CONF_ID])
        await registration_function(sensor_component, sensor_conf)
        cg.add(
            getattr(heater_component, f"set_{sensor_designator}_sensor")(
                sensor_component
            )
        )

    # Generate the code for all inputs and register them
    for sensor_designator, (
        _,
        schema_name,
        _,
        register_options,
    ) in INPUTS.items():
        if sensor_designator not in config[CONF_INPUT]:
            continue
        input_conf = config[CONF_INPUT][sensor_designator]
        input_component = cg.new_Pvariable(input_conf[CONF_ID])
        registration_function = INPUT_TYPES_TEMPLATE[schema_name]["registration_function"]
        await registration_function(input_component, input_conf, **register_options)
        await cg.register_parented(input_component, heater_component)
        cg.add(
            getattr(heater_component, f"set_{sensor_designator}_sensor")(
                input_component
            )
        )
    # Debug Settings
    if am_switch_conf := config.get(CONF_ACTIVE_MODE_SWITCH):
        switch_component = await switch.new_switch(am_switch_conf)
        await cg.register_component(switch_component, am_switch_conf)
        await cg.register_parented(switch_component, heater_component)
    if us_switch_conf := config.get(CONF_UPDATE_SENSORS_SWITCH):
        us_switch_component = await switch.new_switch(us_switch_conf)
        await cg.register_component(us_switch_component, us_switch_conf)
        await cg.register_parented(us_switch_component, heater_component)
    if generate_code_conf := config.get(CONF_GENERATE_CODE_BUTTON):
        button_component = await button.new_button(generate_code_conf)
        await cg.register_component(button_component, generate_code_conf)
        await cg.register_parented(button_component, heater_component)
