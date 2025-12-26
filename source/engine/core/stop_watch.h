#pragma once

#include <chrono>
#include "core/reflectable.h"

class StopWatch
{
public:

	StopWatch() = default;

	StopWatch(bool start_now)
	{
		if (start_now)
		{
			start();
		}
	}

	void start()
	{
		m_start_time_point = std::chrono::system_clock::now();
	}

	float get_elapsed_time_sec() const
	{
		auto now_time_point = std::chrono::system_clock::now();

		std::chrono::duration<float> elapsed = now_time_point - m_start_time_point;

		const float res = elapsed.count();

		return res;
	}

	float get_elapsed_time_ms() const
	{
		auto now_time_point = std::chrono::system_clock::now();

		std::chrono::duration<float, std::milli> elapsed = now_time_point - m_start_time_point;

		const float res = elapsed.count();

		return res;
	}

private:
	std::chrono::system_clock::time_point m_start_time_point;
};