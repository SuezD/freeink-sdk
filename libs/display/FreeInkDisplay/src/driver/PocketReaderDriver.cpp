#include <BoardConfig.h>

#if FREEINK_DEVICE_POCKETREADER
#include <SPI.h>
#include <driver/gpio.h>
#include <gdey/GxEPD2_420_GDEY042T81.h>

#include "PocketReaderDriver.h"

namespace freeink {
namespace {
class PocketReaderDriver final : public PanelDriver {
 public:
  const char* controllerName() const override { return "SSD1683"; }
  uint32_t spiHz() const override { return BoardConfig::ACTIVE.displaySpiHz; }
  BusyPolarity busyPolarity() const override { return BusyPolarity::ActiveHigh; }
  PanelGeometry geometry() const override { return {400, 300, 50, 15000}; }
  bool usesExternalBus() const override { return true; }

  void begin(EpdBus&) override {
    const auto& d = BoardConfig::ACTIVE.display;
    const auto& sd = BoardConfig::ACTIVE.sd;
    // Preserve the shared SPI MISO pin for the SD card.
    pinMode(sd.cs, OUTPUT);
    digitalWrite(sd.cs, HIGH);
    SPI.begin(d.sclk, sd.miso, d.mosi, d.cs);
    panel.selectSPI(SPI, SPISettings(spiHz(), MSBFIRST, SPI_MODE0));
    // Match the short reset pulse of the known-working original firmware.
    gpio_hold_dis(static_cast<gpio_num_t>(d.rst));
    panel.init(0, true, 2, false);
  }

  void display(EpdBus&, const uint8_t* fb, const uint8_t*, RefreshMode mode, bool turnOff) override {
    if (!fb) return;
    // Begin with full refreshes only. Partial waveforms and ghosting need panel testing.
    (void)mode;
    panel.writeImage(fb, 0, 0, 400, 300);
    panel.refresh(false);
    panel.writeImageAgain(fb, 0, 0, 400, 300);
    if (turnOff) panel.powerOff();
  }

  void powerOffBetweenFrames(EpdBus&) override { panel.powerOff(); }
  void deepSleep(EpdBus&) override { panel.hibernate(); }

 private:
  GxEPD2_420_GDEY042T81 panel{
      BoardConfig::POCKETREADER.display.cs, BoardConfig::POCKETREADER.display.dc,
      BoardConfig::POCKETREADER.display.rst, BoardConfig::POCKETREADER.display.busy};
};
}  // namespace

PanelDriver& pocketReaderDriver() {
  static PocketReaderDriver driver;
  return driver;
}
}  // namespace freeink
#endif
