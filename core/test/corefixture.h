/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/. */

#pragma once

// External Includes
#include <nap/core.h>
#include <utility/errorstate.h>

namespace nap
{
	namespace test
	{
	/**
	 * Initializes a real nap::Core with every service linked into the test
	 * executable, without a project file or window. Services are discovered
	 * through RTTI, so a test target that links naprender gets a fully
	 * initialized RenderService, one that links only napcore does not.
	 *
	 * The services handle must stay alive for the lifetime of the core: it
	 * shuts all services down when it goes out of scope.
	 */
	class CoreFixture
	{
	public:
		CoreFixture()
		{
			mInitialized = mCore.initializeEngineWithoutProjectInfo(mError);
			if (mInitialized)
			{
				mServices = mCore.initializeServices(mError);
				mInitialized = mServices != nullptr;
			}
		}

		nap::Core& core() { return mCore; }

		nap::ResourceManager& resources() { return *mCore.getResourceManager(); }

		bool initialized() const { return mInitialized; }

		const nap::utility::ErrorState& error() const { return mError; }

	private:
		nap::Core mCore;
		nap::Core::ServicesHandle mServices;
		nap::utility::ErrorState mError;
		bool mInitialized = false;
	};
	}
}
