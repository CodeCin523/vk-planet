#pragma once
#include <chrono>

//return time in second

class Timer
{
public:
	Timer();
	float Mark();
	float Peek() const;

private:
	std::chrono::steady_clock::time_point last;
};
