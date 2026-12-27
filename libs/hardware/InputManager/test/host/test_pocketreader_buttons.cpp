#include <InputManager.h>

#include <algorithm>
#include <cassert>
#include <cstdio>
#include <iterator>

int main() {
  using I = InputManager;
  std::fill(std::begin(gpioLevels), std::end(gpioLevels), HIGH);
  InputManager input;
  input.begin();
  const int select = BoardConfig::ACTIVE.input.confirm;
  const int previous = BoardConfig::ACTIVE.input.up;
  const int next = BoardConfig::ACTIVE.input.down;

  auto tick = [&](unsigned long ms) {
    fakeNow += ms;
    input.update();
  };
  auto set = [&](int pin, int level) {
    gpioLevels[pin] = level;
    tick(0);
    tick(30);
  };
  auto tap = [&] {
    set(select, LOW);
    tick(50);
    set(select, HIGH);
  };
  auto noClick = [&] {
    assert(!input.wasPressed(I::BTN_CONFIRM));
    assert(!input.wasReleased(I::BTN_CONFIRM));
    assert(!input.wasPressed(I::BTN_BACK));
    assert(!input.wasReleased(I::BTN_BACK));
  };

  // Single tap: delayed confirmation, original duration, no repeat.
  tap();
  noClick();
  tick(300);
  noClick();
  tick(1);
  assert(input.wasPressed(I::BTN_CONFIRM) && input.wasReleased(I::BTN_CONFIRM));
  assert(input.getHeldTime() == 80);
  tick(10);
  noClick();

  // Double tap: Back only, including when the second release comes after
  // the first tap's window (the second press started within the window).
  tap();
  noClick();
  tick(150);
  set(select, LOW);
  tick(150);
  noClick();
  set(select, HIGH);
  assert(input.wasPressed(I::BTN_BACK) && input.wasReleased(I::BTN_BACK));
  assert(!input.wasPressed(I::BTN_CONFIRM));
  tick(301);
  noClick();

  // A second raw press just inside the window is not mistaken for a
  // single tap while the second press is still being debounced.
  tap();
  tick(290);
  gpioLevels[select] = LOW;
  tick(0);
  tick(20);
  noClick();
  tick(10);
  noClick();
  set(select, HIGH);
  assert(input.wasPressed(I::BTN_BACK) && input.wasReleased(I::BTN_BACK));
  tick(301);
  noClick();

  // A second press outside the window does produce an independent Confirm.
  tap();
  tick(310);
  assert(input.wasPressed(I::BTN_CONFIRM));
  tap();
  tick(301);
  assert(input.wasPressed(I::BTN_CONFIRM));
  tick(1);
  noClick();

  // A power hold supersedes the pending first tap; no delayed confirmation.
  tap();
  tick(100);
  set(select, LOW);
  tick(400);
  assert(input.wasPressed(I::BTN_POWER));
  assert(input.isPressed(I::BTN_POWER));
  noClick();
  set(select, HIGH);
  assert(input.wasReleased(I::BTN_POWER));
  tick(301);
  noClick();

  // Page keys no longer form a Back chord and retain real hold state.
  set(previous, LOW);
  assert(input.wasPressed(I::BTN_UP));
  tick(600);
  assert(input.isPressed(I::BTN_UP));
  assert(input.getHeldTime() == 600);
  set(next, LOW);
  assert(input.wasPressed(I::BTN_DOWN));
  noClick();
  set(previous, HIGH);
  assert(input.wasReleased(I::BTN_UP));
  set(next, HIGH);
  assert(input.wasReleased(I::BTN_DOWN));
  noClick();

  // Sub-debounce Select bounce cannot produce a click.
  gpioLevels[select] = LOW;
  tick(0);
  tick(10);
  gpioLevels[select] = HIGH;
  tick(0);
  tick(301);
  noClick();

  // A lone long hold reports power, not Confirm or Back.
  set(select, LOW);
  tick(400);
  assert(input.wasPressed(I::BTN_POWER));
  noClick();
  set(select, HIGH);
  assert(input.wasReleased(I::BTN_POWER));
  tick(301);
  noClick();

  std::puts("PocketReader Select single/double/hold, debounce and page keys passed");
}
