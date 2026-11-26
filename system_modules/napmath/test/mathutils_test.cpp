/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/. */

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include "mathutils.h"
#include "easing.h"

using namespace nap;
using namespace nap::math;


TEST_CASE("smoothDamp converges to target", "[math]")
{
	float velocity = 0.0f;
	float value = 0.0f;
	const float target = 10.0f;
	const float smooth_time = 0.3f;
	for (int i = 0; i < 500; ++i)
		value = smoothDamp(value, target, velocity, 1.0f / 60.0f, smooth_time);
	REQUIRE_THAT(value, Catch::Matchers::WithinAbs(target, 0.01f));
}


TEST_CASE("smoothDamp starts at current value and moves monotonically toward target", "[math]")
{
	float velocity = 0.0f;
	float value = 0.0f;
	const float target = 10.0f;
	const float smooth_time = 0.3f;
	float previous = value;
	for (int i = 0; i < 100; ++i)
	{
		value = smoothDamp(value, target, velocity, 1.0f / 60.0f, smooth_time);
		REQUIRE(value >= previous);
		REQUIRE(value <= target);
		previous = value;
	}
}


TEST_CASE("smoothDamp maxSpeed limits the gap to the target", "[math]")
{
	float velocity = 0.0f;
	float value = 0.0f;
	const float max_speed = 5.0f;
	const float smooth_time = 0.3f;
	value = smoothDamp(value, 100.0f, velocity, 1.0f / 60.0f, smooth_time, max_speed);
	// maxSpeed clamps the distance to the target over which smoothing operates,
	// so the result can never be farther than smoothTime * maxSpeed from it
	REQUIRE(value >= 100.0f - smooth_time * max_speed - 1e-3f);
	REQUIRE(value <= 100.0f);
}


TEST_CASE("linear easing interpolates between begin and change", "[math]")
{
	const float b = 1.0f;
	const float c = 9.0f;
	const float d = 10.0f;
	REQUIRE(Linear::easeNone(0.0f, b, c, d) == b);
	REQUIRE(Linear::easeNone(d, b, c, d) == b + c);
	REQUIRE_THAT(Linear::easeNone(5.0f, b, c, d), Catch::Matchers::WithinAbs(b + c * 0.5f, 1e-6f));
}


TEST_CASE("quad easeIn starts slow, easeOut ends slow", "[math]")
{
	const float b = 0.0f;
	const float c = 10.0f;
	const float d = 10.0f;
	// easeOut rises faster than easeIn at quarter time
	REQUIRE(Quad::easeOut(2.5f, b, c, d) > Quad::easeIn(2.5f, b, c, d));
	// Both span the full change over the full duration
	REQUIRE(Quad::easeIn(d, b, c, d) == Catch::Approx(b + c));
	REQUIRE(Quad::easeOut(d, b, c, d) == Catch::Approx(b + c));
}
