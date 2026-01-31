# TMC5160 Debug Function Project

## Project Overview
This project provides a comprehensive debug and status checking tool for the TMC5160 stepper motor driver, specifically designed for Teensy 4.1.

## What Was Built
A complete debug function that checks:
1. **Communication Test** - Verifies SPI/UART communication with the TMC5160
2. **IC Version Check** - Confirms correct chip (0x30)
3. **Global Status (GSTAT)** - Reset flags, driver errors, charge pump status
4. **Input Pin Status** - Wiring verification for all input pins
5. **Driver Status (DRV_STATUS)** - Critical diagnostics:
   - Shorts (to ground/supply, phases A/B)
   - Open load detection
   - Overtemperature warnings/errors
   - Current levels
   - StallGuard status
   - StealthChop/Fullstep mode
6. **Ramp Status** - Motion controller state
7. **Position & Motion** - Current position, target, speed
8. **Encoder Status** - If encoder is configured
9. **Configuration Summary** - Current settings
10. **Summary & Recommendations** - Overall health assessment

## Project Structure
```
TMC5160Datasheet/
├── lib/
│   └── TMC5160/              # TMC5160 library files
│       ├── ArxTypeTraits.h    # Compatibility header for Bitfield.h
│       ├── Bitfield.h         # Bit field manipulation
│       ├── TMC5160.h          # Main library header
│       ├── TMC5160.cpp       # Main library implementation
│       ├── TMC5160_SPI.cpp   # SPI interface implementation
│       ├── TMC5160_UART.cpp   # UART interface implementation
│       └── TMC5160_registers.h # Register definitions
├── src/
│   └── main.cpp              # Debug function (PlatformIO entry point)
├── platformio.ini            # PlatformIO configuration
└── .gitignore                # Git ignore rules
```

## Hardware Setup (Teensy 4.1)

### SPI Mode (Default)
- **MOSI**: Pin 11 → TMC5160 SDI
- **MISO**: Pin 12 → TMC5160 SDO
- **SCK**: Pin 13 → TMC5160 SCK
- **CS**: Pin 10 → TMC5160 CSN (configurable in code)
- **DRV_ENN**: Pin 9 → TMC5160 DRV_ENN (optional, configurable)
- **GND**: Common ground
- **VCC_IO**: 3.3V → TMC5160 VCC_IO
- **VS**: Motor power supply → TMC5160 VS

**Mode Pins:**
- CLK16 → GND (use internal clock)
- SPI_MODE → VCC_IO (SPI mode)
- SD_MODE → GND (internal step/dir)

### UART Mode (Alternative)
- Use Serial1, Serial2, or Serial3
- Requires RS485 transceiver
- See code comments for wiring details

## Configuration

### Pin Configuration
Edit `src/main.cpp` to change pin assignments:
```cpp
#ifdef USE_SPI
  const uint8_t SPI_CS = 10;       // Change CS pin here
  const uint8_t SPI_DRV_ENN = 9;   // Change enable pin here
#endif
```

### Interface Selection
Uncomment the desired interface in `src/main.cpp`:
```cpp
#define USE_SPI    // For SPI interface
// #define USE_UART  // For UART interface
```

### Motor Parameters
Adjust in `setup()` function:
```cpp
motorParams.globalScaler = 98;  // Adjust based on sense resistors
motorParams.irun = 16;          // Run current (0-31)
motorParams.ihold = 8;          // Hold current (0-31)
```

## Compilation & Usage

### Using PlatformIO
```bash
# Compile
pio run -e teensy41

# Upload
pio run -e teensy41 -t upload

# Monitor serial output
pio device monitor
```

### Serial Output
The debug function runs automatically every 10 seconds and outputs:
- Communication status
- IC version
- All status registers
- Wiring check results
- Driver diagnostics
- Motion status
- Configuration summary

## Key Features

### Register Verification
All registers used match TMC5160 datasheet:
- **GSTAT** (0x01): Global status flags
- **IO_INPUT_OUTPUT** (0x04): Pin states and IC version
- **DRV_STATUS** (0x6F): Driver diagnostics
- **RAMP_STAT** (0x35): Motion controller status
- **ENC_STATUS** (0x3B): Encoder status
- **GCONF** (0x00): Configuration
- **CHOPCONF** (0x6C): Chopper configuration
- **IHOLD_IRUN** (0x10): Current settings

### Error Detection
The debug function detects:
- Communication failures
- Wiring issues
- Short circuits (to ground/supply)
- Open load conditions
- Overtemperature conditions
- Encoder deviations
- Configuration problems

## Library Details

### TMC5160 Library
- Based on library by Tom Magnier
- Supports SPI and UART interfaces
- Compatible with Teensy 4.1
- Uses C++11 features

### ArxTypeTraits Compatibility
Created `ArxTypeTraits.h` as a compatibility header for `Bitfield.h` since the original library wasn't available. Uses standard C++11 `<type_traits>`.

## Development Notes

### Compilation Status
✅ Successfully compiles with PlatformIO for Teensy 4.1
✅ All register addresses verified against datasheet
✅ Memory usage: ~22KB Flash, ~8KB RAM

### Git Repository
- Repository: https://github.com/surfseppel/TMC5160Datasheet.git
- Branch: main
- Clean structure with only essential files

## Troubleshooting

### Communication Issues
- Check SPI/UART wiring
- Verify power (VCC_IO, VS, GND)
- Check mode pins (SPI_MODE, SD_MODE)
- Ensure CS pin is correct

### Driver Errors
- Review DRV_STATUS register output
- Check motor wiring (phases A, B)
- Verify current settings
- Check for shorts or open circuits

### Compilation Issues
- Ensure PlatformIO is installed
- Check `platformio.ini` configuration
- Verify library files are in `lib/TMC5160/`

## Next Steps / Future Enhancements
- Add interactive menu for selecting different debug modes
- Add motor movement test functions
- Add encoder calibration routine
- Add current tuning wizard
- Add data logging to SD card

## Contact / References
- TMC5160 Datasheet: TMC5160A_datasheet_rev1.18.pdf
- Original Library: Based on tommag/TMC5160 Arduino library
- Platform: Teensy 4.1
- Framework: Arduino (via PlatformIO)

---
*Last updated: Based on conversation history*
*Project created for comprehensive TMC5160 debugging and status checking*
