/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/. */

#pragma once

// Audio includes
#include <audio/core/audionode.h>
#include <audio/utility/audiotypes.h>

// Std includes
#include <algorithm>


namespace nap
{
	namespace test
	{

		/**
		 * Test signal generator used by the napaudio unit tests.
		 *
		 * In Impulse mode the node outputs a single impulse: a sample value of 1.0 at the first
		 * sample of the first buffer it processes, silence everywhere else and in every buffer after.
		 * In Constant mode it outputs a fixed value on every sample.
		 */
		class TestNode : public nap::audio::Node
		{
		public:
			enum class EMode
			{
				Impulse,
				Constant
			};

			TestNode(nap::audio::NodeManager& nodeManager) : Node(nodeManager) { }

			// Output signal pin
			nap::audio::OutputPin output = { this };

			void setMode(EMode mode) { mMode = mode; }

			// The constant output value used in Constant mode
			void setValue(nap::audio::SampleValue value) { mValue = value; }

		private:
			// Inherited from Node
			void process() override
			{
				auto& outputBuffer = getOutputBuffer(output);
				switch (mMode)
				{
					case EMode::Impulse:
					{
						std::fill(outputBuffer.begin(), outputBuffer.end(), 0.0f);
						if (!mImpulseFired)
						{
							outputBuffer[0] = 1.0f;
							mImpulseFired = true;
						}
						break;
					}
					default: // Constant
						std::fill(outputBuffer.begin(), outputBuffer.end(), mValue);
						break;
				}
			}

			EMode mMode = EMode::Impulse;
			nap::audio::SampleValue mValue = 0.0f;
			bool mImpulseFired = false;
		};

	}
}
