/* TMC5160 Debug and Status Check Example for Teensy 4.1

This code provides comprehensive debugging and status checking for the TMC5160 stepper driver.
It checks wiring, communication, and all critical status registers.

Hardware setup for SPI mode (Teensy 4.1):
  MOSI (Teensy 4.1: 11)  <=> SDI
  MISO (Teensy 4.1: 12)  <=> SDO
  SCK (Teensy 4.1: 13)   <=> SCK
  CS_PIN                 <=> CSN (default: pin 10)
  DRV_ENN_PIN            <=> DRV_ENN (optional, default: pin 9, tie to GND if not used)
  GND                    <=> GND
  3.3V                   <=> VCC_IO (Teensy 4.1 is 3.3V)

Alternative SPI buses on Teensy 4.1:
  - SPI:  pins 11, 12, 13 (default)
  - SPI1: pins 26, 1, 27
  - SPI2: pins 43, 45, 44

The TMC5160 VS pin must also be powered (motor power supply).
Tie CLK16 to GND to use the TMC5160 internal clock.
Tie SPI_MODE to VCC_IO, SD_MODE to GND for SPI mode.

Hardware setup for UART mode (Teensy 4.1):
  Serial1: TX1 (pin 1), RX1 (pin 0)
  Serial2: TX2 (pin 8), RX2 (pin 7)
  Serial3: TX3 (pin 14), RX3 (pin 15)
  See TMC5160_UART example for wiring details.

Copyright (c) 2024
Based on TMC5160 library by Tom Magnier
*/

#include <Arduino.h>
#include <TMC5160.h>

// ===== CONFIGURATION =====
// Uncomment ONE of the following based on your interface:
#define USE_SPI
// #define USE_UART

#ifdef USE_SPI
  // Teensy 4.1 SPI pin assignments
  const uint8_t SPI_CS = 10;       // CS pin (change as needed)
  const uint8_t SPI_DRV_ENN = 9;   // DRV_ENN pin (optional, change as needed)
  
  // SPI settings optimized for Teensy 4.1 (can go up to 4MHz with TMC5160)
  // Teensy 4.1 can handle much higher speeds, but TMC5160 max is 4MHz
  SPISettings tmcSpiSettings(4000000, MSBFIRST, SPI_MODE3);
  
  // Use default SPI bus (pins 11, 12, 13)
  // For SPI1: use SPI1 instead of SPI
  // For SPI2: use SPI2 instead of SPI
  TMC5160_SPI motor = TMC5160_SPI(SPI_CS, TMC5160::DEFAULT_F_CLK, tmcSpiSettings, SPI);
#endif

#ifdef USE_UART
  // Teensy 4.1 UART configuration
  const uint8_t UART_TX_EN_PIN = 5;   // Differential transceiver TX enable pin
  const uint32_t UART_BAUDRATE = 500000; // Can go up to 750kbps with TMC5160
  // Use Serial1, Serial2, or Serial3 depending on your wiring
  TMC5160_UART_Transceiver motor = TMC5160_UART_Transceiver(UART_TX_EN_PIN, Serial1, 0, UART_BAUDRATE);
#endif

// ===== DEBUG FUNCTION =====
void debugTMC5160(TMC5160 &motor) {
  Serial.println("\n========================================");
  Serial.println("TMC5160 Debug and Status Report");
  Serial.println("========================================\n");

  // 1. Communication Test
  Serial.println("1. COMMUNICATION TEST");
  Serial.println("   --------------------");
  
  // Try to read a register that should always be readable
  uint32_t testRead = motor.readRegister(TMC5160_Reg::IO_INPUT_OUTPUT);
  bool commOK = motor.isLastReadSuccessful();
  
  if (!commOK) {
    Serial.println("   [ERROR] Communication FAILED!");
    Serial.println("   Check wiring:");
    Serial.println("   - SPI: MOSI, MISO, SCK, CS connections");
    Serial.println("   - UART: TX, RX, TX_EN connections");
    Serial.println("   - Power: VCC_IO, VS, GND");
    Serial.println("   - Mode pins: SPI_MODE, SD_MODE settings");
    return;
  }
  Serial.println("   [OK] Communication successful");
  Serial.print("   Test register read: 0x");
  Serial.println(testRead, HEX);
  Serial.println();

  // 2. IC Version Check
  Serial.println("2. IC VERSION CHECK");
  Serial.println("   --------------------");
  TMC5160_Reg::IOIN_Register ioin = {0};
  ioin.value = motor.readRegister(TMC5160_Reg::IO_INPUT_OUTPUT);
  
  uint8_t version = ioin.version;
  Serial.print("   IC Version: 0x");
  Serial.print(version, HEX);
  Serial.print(" (Expected: 0x");
  Serial.print(TMC5160::IC_VERSION, HEX);
  Serial.println(")");
  
  if (version == TMC5160::IC_VERSION) {
    Serial.println("   [OK] IC version matches");
  } else if (version == 0x00 || version == 0xFF) {
    Serial.println("   [ERROR] Invalid version - check wiring or power");
  } else {
    Serial.println("   [WARNING] IC version mismatch - may be different chip");
  }
  Serial.println();

  // 3. Global Status (GSTAT)
  Serial.println("3. GLOBAL STATUS (GSTAT)");
  Serial.println("   --------------------");
  TMC5160_Reg::GSTAT_Register gstat = {0};
  gstat.value = motor.readRegister(TMC5160_Reg::GSTAT);
  
  Serial.print("   Reset flag: ");
  Serial.println(gstat.reset ? "YES (IC was reset)" : "NO");
  
  Serial.print("   Driver error: ");
  Serial.println(gstat.drv_err ? "YES" : "NO");
  
  Serial.print("   Charge pump undervoltage: ");
  Serial.println(gstat.uv_cp ? "YES [ERROR]" : "NO [OK]");
  
  if (gstat.reset || gstat.drv_err || gstat.uv_cp) {
    Serial.println("   [WARNING] Status flags set - clearing...");
    gstat.reset = true;
    gstat.uv_cp = true;
    motor.writeRegister(TMC5160_Reg::GSTAT, gstat.value);
  }
  Serial.println();

  // 4. Input Pin Status (IOIN) - Wiring Check
  Serial.println("4. INPUT PIN STATUS (Wiring Check)");
  Serial.println("   --------------------");
  // Re-read IOIN to get current pin states
  ioin.value = motor.readRegister(TMC5160_Reg::IO_INPUT_OUTPUT);
  
  Serial.print("   REFL_STEP: ");
  Serial.println(ioin.refl_step ? "HIGH" : "LOW");
  
  Serial.print("   REFR_DIR: ");
  Serial.println(ioin.refr_dir ? "HIGH" : "LOW");
  
  Serial.print("   ENCB_DCEN_CFG4: ");
  Serial.println(ioin.encb_dcen_cfg4 ? "HIGH" : "LOW");
  
  Serial.print("   ENCA_DCIN_CFG5: ");
  Serial.println(ioin.enca_dcin_cfg5 ? "HIGH" : "LOW");
  
  Serial.print("   DRV_ENN: ");
  Serial.println(ioin.drv_enn ? "HIGH (Driver DISABLED)" : "LOW (Driver ENABLED)");
  
  Serial.print("   ENC_N_DCO_CFG6: ");
  Serial.println(ioin.enc_n_dco_cfg6 ? "HIGH" : "LOW");
  
  Serial.print("   SD_MODE: ");
  Serial.println(ioin.sd_mode ? "HIGH (External step/dir)" : "LOW (Internal step/dir)");
  
  Serial.print("   SWCOMP_IN: ");
  Serial.println(ioin.swcomp_in ? "HIGH" : "LOW");
  Serial.println();

  // 5. Driver Status (DRV_STATUS) - Critical Diagnostics
  Serial.println("5. DRIVER STATUS (DRV_STATUS)");
  Serial.println("   --------------------");
  TMC5160_Reg::DRV_STATUS_Register drvStatus = {0};
  drvStatus.value = motor.readRegister(TMC5160_Reg::DRV_STATUS);
  
  // Get driver status using library function
  TMC5160::DriverStatus status = motor.getDriverStatus();
  Serial.print("   Status: ");
  Serial.println(TMC5160::getDriverStatusDescription(status));
  
  // Detailed status bits
  Serial.print("   Standstill: ");
  Serial.println(drvStatus.stst ? "YES" : "NO");
  
  Serial.print("   Open load phase A: ");
  Serial.println(drvStatus.ola ? "YES [WARNING]" : "NO [OK]");
  
  Serial.print("   Open load phase B: ");
  Serial.println(drvStatus.olb ? "YES [WARNING]" : "NO [OK]");
  
  Serial.print("   Short to ground phase A: ");
  Serial.println(drvStatus.s2ga ? "YES [ERROR]" : "NO [OK]");
  
  Serial.print("   Short to ground phase B: ");
  Serial.println(drvStatus.s2gb ? "YES [ERROR]" : "NO [OK]");
  
  Serial.print("   Short to supply phase A: ");
  Serial.println(drvStatus.s2vsa ? "YES [ERROR]" : "NO [OK]");
  
  Serial.print("   Short to supply phase B: ");
  Serial.println(drvStatus.s2vsb ? "YES [ERROR]" : "NO [OK]");
  
  Serial.print("   Overtemperature: ");
  Serial.println(drvStatus.ot ? "YES [ERROR]" : "NO [OK]");
  
  Serial.print("   Overtemperature pre-warning: ");
  Serial.println(drvStatus.otpw ? "YES [WARNING]" : "NO [OK]");
  
  Serial.print("   StallGuard active: ");
  Serial.println(drvStatus.stallguard ? "YES" : "NO");
  
  Serial.print("   Full step active: ");
  Serial.println(drvStatus.fsactive ? "YES" : "NO");
  
  Serial.print("   StealthChop active: ");
  Serial.println(drvStatus.stealth ? "YES" : "NO");
  
  Serial.print("   Actual current (CS_ACTUAL): ");
  Serial.print(drvStatus.cs_actual);
  Serial.print("/31 (");
  Serial.print((drvStatus.cs_actual * 100) / 31);
  Serial.println("%)");
  
  Serial.print("   StallGuard result: ");
  Serial.println(drvStatus.sg_result);
  Serial.println();

  // 6. Ramp Status
  Serial.println("6. RAMP STATUS");
  Serial.println("   --------------------");
  TMC5160_Reg::RAMP_STAT_Register rampStat = {0};
  rampStat.value = motor.readRegister(TMC5160_Reg::RAMP_STAT);
  
  Serial.print("   Position reached: ");
  Serial.println(rampStat.position_reached ? "YES" : "NO");
  
  Serial.print("   Velocity reached: ");
  Serial.println(rampStat.velocity_reached ? "YES" : "NO");
  
  Serial.print("   Velocity zero: ");
  Serial.println(rampStat.vzero ? "YES" : "NO");
  
  Serial.print("   Target position reached: ");
  Serial.println(rampStat.event_pos_reached ? "YES" : "NO");
  
  Serial.print("   Stop left switch: ");
  Serial.println(rampStat.status_stop_l ? "ACTIVE" : "INACTIVE");
  
  Serial.print("   Stop right switch: ");
  Serial.println(rampStat.status_stop_r ? "ACTIVE" : "INACTIVE");
  
  Serial.print("   StallGuard stop: ");
  Serial.println(rampStat.event_stop_sg ? "YES" : "NO");
  Serial.println();

  // 7. Position and Motion Status
  Serial.println("7. POSITION AND MOTION");
  Serial.println("   --------------------");
  float currentPos = motor.getCurrentPosition();
  float targetPos = motor.getTargetPosition();
  float currentSpeed = motor.getCurrentSpeed();
  
  Serial.print("   Current position: ");
  if (isnan(currentPos)) {
    Serial.println("N/A (read failed)");
  } else {
    Serial.print(currentPos);
    Serial.println(" steps");
  }
  
  Serial.print("   Target position: ");
  if (isnan(targetPos)) {
    Serial.println("N/A (read failed)");
  } else {
    Serial.print(targetPos);
    Serial.println(" steps");
  }
  
  Serial.print("   Current speed: ");
  if (isnan(currentSpeed)) {
    Serial.println("N/A (read failed)");
  } else {
    Serial.print(currentSpeed);
    Serial.println(" steps/s");
  }
  
  Serial.print("   Target reached: ");
  Serial.println(motor.isTargetPositionReached() ? "YES" : "NO");
  Serial.println();

  // 8. Encoder Status (if applicable)
  Serial.println("8. ENCODER STATUS");
  Serial.println("   --------------------");
  TMC5160_Reg::ENC_STATUS_Register encStatus = {0};
  encStatus.value = motor.readRegister(TMC5160_Reg::ENC_STATUS);
  
  Serial.print("   N event detected: ");
  Serial.println(encStatus.n_event ? "YES" : "NO");
  
  Serial.print("   Deviation warning: ");
  Serial.println(encStatus.deviation_warn ? "YES [WARNING]" : "NO [OK]");
  
  if (encStatus.deviation_warn) {
    Serial.println("   [WARNING] Encoder position deviates from internal position!");
  }
  
  float encPos = motor.getEncoderPosition();
  Serial.print("   Encoder position: ");
  if (isnan(encPos)) {
    Serial.println("N/A (read failed or encoder not configured)");
  } else {
    Serial.print(encPos);
    Serial.println(" steps");
  }
  Serial.println();

  // 9. Configuration Registers Summary
  Serial.println("9. CONFIGURATION SUMMARY");
  Serial.println("   --------------------");
  
  TMC5160_Reg::GCONF_Register gconf = {0};
  gconf.value = motor.readRegister(TMC5160_Reg::GCONF);
  Serial.print("   PWM mode enabled: ");
  Serial.println(gconf.en_pwm_mode ? "YES" : "NO");
  
  Serial.print("   Motor direction: ");
  Serial.println(gconf.shaft ? "INVERSE" : "NORMAL");
  
  TMC5160_Reg::CHOPCONF_Register chopconf = {0};
  chopconf.value = motor.readRegister(TMC5160_Reg::CHOPCONF);
  Serial.print("   Driver enabled (TOFF > 0): ");
  Serial.println(chopconf.toff > 0 ? "YES" : "NO");
  
  Serial.print("   Microstep resolution: 1/");
  Serial.println(1 << (8 - chopconf.mres));
  
  TMC5160_Reg::IHOLD_IRUN_Register iholdrun = {0};
  iholdrun.value = motor.readRegister(TMC5160_Reg::IHOLD_IRUN);
  Serial.print("   Run current: ");
  Serial.print(iholdrun.irun);
  Serial.print("/31 (");
  Serial.print((iholdrun.irun * 100) / 31);
  Serial.println("%)");
  
  Serial.print("   Hold current: ");
  Serial.print(iholdrun.ihold);
  Serial.print("/31 (");
  Serial.print((iholdrun.ihold * 100) / 31);
  Serial.println("%)");
  Serial.println();

  // 10. Summary and Recommendations
  Serial.println("10. SUMMARY");
  Serial.println("    --------------------");
  
  bool hasErrors = false;
  bool hasWarnings = false;
  
  if (status != TMC5160::OK && status != TMC5160::OTPW) {
    hasErrors = true;
  }
  if (status == TMC5160::OTPW) {
    hasWarnings = true;
  }
  if (drvStatus.ola || drvStatus.olb) {
    hasWarnings = true;
  }
  if (encStatus.deviation_warn) {
    hasWarnings = true;
  }
  
  if (hasErrors) {
    Serial.println("    [ERROR] Critical issues detected!");
    Serial.println("    - Check motor wiring (phases A, B)");
    Serial.println("    - Check power supply (VS, VCC_IO)");
    Serial.println("    - Check for shorts or open circuits");
    Serial.println("    - Verify motor current settings");
  } else if (hasWarnings) {
    Serial.println("    [WARNING] Non-critical issues detected");
    Serial.println("    - Review warnings above");
  } else {
    Serial.println("    [OK] No critical issues detected");
    Serial.println("    - Controller appears to be functioning normally");
  }
  
  Serial.println("\n========================================\n");
}

void setup()
{
  // USB/debug serial coms (Teensy 4.1 native USB - always available)
  Serial.begin(115200);
  // Teensy 4.1 doesn't need to wait for Serial - it's always available
  delay(100); // Small delay for serial to initialize
  
  Serial.println("\nTMC5160 Debug Tool for Teensy 4.1");
  Serial.println("==================================");
  Serial.println("This tool will check wiring and controller status.");
  Serial.println("Starting in 2 seconds...\n");
  
  delay(2000);

#ifdef USE_SPI
  Serial.println("Using SPI interface");
  Serial.print("  CS pin: ");
  Serial.println(SPI_CS);
  Serial.print("  DRV_ENN pin: ");
  Serial.println(SPI_DRV_ENN);
  
  pinMode(SPI_DRV_ENN, OUTPUT);
  digitalWrite(SPI_DRV_ENN, LOW); // Active low - enable driver
  
  SPI.begin();
  
  // Initialize with default parameters (we're just debugging, not running the motor)
  TMC5160::PowerStageParameters powerStageParams;
  TMC5160::MotorParameters motorParams;
  motorParams.globalScaler = 98;  // Adjust based on your sense resistors
  motorParams.irun = 16;  // Lower current for safety during debugging
  motorParams.ihold = 8;
  
  Serial.println("  Initializing TMC5160...");
  motor.begin(powerStageParams, motorParams, TMC5160::NORMAL_MOTOR_DIRECTION);
  Serial.println("  [OK] Initialization complete");
#endif

#ifdef USE_UART
  Serial.println("Using UART interface");
  Serial.print("  TX_EN pin: ");
  Serial.println(UART_TX_EN_PIN);
  Serial.print("  Baud rate: ");
  Serial.println(UART_BAUDRATE);
  
  Serial1.begin(UART_BAUDRATE);
  Serial1.setTimeout(5);
  
  // Initialize with default parameters
  TMC5160::PowerStageParameters powerStageParams;
  TMC5160::MotorParameters motorParams;
  motorParams.globalScaler = 98;  // Adjust based on your sense resistors
  motorParams.irun = 16;  // Lower current for safety during debugging
  motorParams.ihold = 8;
  
  Serial.println("  Initializing TMC5160...");
  motor.begin(powerStageParams, motorParams, TMC5160::NORMAL_MOTOR_DIRECTION);
  Serial.println("  [OK] Initialization complete");
#endif

  Serial.println("\nInitialization complete. Running debug check...\n");
  delay(500);
}

void loop()
{
  // Run debug check
  debugTMC5160(motor);
  
  Serial.println("Debug check complete. Will repeat in 10 seconds...");
  Serial.println("(Press reset to run again immediately)\n");
  
  delay(10000); // Wait 10 seconds before next check
}
