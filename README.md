# E-PASS — Battery Management System (BMS) Firmware & Dashboard

Firmware prototype for a Battery Management System (BMS) with I2C power sensing (`Adafruit_INA219`), internal-resistance & Peukert-based State of Health (SOH) estimation, MOSFET-based failover switching, and a standalone pre-built React dashboard.

---

## Tech Stack

- **Firmware (`epass.cpp`):** C++ (Arduino / STM32-style pinout: `PB8` SCL, `PB9` SDA, `D8–D12` GPIOs), `Wire.h`, `Adafruit_INA219`
- **Dashboard (`epass_battery_dashboard_standalone.html`):** Pre-built standalone single-file React HTML bundle

---

## Repository Layout

```text
E-PASS/
├── epass.cpp                              # BMS firmware: INA219 sensing, SOH estimation, LED/MOSFET control
└── epass_battery_dashboard_standalone.html # Standalone pre-built React dashboard UI
```

---

## How `epass.cpp` Works

1. Reads bus voltage (`V`), current (`A`), and power (`W`) every loop via `Adafruit_INA219` over I2C (`PB8`/`PB9`).
2. Tracks open-circuit voltage (`Voc`) when `|current| < 0.03 A`, estimates internal resistance (`Ri`), compensated voltage (`Vth`), and Peukert factor (`peukert`, constrained to `60–100`).
3. Computes weighted State of Health: `SOH = 0.5 * Ri_factor + 0.3 * P_factor + 0.2 * T_factor`.
4. Transitions between `NORMAL`, `WARNING` (`V < 11.8 V`), and `FAILSAFE` (`V < 11.2 V` or `T > 55 °C`), toggling `MOSFET_MAIN` / `MOSFET_BACKUP` and status LEDs (`LED_MAIN`, `LED_WARNING`, `LED_FAILSAFE`).
5. Streams CSV telemetry at `115200` baud every 2 seconds:
   `voltage,current,power,temp,health,ri,vth,peukert,state`

> **Hardware note:** Temperature is currently mocked via `random(35, 46)` in `epass.cpp` (`// Mock temperature until DS18B20 is fixed`).

---

## How to Run

1. **Firmware:** Open `epass.cpp` in Arduino IDE or PlatformIO targeting your STM32/Arduino board with `Adafruit_INA219` installed, flash to the board, and open the Serial Monitor at `115200` baud.
2. **Dashboard:** Open `epass_battery_dashboard_standalone.html` directly in a modern web browser.
