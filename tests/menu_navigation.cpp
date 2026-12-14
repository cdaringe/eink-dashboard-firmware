#include <cassert>
#include "menu_navigation.h"

using Action = MenuNavigation::Action;

int main()
{
  MenuNavigation menu(3, 0);
  // Three taps during a slow refresh should wrap back to the first row.
  for (int tap = 0; tap < 3; ++tap) {
    const uint32_t start = 100 + tap * 350;
    menu.poll(true, start);
    menu.poll(false, start + 10); // contact bounce
    menu.poll(true, start + 20);
    menu.poll(false, start + 70);
    menu.poll(false, start + 269);
    assert(menu.row() == tap);
    assert(menu.poll(false, start + 270) == Action::Browse);
    assert(menu.row() == (tap + 1) % 3);
  }

  // A second press inside the window selects even if released later.
  menu.poll(true, 1200);
  menu.poll(false, 1260);
  menu.poll(true, 1400);
  menu.poll(true, 1500);
  assert(menu.poll(false, 1550) == Action::Select);
  assert(menu.row() == 0);

  MenuNavigation held(3, 0);
  held.poll(true, 100);
  assert(held.poll(false, 1100) == Action::Browse);
  assert(held.poll(false, 1400) == Action::Browse);
  assert(held.row() == 0);

  held.poll(true, 1500);
  held.poll(false, 1550);
  held.poll(true, 1650);
  assert(held.poll(false, 3000) == Action::Browse);
  assert(held.poll(false, 3300) == Action::Browse);
  assert(held.row() == 0);

  MenuNavigation inactive(3, 0);
  inactive.poll(true, 500);
  inactive.poll(false, 600);
  assert(inactive.poll(false, 30599) == Action::Browse);
  assert(inactive.poll(false, 30600) == Action::ResumeLoop);

  MenuNavigation stuck(3, 0);
  stuck.poll(true, 100);
  assert(stuck.poll(true, 30100) == Action::ResumeLoop);

  MenuNavigation idle(3, UINT32_MAX - 100);
  assert(idle.poll(false, 29898) == Action::Browse);
  assert(idle.poll(false, 29899) == Action::ResumeLoop);
}
