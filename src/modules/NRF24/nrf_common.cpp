#include "nrf_common.h"
#include "../../core/bus_HAL.h"
#include "../../core/mykeyboard.h"
#if defined(ARDUINO_M5STICK_S3)
#include <M5Unified.h>
#endif

RF24 NRFradio(bruceConfigPins.NRF24_bus.io0, bruceConfigPins.NRF24_bus.cs);
HardwareSerial NRFSerial = HardwareSerial(2); // Uses UART2 for External NRF's
SPIClass *NRFSPI;

#ifdef BRUCE_EVOLUTION
// Power-stability profile. BruceEvolution only: the stock environment keeps its
// original full-power, full-speed NRF24 behaviour.

bool nrf24LowSagMode() { return bruceConfig.nrf24PowerProfile == 1; }

rf24_pa_dbm_e nrf24PowerLevel() {
    // PA_MAX is ~+20 dBm through the PA+LNA amp and the biggest current spike.
    // PA_LOW is roughly +5 dBm: still usable at short range, a fraction of the
    // pulse current, which is exactly the trade a capacitor-less module needs.
    return nrf24LowSagMode() ? RF24_PA_LOW : RF24_PA_MAX;
}

rf24_datarate_e nrf24DataRate() {
    // 250 kbps keeps the PA on for longer per bit but needs far less peak
    // current per unit time than 2 Mbps bursts, which is what browns out a
    // capacitor-less module. MouseJack needs 2 Mbps to talk to its targets, so
    // that path keeps its own rate.
    return nrf24LowSagMode() ? RF24_250KBPS : RF24_2MBPS;
}

uint16_t nrf24HopDwellMs() {
    // Default hopping is as fast as the loop allows. In low-sag mode the radio
    // spreads its bursts out so the 3V3 rail can recover in between.
    return nrf24LowSagMode() ? 6 : 1;
}

void nrf24BeginCarrier(uint8_t channel) {
    NRFradio.startConstCarrier(nrf24PowerLevel(), channel);
    // Give the supply a moment to settle before the first hop, otherwise the
    // very first burst is the one that trips the brownout detector.
    if (nrf24LowSagMode()) delay(8);
}

bool nrf24RecoverAfterBrownout() {
    // A reset during TX leaves the radio unconfigured. Re-running the full init
    // is the only reliable way back; the caller aborts if even that fails.
    NRFradio.stopConstCarrier();
    delay(30);
    return nrf_start(nrf_setMode());
}
#endif

void nrf_info() {
    tft.fillScreen(bruceConfig.bgColor);
    tft.setTextSize(FM);
    tft.setTextColor(TFT_RED, bruceConfig.bgColor);
    tft.drawCentreString("_Disclaimer_", tftWidth / 2, 10, 1);
    tft.setTextColor(TFT_WHITE, bruceConfig.bgColor);
    tft.setTextSize(FP);
    tft.setCursor(15, 33);
    padprintln("These functions were made to be used in a controlled environment for STUDY only.");
    padprintln("");
    padprintln("DO NOT use these functions to harm people or companies, you can go to jail!");
    tft.setTextColor(bruceConfig.priColor, bruceConfig.bgColor);
    padprintln("");
    padprintln(
        "This device is VERY sensible to noise, so long wires or passing near VCC line can make "
        "things go wrong."
    );
    delay(1000);
    // Any key dismisses this notice; Esc must work too, otherwise the notice reads as a
    // frozen screen to anyone who only tries the back button.
    while (!check(AnyKeyPress) && !check(EscPress)) { vTaskDelay(pdMS_TO_TICKS(1)); }
    check(AnyKeyPress); // consume, so the menu underneath does not eat the same press
    check(EscPress);
}

#ifdef BRUCE_EVOLUTION
static void nrfDeselectSiblingCs() {
    const gpio_num_t siblingCs[] = {
        bruceConfigPins.SDCARD_bus.cs,
        bruceConfigPins.CC1101_bus.cs,
        bruceConfigPins.PN532_bus.cs,
#if !defined(LITE_VERSION)
        bruceConfigPins.W5500_bus.cs,
        bruceConfigPins.LoRa_bus.cs,
#endif
    };
    for (gpio_num_t cs : siblingCs) {
        // Skip the UART pins: PN532 CS defaults to G43 on this board, which is
        // also UART TX (Serial1). Driving it as an output permanently detaches
        // the UART and silently kills GPS/BadUSB for the rest of the boot.
        if (cs == GPIO_NUM_NC || cs == bruceConfigPins.NRF24_bus.cs || cs == bruceConfigPins.NRF24_bus.io0 ||
            cs == bruceConfigPins.uart_bus.rx || cs == bruceConfigPins.uart_bus.tx) {
            continue;
        }
        pinMode(cs, OUTPUT);
        digitalWrite(cs, HIGH);
    }
}
#endif

bool nrf_start(NRF24_MODE mode) {
    bool result = false;
    if (mode == NRF_MODE_DISABLED) return false;

    if (CHECK_NRF_UART(mode)) {
        if (USBserial.getSerialOutput() == &Serial1) {
            displayError("(E) UART already in use", true);
            result = false;
        }
        NRFSerial.begin(115200, SERIAL_8N1, bruceConfigPins.uart_bus.rx, bruceConfigPins.uart_bus.tx);
        Serial.println("NRF24 on Serial Started");
        result = true;
    };

    if (!CHECK_NRF_SPI(mode)) return result;

    // Always re-assert CE LOW and CS HIGH before begin() — these pins
    // may have been left in an indeterminate state by the previous session,
    // especially after stopConstCarrier() which can leave CE HIGH internally.
    pinMode(bruceConfigPins.NRF24_bus.cs, OUTPUT);
    digitalWrite(bruceConfigPins.NRF24_bus.cs, HIGH);
    pinMode(bruceConfigPins.NRF24_bus.io0, OUTPUT);
    digitalWrite(bruceConfigPins.NRF24_bus.io0, LOW);
#ifdef BRUCE_EVOLUTION
    // Deselect every sibling SPI CS on the shared Hat2-Bus so floating or unconfigured
    // modules cannot pull MISO or contend during NRF24 register probing.
    nrfDeselectSiblingCs();
    delay(15); // Wider settle for jumper-wired / no-capacitor NRF24+PA+LNA modules
#else
    delay(5); // Let pins settle before SPI traffic
#endif

    NRFSPI =
        acquireSPIBus(bruceConfigPins.NRF24_bus.sck, bruceConfigPins.NRF24_bus.miso, bruceConfigPins.NRF24_bus.mosi);
    if (!NRFSPI) {
        Serial.println("No hardware SPI bus available for NRF24, falling back to default SPI");
        NRFSPI = &SPI;
    }
#ifdef BRUCE_EVOLUTION
    // If no SD card is mounted, force a full end()+begin() reset on sdcardSPI so
    // SPIClass::begin() actually re-attaches SCK/MISO/MOSI (without end(), if _spi
    // is already non-null SPIClass::begin returns immediately and leaves stale muxes).
    if (NRFSPI == &sdcardSPI && !sdcardMounted) {
        NRFSPI->end();
        delay(2);
        NRFSPI->begin(
            (int8_t)bruceConfigPins.NRF24_bus.sck,
            (int8_t)bruceConfigPins.NRF24_bus.miso,
            (int8_t)bruceConfigPins.NRF24_bus.mosi,
            -1
        );
    }
    delay(10);

    for (int attempt = 0; attempt < 3; ++attempt) {
        if (attempt > 0) {
            digitalWrite(bruceConfigPins.NRF24_bus.io0, LOW);
            digitalWrite(bruceConfigPins.NRF24_bus.cs, HIGH);
            delay(25);
        }
        if (NRFradio.begin(
                NRFSPI,
                rf24_gpio_pin_t(bruceConfigPins.NRF24_bus.io0),
                rf24_gpio_pin_t(bruceConfigPins.NRF24_bus.cs)
            )) {
            if (nrf24LowSagMode()) NRFradio.setPALevel(RF24_PA_LOW);
            result = true;
            break;
        }
    }
    return result;
#else
    delay(10);

    if (NRFradio.begin(
            NRFSPI,
            rf24_gpio_pin_t(bruceConfigPins.NRF24_bus.io0),
            rf24_gpio_pin_t(bruceConfigPins.NRF24_bus.cs)
        )) {
        result = true;
    } else {
        return false;
    }
    return result;
#endif
}

#ifdef BRUCE_EVOLUTION
static void nrfProbeRawSpi(SerialDevice *out, SPIClass *spi, gpio_num_t cs, uint32_t hz) {
    auto readReg = [&](uint8_t reg, uint8_t &statusOut) -> uint8_t {
        spi->beginTransaction(SPISettings(hz, MSBFIRST, SPI_MODE0));
        digitalWrite(cs, LOW);
        delayMicroseconds(5);
        statusOut = spi->transfer(reg & 0x1F);
        uint8_t val = spi->transfer(0xFF);
        digitalWrite(cs, HIGH);
        spi->endTransaction();
        delayMicroseconds(5);
        return val;
    };
    uint8_t stCfg = 0, stAa = 0, stAw = 0, stRf = 0;
    uint8_t cfg = readReg(0x00, stCfg);
    uint8_t enAa = readReg(0x01, stAa);
    uint8_t setupAw = readReg(0x03, stAw);
    uint8_t rfSetup = readReg(0x06, stRf);
    out->printf(
        "  raw@%ukHz STATUS=0x%02X CONFIG=0x%02X EN_AA=0x%02X SETUP_AW=0x%02X RF_SETUP=0x%02X\r\n",
        (unsigned)(hz / 1000), stCfg, cfg, enAa, setupAw, rfSetup
    );
}

static void nrfProbeBitBang(
    SerialDevice *out, gpio_num_t sck, gpio_num_t miso, gpio_num_t mosi, gpio_num_t cs, gpio_num_t ce
) {
    // Loopback first: drive MOSI and read it back on MISO with the module
    // deselected. A jumper between MOSI and MISO (or a module that shorts them)
    // proves the header pins actually reach the breadboard. No loopback is the
    // normal result on a healthy module, so it is reported, not required.
    pinMode(mosi, OUTPUT);
    pinMode(miso, INPUT);
    pinMode(cs, OUTPUT);
    digitalWrite(cs, HIGH); // nothing on the bus may drive MISO
    int loopHi = 0, loopLo = 0;
    for (int i = 0; i < 8; i++) {
        digitalWrite(mosi, HIGH);
        delayMicroseconds(50);
        loopHi += digitalRead(miso) ? 1 : 0;
        digitalWrite(mosi, LOW);
        delayMicroseconds(50);
        loopLo += digitalRead(miso) ? 1 : 0;
    }

    pinMode(miso, INPUT);
    delayMicroseconds(20);
    int rawIn = digitalRead(miso);
    // A pull-up on a 10-20 cm jumper needs far more than 20 us to charge the
    // line capacitance. Too short a settle reports a dead short on a perfectly
    // healthy bus, which is exactly the wrong diagnosis to hand a user.
    pinMode(miso, INPUT_PULLUP);
    delay(3);
    int puIn = digitalRead(miso);
    // Decisive test: with an internal pull-down the line must read 0 if nothing
    // drives it. pull-up=1 AND pull-down=0 means the MISO pin is floating, i.e.
    // the module is not driving the bus at all (no power, no GND, or CS never
    // reaches it). A real chip holds MISO at a defined level once CS is low.
    pinMode(miso, INPUT_PULLDOWN);
    delay(3);
    int pdIn = digitalRead(miso);
    pinMode(miso, INPUT);

    pinMode(sck, OUTPUT);
    pinMode(mosi, OUTPUT);
    pinMode(cs, OUTPUT);
    pinMode(ce, OUTPUT);
    digitalWrite(sck, LOW);
    digitalWrite(mosi, LOW);
    digitalWrite(cs, HIGH);
    digitalWrite(ce, LOW);
    delayMicroseconds(20);

    auto xferByte = [&](uint8_t tx) -> uint8_t {
        uint8_t rx = 0;
        for (int b = 7; b >= 0; --b) {
            digitalWrite(mosi, (tx >> b) & 1);
            delayMicroseconds(2);
            digitalWrite(sck, HIGH);
            delayMicroseconds(2);
            rx = (uint8_t)((rx << 1) | (digitalRead(miso) ? 1 : 0));
            digitalWrite(sck, LOW);
            delayMicroseconds(2);
        }
        return rx;
    };
    auto bbReg = [&](uint8_t cmd, uint8_t val, uint8_t &stOut) -> uint8_t {
        digitalWrite(cs, LOW);
        delayMicroseconds(5);
        stOut = xferByte(cmd);
        uint8_t r = xferByte(val);
        digitalWrite(cs, HIGH);
        delayMicroseconds(5);
        return r;
    };

    uint8_t stCfg = 0, stAw = 0, stWr = 0, stCfg2 = 0;
    uint8_t cfg = bbReg(0x00, 0xFF, stCfg);
    uint8_t aw = bbReg(0x03, 0xFF, stAw);
    // Non-destructive write test of NRF_CONFIG = 0x0C (EN_CRC | CRCO) then restore
    bbReg(0x20 | 0x00, 0x0C, stWr);
    uint8_t cfg2 = bbReg(0x00, 0xFF, stCfg2);
    bbReg(0x20 | 0x00, cfg, stWr);
    // Leave the module deselected and in standby after the probe.
    digitalWrite(cs, HIGH);
    digitalWrite(ce, LOW);
    delayMicroseconds(5);

    out->printf(
        "  bitbang: misoIn=%d misoPullup=%d misoPulldn=%d | ST=0x%02X CFG=0x%02X AW=0x%02X -> wr0C/rd=0x%02X "
        "(ST=0x%02X)\r\n",
        rawIn, puIn, pdIn, stCfg, cfg, aw, cfg2, stCfg2
    );
    out->printf(
        "  loopback MOSI->MISO: high=%d/8 low=%d/8 %s\r\n",
        loopHi,
        loopLo,
        (loopHi == 8 && loopLo == 0) ? "(MOSI/MISO shorted or jumpered)" : "(open, expected)"
    );
    if (puIn == 0) {
        out->println("  HINT: MISO(G4) held LOW even with pull-up (check 3V3/GND power, 2x4 pin order, or "
                     "unpowered 5V adapter)");
    } else if (pdIn == 1) {
        out->println("  HINT: MISO(G4) held HIGH even with pull-down (a 5V level shifter or shorted line)");
    } else if (cfg == 0x00 && cfg2 == 0x00) {
        out->println("  HINT: MISO floats (pull-up=1, pull-down=0) and every register reads 0x00.");
        out->println("        The module is not driving the bus. Check in this order:");
        out->println("        1) 3.3 V between module VCC and GND while the module is plugged in");
        out->println("        2) GND continuity module->board (not just the same rail name)");
        out->println("        3) the MISO jumper: module MISO must reach G4 with no break");
        out->println("        4) 2x4 header position: a one-pin shift powers the wrong pin");
        out->println("        5) module alone: 3V3->VCC/GND->GND, no other wires, rerun diag");
    }
    // puIn=1 / pdIn=0 alone is not proof: an absent module and a healthy idle
    // nRF24 both leave MISO high-Z. The register reads above are the tiebreaker.
    out->printf(
        "  pin drive: CS(G%d)=HIGH CE(G%d)=LOW (module deselected, standby)\r\n", (int)cs, (int)ce
    );
}

void nrfDiagPrint(SerialDevice *out) {
    if (!out) return;
    out->printf(
        "NRF24 pins: SCK=%d MISO=%d MOSI=%d CS=%d CE=%d\r\n",
        (int)bruceConfigPins.NRF24_bus.sck,
        (int)bruceConfigPins.NRF24_bus.miso,
        (int)bruceConfigPins.NRF24_bus.mosi,
        (int)bruceConfigPins.NRF24_bus.cs,
        (int)bruceConfigPins.NRF24_bus.io0
    );
    out->println("  wire: VCC->3V3 (Hat2 pin 13)  GND->GND");
    out->printf(
        "        CE->G%d  CSN->G%d  SCK->G%d  MOSI->G%d  MISO->G%d  IRQ->unused\r\n",
        (int)bruceConfigPins.NRF24_bus.io0,
        (int)bruceConfigPins.NRF24_bus.cs,
        (int)bruceConfigPins.NRF24_bus.sck,
        (int)bruceConfigPins.NRF24_bus.mosi,
        (int)bruceConfigPins.NRF24_bus.miso
    );
#if defined(ARDUINO_M5STICK_S3)
    // Report the HAT2 rail but never switch it: nRF24 VCC belongs on pin 13
    // (3V3). EXT_5V (pin 3) is a 5 V rail and destroys a 3.3 V-only module.
    {
        lockSysI2CBus();
        bool extOn = M5.Power.getExtOutput();
        unlockSysI2CBus();
        out->printf("HAT2 EXT_5V: %s (nRF24 must be powered from 3V3 pin 13)\r\n", extOn ? "ON" : "OFF");
        if (extOn) out->println("  WARNING: EXT_5V is on; do not connect it to the module VCC");
    }
#endif
    out->printf(
        "Sibling CS: SD=%d CC1101=%d PN532=%d W5500=%d LoRa=%d sdcardMounted=%s\r\n",
        (int)bruceConfigPins.SDCARD_bus.cs,
        (int)bruceConfigPins.CC1101_bus.cs,
        (int)bruceConfigPins.PN532_bus.cs,
#if !defined(LITE_VERSION)
        (int)bruceConfigPins.W5500_bus.cs,
        (int)bruceConfigPins.LoRa_bus.cs,
#else
        -1,
        -1,
#endif
        sdcardMounted ? "yes" : "no"
    );
    // digitalRead() on a pin that was never given a mode returns 0 and logs
    // "pin not attached", so the old misoLevel=0 was not evidence of anything.
    pinMode(bruceConfigPins.NRF24_bus.miso, INPUT_PULLUP);
    delay(3);
    out->printf("MISO idle level (pull-up): %d\r\n", digitalRead(bruceConfigPins.NRF24_bus.miso));
    out->printf(
        "Profile: %s | RF24_SPI_SPEED=%lu\r\n",
        nrf24LowSagMode() ? "no-capacitor (PA_LOW)" : "capacitor (PA_MAX)",
        (unsigned long)RF24_SPI_SPEED
    );

    if (bruceConfigPins.NRF24_bus.checkConflict(GPIO_NUM_NC)) {
        out->println("NRF24 pins contain GPIO_NUM_NC");
        return;
    }

    nrfDeselectSiblingCs();
    pinMode(bruceConfigPins.NRF24_bus.cs, OUTPUT);
    digitalWrite(bruceConfigPins.NRF24_bus.cs, HIGH);
    pinMode(bruceConfigPins.NRF24_bus.io0, OUTPUT);
    digitalWrite(bruceConfigPins.NRF24_bus.io0, LOW);

    SPIClass *spi = acquireSPIBus(
        bruceConfigPins.NRF24_bus.sck, bruceConfigPins.NRF24_bus.miso, bruceConfigPins.NRF24_bus.mosi
    );
    if (!spi) spi = &SPI;
    if (spi == &sdcardSPI && !sdcardMounted) {
        spi->end();
        nrfProbeBitBang(
            out,
            bruceConfigPins.NRF24_bus.sck,
            bruceConfigPins.NRF24_bus.miso,
            bruceConfigPins.NRF24_bus.mosi,
            bruceConfigPins.NRF24_bus.cs,
            bruceConfigPins.NRF24_bus.io0
        );
        spi->begin(
            (int8_t)bruceConfigPins.NRF24_bus.sck,
            (int8_t)bruceConfigPins.NRF24_bus.miso,
            (int8_t)bruceConfigPins.NRF24_bus.mosi,
            -1
        );
    }
    out->printf("SPI bus: %s\r\n", spi == &sdcardSPI ? "sdcardSPI" : "AUX_SPI/SPI");

    nrfProbeRawSpi(out, spi, bruceConfigPins.NRF24_bus.cs, 2000000);
    nrfProbeRawSpi(out, spi, bruceConfigPins.NRF24_bus.cs, 500000);

    bool ok = nrf_start(NRF_MODE_SPI);
    bool chip = ok && NRFradio.isChipConnected();
    // isPVariant() compares two FEATURE reads. On a dead MISO both reads return
    // 0x00 and compare equal, so it reports "yes" for a module that is not even
    // answering. Only meaningful once the chip actually responds.
    out->printf(
        "nrf_start=%s isChipConnected=%s isPVariant=%s\r\n",
        ok ? "OK" : "FAIL",
        chip ? "yes" : "no",
        chip ? (NRFradio.isPVariant() ? "yes" : "no") : "n/a"
    );
    if (ok) NRFradio.powerDown();
}
#endif

NRF24_MODE nrf_setMode() {
    NRF24_MODE mode = NRF_MODE_DISABLED;
    bool nrfSPI = true;
    bool nrfUART = true;
    if (bruceConfigPins.NRF24_bus.checkConflict(GPIO_NUM_NC)) {
        displayError("NRF24 pins not configured", true);
        nrfSPI = false;
    }
    // Serial UART oly display errors on Serial Monitor
    if (bruceConfigPins.NRF24_bus.checkConflict(bruceConfigPins.uart_bus.rx) ||
        bruceConfigPins.NRF24_bus.checkConflict(bruceConfigPins.uart_bus.tx)) {
        Serial.println("NRF24 pins conflict with UART pins");
        nrfUART = false;
    }
    if (bruceConfigPins.uart_bus.checkConflict(GPIO_NUM_NC)) {
        Serial.println("UART pins not configured");
        nrfUART = false;
    }
    if (nrfSPI && nrfUART) {
        // FIX: having both valid SPI pins AND valid UART pins is not an error.
        // A UART-NRF can't be reliably auto-detected from pin config, so when the
        // SPI pins are configured, default to SPI (the common case — e.g. the
        // M5Stick RF Pack S3 with an SPI nRF24). Previously this branch wrongly
        // raised "NRF24 pins undefined", blocking every SPI-only NRF24 device.
        mode = NRF_MODE_SPI;
    } else if (nrfSPI) {
        mode = NRF_MODE_SPI;
    } else if (nrfUART) {
        mode = NRF_MODE_UART;
    }
    return mode;
}
