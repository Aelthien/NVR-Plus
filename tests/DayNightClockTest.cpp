#include "../TESReloaded/Core/Hooks/NewVegas/DayNightClock.h"
#include <cassert>
#include <cstdio>
int main() {
	DayNightClock c;
	unsigned now = 0xffffff00u;
	auto check = [&](float expected, unsigned seconds = 60, bool paused = false) {
		float h = c.Tick(now, 18, true, paused, seconds);
		assert(std::fabs(h - expected) < .001f || std::fabs(h - expected - 24) < .001f);
		now += 250;
	};
	check(18);
	for (int i = 1; i <= 240; ++i) check(std::fmod(18 + i * .1f, 24.f));
	check(18, 60, true);
	check(18.2f, 30);
	check(18.3f, 0);
	now += 6000;
	check(18.3f);
	assert(c.Tick(now, 12, false, false, 60) == 12 && !c.active);
	assert(c.Tick(now + 10, 13, true, false, 60) == 13);
	puts("Preview clock tests passed");
}
