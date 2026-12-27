#include <BoardConfig.h>
#include <cassert>
int main() {
  using namespace BoardConfig;
  static_assert(FREEINK_MCU_S3);
  static_assert(DEFAULT_DEVICE.board == Board::PocketReader);
  static_assert(MAX_FRAMEBUFFER_BYTES == 15000);
  static_assert(POCKETREADER.display.sclk == POCKETREADER.sd.sclk);
  static_assert(POCKETREADER.display.mosi == POCKETREADER.sd.mosi);
  static_assert(POCKETREADER.display.cs != POCKETREADER.sd.cs);
  static_assert(POCKETREADER.input.confirm == POCKETREADER.input.power);
  static_assert(!FREEINK_CAP_TOUCH && !FREEINK_SD_SDMMC);
  assert(selectDevice(Board::PocketReader));
}
