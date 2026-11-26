/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/. */

#include "corefixture.h"

#include <catch2/catch_test_macros.hpp>

#include <nap/logger.h>
#include <nap/resourcemanager.h>


TEST_CASE("Core initializes without project info", "[core]")
{
	nap::test::CoreFixture fixture;
	if (!fixture.initialized())
		nap::Logger::fatal("Core init failed: %s", fixture.error().toString().c_str());
	REQUIRE(fixture.initialized());

	// The resource manager must be available for loading test data
	REQUIRE(fixture.core().getResourceManager() != nullptr);
}


TEST_CASE("Core shuts down cleanly", "[core]")
{
	{
		nap::test::CoreFixture fixture;
		REQUIRE(fixture.initialized());
	}
	// Fixture destruction shut the services down; a second core must init fine
	nap::test::CoreFixture second;
	if (!second.initialized())
		nap::Logger::fatal("Second core init failed: %s", second.error().toString().c_str());
	REQUIRE(second.initialized());
}
