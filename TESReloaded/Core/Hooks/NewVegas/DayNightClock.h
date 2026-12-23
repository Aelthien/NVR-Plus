#pragma once
#include <cmath>

class DayNightClock {
	unsigned last = 0;
	double hour = 0;
public:
	bool active = false;
	float Tick(unsigned now, float gameHour, bool enabled, bool paused, unsigned seconds) {
		const unsigned delta = now - last;
		last = now;
		if (!enabled) {
			active = false;
			return gameHour;
		}
		if (!active) hour = gameHour;
		else if (!paused && delta < 1000) {
			if (seconds < 10 || seconds > 3600) seconds = 60;
			hour += 24.0 * delta / (seconds * 1000.0);
		}
		active = true;
		hour = std::fmod(hour, 24.0);
		return static_cast<float>(hour);
	}
};
