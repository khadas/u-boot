/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#include "aml_chrono.h"
#include "FreeRTOS_POSIX/time.h"

namespace aml
{
	namespace chrono
	{
		steady_clock::time_point steady_clock::now() noexcept
		{
			timespec tp;
			clock_gettime(CLOCK_MONOTONIC, &tp);
			return time_point(duration(std::chrono::seconds(tp.tv_sec) + std::chrono::nanoseconds(tp.tv_nsec)));
		}
	}
}
