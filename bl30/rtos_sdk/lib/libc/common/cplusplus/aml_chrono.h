/*
 * Copyright (c) 2021-2022 Amlogic, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: MIT
 */

#ifndef __AML_CHRONO_H__
#define __AML_CHRONO_H__

#include <chrono>

namespace aml
{
	namespace chrono
	{
		class steady_clock
		{
			public:
			using rep = std::chrono::nanoseconds::rep;
			using period = std::chrono::nanoseconds::period;
			using duration = std::chrono::nanoseconds;
			using time_point = std::chrono::time_point<steady_clock, duration>;
			static constexpr bool is_steady = true;

			static time_point now() noexcept;
		};
	}
}

#endif
