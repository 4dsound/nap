/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/. */

#pragma once

// Audio includes
#include <audio/core/audionodemanager.h>
#include <audio/utility/safeptr.h>

// Std includes
#include <vector>


namespace nap
{
	namespace test
	{

		/**
		 * Harness for audio node unit tests.
		 *
		 * Owns a DeletionQueue and a NodeManager running at a fixed sample rate and internal
		 * buffer size, without any audio device. Nodes are created through the manager, graphs
		 * are driven by pulling output pins, and pin connections are applied by flush().
		 */
		class AudioFixture
		{
		public:
			static constexpr float sampleRate = 44100.0f;
			static constexpr int bufferSize = 64;

			AudioFixture() : mManager(mDeletionQueue)
			{
				mManager.setSampleRate(sampleRate);
				mManager.setInternalBufferSize(bufferSize);
			}

			nap::audio::NodeManager& manager() { return mManager; }

			/**
			 * Runs a single audio callback without input or output channels.
			 * This applies all enqueued connect() and disconnect() tasks, which are otherwise
			 * only processed by the audio callback.
			 */
			void flush()
			{
				// The vector overload is used with dummy buffers so that flush() stays safe
				// for any input and output channel count configured on the manager.
				mInputDummy.resize(static_cast<std::size_t>(mManager.getInputChannelCount()), nap::audio::SampleBuffer(bufferSize, 0.0f));
				mOutputDummy.resize(static_cast<std::size_t>(mManager.getOutputChannelCount()), nap::audio::SampleBuffer(bufferSize, 0.0f));
				std::vector<nap::audio::SampleBuffer*> inputPointers;
				std::vector<nap::audio::SampleBuffer*> outputPointers;
				for (auto& buffer : mInputDummy)
					inputPointers.emplace_back(&buffer);
				for (auto& buffer : mOutputDummy)
					outputPointers.emplace_back(&buffer);
				mManager.process(inputPointers, outputPointers, bufferSize);
			}

			/**
			 * Advances the sample clock by running a callback and then pulls the pin.
			 * A node only runs process() when the manager's sample time advanced since its
			 * last run, so every pull must be preceded by a callback for the node to process.
			 */
			nap::audio::SampleBuffer& pull(nap::audio::OutputPin& pin)
			{
				flush();
				return pin.pull();
			}

			nap::audio::DeletionQueue mDeletionQueue;
			nap::audio::NodeManager mManager;
			std::vector<nap::audio::SampleBuffer> mInputDummy;
			std::vector<nap::audio::SampleBuffer> mOutputDummy;
		};

	}
}
