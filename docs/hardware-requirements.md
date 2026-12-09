# Hardware requirements and safety

- ESP32 development board with an available UART.
- PZEM-004T V3.0 in the exact supported configuration.
- Correctly rated enclosed metering installation, conductors and protection.
- Suitable isolated low-voltage supply for ESP32.
- Enclosure, strain relief and terminal protection.

Mains electricity is hazardous. A qualified electrician must select, install, inspect and test the mains-side arrangement. Never connect mains voltage to ESP32 GPIO or USB. Confirm the exact PZEM variant, interface and manufacturer instructions before assembly. UART pins 16/17 in the firmware are example defaults only.
