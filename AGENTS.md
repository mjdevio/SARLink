# SARLink Agent Instructions

## Project Context
SARLink is a Search and Rescue LoRa mesh network built on the Heltec V3 (ESP32-S3 + SX1262 LoRa + OLED). Our goal is to route critical text messages and GPS telemetry across off-grid environments where direct line-of-sight is impossible.

## Hardware Constraints
- **MCU:** ESP32-S3. Plenty of flash, but battery power is heavily constrained. Deep sleep must be utilized whenever possible.
- **Radio:** SX1262 via `jgromes/RadioLib`. Maximum payload size is 255 bytes, but we must keep packets as small as possible to minimize on-air time and battery draw.
- **Board Management:** Use `ropg/heltec_esp32_lora_v3` to handle Vext (sensor power), battery voltage reading, and the OLED display.

## Architectural Rules
1. **Memory & Structs:** Pack all C++ structs tightly. Use `__attribute__((packed))` for over-the-air payloads. 
2. **Modularity:** Do not dump everything into `src/main.cpp`. Build isolated classes in the `/lib` folder (e.g., `/lib/SARPacket`, `/lib/PowerMgmt`).
3. **Strings:** Avoid standard `String` objects where possible to prevent heap fragmentation. Use `char` arrays and `snprintf`.
4. **Blocking Code:** Never use `delay()` in the main loop. State machines and non-blocking `millis()` timing are required.
5. **No External APIs:** This system is entirely off-grid. Code must never attempt to reach out to the internet.

## Output Expectations
When generating code, provide comprehensive inline comments explaining bitwise operations and routing logic, as this code will be audited for life-safety deployment.
