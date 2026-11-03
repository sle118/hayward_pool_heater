# Hayward Pool Heater ESPHome Component

This project is a continuation and enhancement of the original work by [njanik](https://github.com/njanik/hayward-pool-heater-mqtt), which focused on interfacing with Hayward pool heaters using MQTT. This new project aims to integrate the Hayward pool heater communication into the ESPHome ecosystem, enabling seamless integration with Home Assistant and providing more control and monitoring capabilities.

## Introduction

This project allows you to control and monitor your Hayward pool heater through Home Assistant using ESPHome. It supports receiving current parameters and sending commands to the heat pump, providing a comprehensive solution for pool heater automation. 

## READ FIRST !

This code is running on my own heat pump mostly in passive mode right now because summer is over and the pool is closed. I have done several tests with the active mode and feel somewhat confident that what is currently implemented with work and what would not wasn't enabled in the code.

It was safe to use for me, but as usual with open source code, at your own risk.

## Current state of the project
A lot of spare time was spent over a long period of time, with the initial goal of reverse engineering the protocol used by the Hayward pool heater. In order to simplify the analysis, I've crafted packet logging in such way that changes are highlighted so that I could observe the data while manipulating the configuration on the device. The majority of the packet content was identified by changing parameters back and forth as they are found in the technical manual found in the documents section of this project.

Packet type names are still not finalized and seem t encompass 3 main types:

- Clock: This packet is sent by the controller every minute, most likely to support the ability of the heat pump to support timed operations, for example for the fan speed.
- Configuration: Sent on average every 5 seconds or every 11 seconds, depending on the type. Several packet types encompass the full configuration of the heat pump, such as the operating mode, temperature, the mode restriction (cooling only, heating only, no restriction), the fan mode (low, high, timed, etc.), as well as some upper/lower limits for each set point (auto, cooling, heating). 
- Condition: Sent on average every 5 seconds or every 11 seconds, depending on the type. This packet type is sent by the heat pump to notify the controller of various state values such as temperatures for coil, inlet, outlet, ambient, etc. It also contains some indicators for fan state (off, high, low), the compressor state (off, on), etc.

Several of configuration attributes are exposed as a user modifiable input in home assistant, but I have left what I believe are critical ones as read only for now since messing up with their values could damage the heat pump itself. It is still possible to modify them if you want to, by following the procedure highlighted in the technical manual.

Some sensors are implemented but they are still not properly located in individual packets and any help here would be greatly appreciated. 

![image](https://github.com/user-attachments/assets/9b4c4c3f-089b-4ea6-93f9-9621bd967ba4)
![image](https://github.com/user-attachments/assets/30556d5b-51f3-4525-8e84-1f803e3f071b)
![image](https://github.com/user-attachments/assets/74d0d834-beb3-4d47-8349-582788f7b5d2)


## Supported Devices

The following pool heaters have been tested and are known to be compatible with the original work from [njanik]:
- **Trevium HP55TR** heat pump using a **PC1000** controller.
- **Hayward energy line pro** heat pump using a **PC1000** controller.
- **MONO 50 Basic** heat pump using a **CC203** controller.
- **Majestic** heat pump (Hayward white label) using a **PC1001** controller.
- **CPAC111** heat pump (Hayward) using a **PC1001** controller.

## Success Stories

Community examples are collected under [docs/success-stories](docs/success-stories/index.md). They include a reported [Hayward HP55TR E08 bypass and Home Assistant control installation](docs/success-stories/hp55tr-e08-bypass.md), an [HP65A/PC1000 compatibility report](docs/success-stories/hp65a-pc1000.md), and a [PAC PRIMA START MONO 80 PS / PC1001 installation](docs/success-stories/pac-prima-start-mono-80-ps-pc1001-ed-fr.md). These reports include attribution, wiring notes, software versions, and known limitations when available. See the [contribution guide](docs/success-stories/README.md) to share your own installation.


## Features
- **Receive Current Parameters:** Get real-time data from your pool heater, including temperatures and operating modes.
- **Send Commands:** Control your pool heater by sending commands such as setting the mode, adjusting temperatures, and turning the heater on or off.
- **Seamless Integration with Home Assistant:** Utilize the powerful capabilities of Home Assistant to automate and monitor your pool heater.
- **Optional Device-Served Field Dashboard:** When ESPHome `web_server:` is enabled, the component can serve a read-only HWP dashboard directly from the ESP32 at `/hwp`. This tablet-friendly view shows parsed values, recent packets, and simple trends without needing to carry a laptop running the Python annotator.
- **Optional Bench Simulator:** A separate ESPHome `hwp_simulator` component can run on a second ESP32 and replay fixture-derived heater traffic for bench testing. See [docs/hwp-simulator.md](docs/hwp-simulator.md) for setup, supported playbooks, API entities, and CONFIG_1 through CONFIG_6 registry write/echo behavior.

## Hardware Requirements

### Components

- **Recommended is any ESP32 based device supported by home assistant**
- **Bi-directional Logic Level Shifter**
- **Connection Wires**
- **Voltage regulator capable of lowering 12V to 5V**

### Connections

#### For PC1000 Controller

1. **Power Supply**: Since the PC1000 controller does not have a 5V source, use a 12V to 5V stepdown regulator to power the ESP32 and the level shifter.
   - Connect the input of the stepdown regulator to the 12V power source from the PC1000.
   - Connect the output of the stepdown regulator to the `5V` pin and `GND` of the ESP32.

2. **Bi-directional Level Shifter Connections**:
   - Connect the `5V` output from the stepdown regulator to the `HV` (high voltage) pin of the level shifter.
   - Connect the `3.3V` pin of the ESP32 to the `LV` (low voltage) pin of the level shifter.
   - Connect the `GND` from the PC1000, ESP32, and level shifter together.
   - Connect the `NET` pin of the PC1000 controller to `H1` (high voltage side) of the level shifter.
   - Connect the `D5` pin of the ESP32 to `L1` (low voltage side) of the level shifter.

3. **Ground Connection**:
   - Ensure that the `GND` of the PC1000 controller is connected to the `GND` of the ESP32.

#### For PC1001 Controller

1. **Power Supply**: The PC1001 controller provides a 5V source.
   - Connect the `+5V` and `GND` pins from the connector `CN16` on the PC1001 to the `5V` pin and `GND` of the ESP32.

2. **Bi-directional Level Shifter Connections**:
   - Connect the `+5V` from the PC1001 to the `HV` (high voltage) pin of the level shifter.
   - Connect the `3.3V` pin of the ESP32 to the `LV` (low voltage) pin of the level shifter.
   - Connect the `GND` from the PC1001, ESP32, and level shifter together.
   - Connect the `NET` pin of the PC1001 controller to `H1` (high voltage side) of the level shifter.
   - Connect the `D5` pin of the ESP32 to `L1` (low voltage side) of the level shifter.

3. **Ground Connection**:
   - Ensure that the `GND` of the PC1001 controller is connected to the `GND` of the ESP32.

By following these detailed steps, you can correctly connect the ESP32 to the Hayward pool heater controllers using a bi-directional level shifter. The level shifter ensures that the voltage levels are properly managed between the 5V signals from the controller and the 3.3V signals required by the ESP32.

**Note:** The 5V to 3.3V level shifter is mandatory because an ESP8266 is not 5V tolerant, and the heat pump controller does not operate with 3.3V.

**Note:** I have not tested this setup for the PC1000 so use at your own risk and confirm any successful attempt so I can adjust this readme.

## Software Setup

Use the `main` branch with the latest stable ESPHome and the ESP-IDF framework. The current revision, `2026.11.03.1`, is verified with ESPHome `2026.10.2`. The ESP-IDF 5 driver, dashboard, simulator, and frame-registration fixes previously developed on `hardware-test/esp-idf5-rmt` are now included in `main`.

Existing installations that explicitly select `hardware-test/esp-idf5-rmt` can change their source to `github://sle118/hayward_pool_heater@main`. During the upgrade, use `refresh: 0s` as shown below and rebuild the firmware to pick up the new component code.

The **Update Sensors** and **Active Mode** switches default to off on a fresh installation. Enable **Update Sensors** to publish helper sensor values. **Active Mode** enables command transmission; follow the [manual validation procedure](docs/testing/manual-hil.md) before enabling control on your heater. The latest registration fix has passed native and firmware build checks; device confirmation is still pending, as recorded in the [issue #18 validation report](docs/testing/issue-18-validation.md).

### ESPHome Configuration

Create a new ESPHome configuration file (e.g., `pool_heater.yaml`) with the following content:

#### Configuration Example
Assuming you have the level shifter connected to pin 22. 

```yaml
external_components:
  - source: github://sle118/hayward_pool_heater
    components: hwp

esp32:
  board: esp32dev
  framework:
    type: esp-idf

climate:
  - platform: hwp
    id: pool_heater
    name: "Pool Heater"
    pin_txrx: GPIO22 
```

#### Optional Web Dashboard

For field troubleshooting around the pool, enable ESPHome's web server and the HWP web UI. The HWP dashboard is read-only: it does not add heater-control buttons. It is meant to make decoded values and packet activity visible from a phone or tablet.

```yaml
web_server:
  auth:
    username: !secret web_user
    password: !secret web_password

climate:
  - platform: hwp
    id: pool_heater
    name: "Pool Heater"
    pin_txrx: GPIO22
    web_ui:
      enabled: true
      path: /hwp
```

After flashing, open `http://<device-address>/hwp`. The page has **Values**, **Frames**, **Packets**, and **Graphs** tabs. It uses `/hwp/state.json` for initial load and `/hwp/events` for live updates, and it follows the ESPHome web server authentication settings when auth is configured.

`web_ui` options:

| Option | Default | Notes |
|--------|---------|-------|
| `enabled` | `true` when `web_server:` is present, otherwise `false` | Set to `false` to keep `web_server:` enabled but skip the HWP dashboard. |
| `path` | `/hwp` | Dashboard base path. |
| `packet_buffer_size` | `80` | Number of recent packets kept in memory for the Packets tab. |
| `graph_history_size` | `240` | Number of numeric samples kept per graphed field. |

During an upgrade or hardware testing, make ESPHome refresh the external component source so it does not silently reuse a cached copy:

```yaml
external_components:
  - source: github://sle118/hayward_pool_heater@main
    components: [hwp]
    refresh: 0s
```

For reproducible testing, pin `source` to a commit SHA instead of a moving branch. The component logs its build revision at startup as `HWP component revision: ...` and includes the same `component_revision` in `dump_config`, which is the quickest way to confirm the firmware actually contains the expected component code.

#### Optional HWP Simulator

For bench testing without a live heater, flash a second ESP32 with the `hwp_simulator` component. The simulator exposes ESPHome API entities for playbooks, start/pause/step/reset controls, command injection, and diagnostics. It replays known heater packets and accepts controller writes to `CONFIG_1` through `CONFIG_6`, echoing the first changed registry packet in each decoded burst. Sensor/status playbook data remains simulator-owned.

```yaml
external_components:
  - source: github://sle118/hayward_pool_heater
    components: [hwp_simulator]
    refresh: 0s

esp32:
  board: esp32dev
  framework:
    type: esp-idf

hwp_simulator:
  id: hwp_sim
  pin_txrx: GPIO16
  startup_playbook: normal_idle
  packet_buffer_size: 120
  active_on_boot: false
```

The simulator is documented in [docs/hwp-simulator.md](docs/hwp-simulator.md), with the bench HIL workflow in [docs/testing/simulator-hil.md](docs/testing/simulator-hil.md). It is a repeatable regression/stability tool, not a substitute for supervised validation on real heater hardware.

### Future Goals
This project aims to eventually be merged into the official ESPHome repository, making it easier for users to integrate and use the Hayward pool heater component. Before it can get there, more protocol analysis will be needed, especially to understand how states are communicated back (compressor running/standby, etc). For example, these error conditions should be decoded:

| Code  | Description                                                                                                 | Solution                                                                                                                                                    |
|-------|-------------------------------------------------------------------------------------------------------------|-------------------------------------------------------------------------------------------------------------------------------------------------------------|
| **P01** | Water inlet sensor malfunction | The sensor is open or short-circuited. | Check or replace the sensor. |
| **P02** | Water outlet sensor malfunction | The sensor is open or short-circuited. | Check or replace the sensor. |
| **P05** | Defrost sensor malfunction | The sensor is open or short-circuited. | Check or replace the sensor. |
| **P04** | Outside temperature sensor malfunction | The sensor is open or short-circuited. | Check or replace the sensor. |
| **E06** | Large temperature difference between inlet and outlet water | Insufficient water flow, too low or too high water pressure difference. | Check the water flow or system obstruction. |
| **E07** | Antifreeze protection in cooling mode | Insufficient outlet water flow. | Check the water flow or outlet water temperature sensor. |
| **E19** | Level 1 antifreeze protection | Ambient or inlet water temperature is too low. | |
| **E29** | Level 2 antifreeze protection | Ambient or inlet water temperature is even lower. | |
| **E01** | High pressure protection | Refrigerant circuit pressure is too high, water flow is too low, evaporator is blocked, or air flow is too low. | - Check the high pressure switch and refrigerant circuit pressure. <br> - Check the water or air flow. <br> - Ensure the flow controller is working properly. <br> - Check the inlet/outlet water valves. <br> - Check the bypass setting. |
| **E02** | Low pressure protection | Refrigerant circuit pressure is too low, air flow is too low, or evaporator is blocked. | - Check the low pressure switch and refrigerant circuit pressure for leaks. <br> - Clean the evaporator surface. <br> - Check the fan speed. <br> - Ensure air can circulate freely through the evaporator. |
| **E03** | Flow detector malfunction | Insufficient water flow or the detector is short-circuited or defective. | - Check the water flow. <br> - Check the filtration pump and flow detector for faults. |
| **EE8** | Communication problem | LED controller or PCB connection malfunction. | Check the cable connections. |


### Credits
Special thanks to the original author njanik for the groundwork on understanding the Hayward pool heater protocol and for the original MQTT bridge project. Additional thanks to the contributors from the French Arduino community, especially plode, and to GitHub users @jruibarroso and @marcphilibert for their contributions.

### Original Reverse Engineering Topic (in French)
Special thx to the french arduino community, and especially to plode and [].
[Whole reverse engineering topic (in french)](https://forum.arduino.cc/index.php?topic=258722.0)

### License
This project is licensed under the MIT License.
