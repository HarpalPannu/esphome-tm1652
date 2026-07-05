# ESPHome TM1652 Component

An [ESPHome](https://esphome.io/) external component for the **TM1652** LED driver IC, designed for the WeActStudio 4-digit seven-segment digital tube module.

## Wiring

The TM1652 uses a single-wire UART protocol (TX only).

```
ESP Board              Digital Tube Module
─────────              ───────────────────
TX (GPIO)  ──────────  SDA (data input)
GND        ──────────  GND
3.3V/5V    ──────────  VCC
```

## Configuration

To use this component, add the repository as an external component in your ESPHome YAML configuration:

```yaml
external_components:
  - source:
      type: git
      url: https://github.com/HarpalPannu/esphome-tm1652
    components: [tm1652]

uart:
  id: tm1652_uart
  tx_pin: GPIO39
  baud_rate: 19200
  data_bits: 8
  parity: ODD
  stop_bits: 1

display:
  - platform: tm1652
    id: my_display
    uart_id: tm1652_uart
    intensity: 7
    drive_current: 4
    update_interval: 1s
    lambda: |-
      it.print("12:34");
```

## Features

- **Runtime Brightness**: Call `it.set_brightness(0.0 - 1.0)` in lambdas to adjust PWM duty cycle.
- **Segment Current Limit**: Configurable via `drive_current` (1–8) in YAML configuration.
- **Characters Supported**: `0`–`9`, `A`–`Z` (case-insensitive), space, dash (`-`), degree (`*` / `~`).
- **Colon / DP Support**: Decimals (`.`) and colons (`:`) are automatically merged into the preceding digits.
