/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/. */

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

// Audio includes
#include <audio/node/bufferplayernode.h>
#include <audio/node/controlnode.h>
#include <audio/node/filternode.h>
#include <audio/node/gainnode.h>
#include <audio/node/inputnode.h>
#include <audio/node/levelmeternode.h>
#include <audio/node/mixnode.h>
#include <audio/node/multiplynode.h>
#include <audio/node/outputnode.h>
#include <audio/node/stereopannernode.h>
#include <audio/utility/audiotypes.h>

// Local test includes
#include "audiofixture.h"
#include "testnode.h"

#include <vector>


using namespace nap;
using namespace nap::audio;


namespace
{
	// Number of buffers to pull when a node needs time to converge (filters, level meters)
	constexpr int sSettleBuffers = 40;
}


// The test signal generator itself
TEST_CASE("TestNode outputs a single impulse", "[audio]")
{
	test::AudioFixture graph;
	auto node = graph.manager().makeSafe<test::TestNode>(graph.manager());

	auto& buffer = graph.pull(node->output);
	REQUIRE(buffer[0] == Catch::Approx(1.0f).margin(1e-6f));
	for (int i = 1; i < buffer.size(); ++i)
		REQUIRE(buffer[i] == 0.0f);

	// The impulse fires only once, every later buffer is silent
	auto& next = graph.pull(node->output);
	for (int i = 0; i < next.size(); ++i)
		REQUIRE(next[i] == 0.0f);
}


TEST_CASE("TestNode outputs a constant value", "[audio]")
{
	test::AudioFixture graph;
	auto node = graph.manager().makeSafe<test::TestNode>(graph.manager());
	node->setMode(test::TestNode::EMode::Constant);
	node->setValue(0.25f);

	auto& buffer = graph.pull(node->output);
	for (int i = 0; i < buffer.size(); ++i)
		REQUIRE(buffer[i] == Catch::Approx(0.25f).margin(1e-6f));
}


TEST_CASE("GainNode scales its input", "[audio]")
{
	test::AudioFixture graph;
	auto source = graph.manager().makeSafe<test::TestNode>(graph.manager());
	source->setMode(test::TestNode::EMode::Constant);
	source->setValue(0.25f);
	auto gain = graph.manager().makeSafe<GainNode>(graph.manager());
	gain->audioInput.connect(source->output);
	graph.flush();

	SECTION("At unit gain the input passes through unchanged")
	{
		auto& buffer = graph.pull(gain->audioOutput);
		for (int i = 0; i < buffer.size(); ++i)
			REQUIRE(buffer[i] == Catch::Approx(0.25f).margin(1e-6f));
	}

	SECTION("The gain factor scales the input immediately when smoothing time is zero")
	{
		gain->setGain(0.5f, 0.0f);
		auto& buffer = graph.pull(gain->audioOutput);
		for (int i = 0; i < buffer.size(); ++i)
			REQUIRE(buffer[i] == Catch::Approx(0.125f).margin(1e-6f));
		REQUIRE(gain->getGain() == Catch::Approx(0.5f).margin(1e-6f));
	}

	SECTION("A disconnected input produces silence")
	{
		auto silent = graph.manager().makeSafe<GainNode>(graph.manager());
		auto& buffer = graph.pull(silent->audioOutput);
		for (int i = 0; i < buffer.size(); ++i)
			REQUIRE(buffer[i] == 0.0f);
	}
}


TEST_CASE("MixNode sums its inputs", "[audio]")
{
	test::AudioFixture graph;

	SECTION("The output is the sum of all connected inputs")
	{
		auto impulse = graph.manager().makeSafe<test::TestNode>(graph.manager());
		auto constant = graph.manager().makeSafe<test::TestNode>(graph.manager());
		constant->setMode(test::TestNode::EMode::Constant);
		constant->setValue(0.25f);

		auto mix = graph.manager().makeSafe<MixNode>(graph.manager());
		mix->inputs.connect(impulse->output);
		mix->inputs.connect(constant->output);
		graph.flush();

		auto& buffer = graph.pull(mix->audioOutput);
		REQUIRE(buffer[0] == Catch::Approx(1.25f).margin(1e-6f));
		for (int i = 1; i < buffer.size(); ++i)
			REQUIRE(buffer[i] == Catch::Approx(0.25f).margin(1e-6f));
	}

	SECTION("Without connected inputs the output is silence")
	{
		auto mix = graph.manager().makeSafe<MixNode>(graph.manager());
		auto& buffer = graph.pull(mix->audioOutput);
		for (int i = 0; i < buffer.size(); ++i)
			REQUIRE(buffer[i] == 0.0f);
	}
}


TEST_CASE("MultiplyNode multiplies its inputs", "[audio]")
{
	test::AudioFixture graph;

	SECTION("The output is the product of all connected inputs")
	{
		auto impulse = graph.manager().makeSafe<test::TestNode>(graph.manager());
		auto constant = graph.manager().makeSafe<test::TestNode>(graph.manager());
		constant->setMode(test::TestNode::EMode::Constant);
		constant->setValue(0.25f);

		auto multiply = graph.manager().makeSafe<MultiplyNode>(graph.manager());
		multiply->inputs.connect(impulse->output);
		multiply->inputs.connect(constant->output);
		graph.flush();

		auto& buffer = graph.pull(multiply->audioOutput);
		REQUIRE(buffer[0] == Catch::Approx(0.25f).margin(1e-6f));
		for (int i = 1; i < buffer.size(); ++i)
			REQUIRE(buffer[i] == 0.0f);
	}

	SECTION("With a single connected input the input passes through unchanged")
	{
		auto constant = graph.manager().makeSafe<test::TestNode>(graph.manager());
		constant->setMode(test::TestNode::EMode::Constant);
		constant->setValue(0.5f);

		auto multiply = graph.manager().makeSafe<MultiplyNode>(graph.manager());
		multiply->inputs.connect(constant->output);
		graph.flush();

		auto& buffer = graph.pull(multiply->audioOutput);
		for (int i = 0; i < buffer.size(); ++i)
			REQUIRE(buffer[i] == Catch::Approx(0.5f).margin(1e-6f));
	}

	SECTION("Without connected inputs the output is silence")
	{
		auto multiply = graph.manager().makeSafe<MultiplyNode>(graph.manager());
		auto& buffer = graph.pull(multiply->audioOutput);
		for (int i = 0; i < buffer.size(); ++i)
			REQUIRE(buffer[i] == 0.0f);
	}
}


TEST_CASE("FilterNode filters its input", "[audio]")
{
	test::AudioFixture graph;
	auto source = graph.manager().makeSafe<test::TestNode>(graph.manager());
	auto filter = graph.manager().makeSafe<FilterNode>(graph.manager());
	filter->audioInput.connect(source->output);
	graph.flush();

	SECTION("A lowpass filter converges to the DC level of a constant input")
	{
		source->setMode(test::TestNode::EMode::Constant);
		source->setValue(1.0f);
		filter->prepare(FilterNode::EMode::LowPass, 1000.0f, 0.0f, 0.0f, 1.0f);

		auto& buffer = graph.pull(filter->audioOutput);
		for (int b = 0; b < sSettleBuffers; ++b)
			buffer = graph.pull(filter->audioOutput);

		for (int i = 0; i < buffer.size(); ++i)
			REQUIRE(buffer[i] == Catch::Approx(1.0f).margin(1e-3f));
	}

	SECTION("A highpass filter removes the DC component of a constant input")
	{
		source->setMode(test::TestNode::EMode::Constant);
		source->setValue(1.0f);
		filter->prepare(FilterNode::EMode::HighPass, 100.0f, 0.0f, 0.0f, 1.0f);

		auto& buffer = graph.pull(filter->audioOutput);
		for (int b = 0; b < sSettleBuffers; ++b)
			buffer = graph.pull(filter->audioOutput);

		for (int i = 0; i < buffer.size(); ++i)
			REQUIRE(std::abs(buffer[i]) < 1e-3f);
	}

	SECTION("The impulse response of a unity lowpass filter sums to its DC gain of 1")
	{
		source->setMode(test::TestNode::EMode::Impulse);
		filter->prepare(FilterNode::EMode::LowPass, 1000.0f, 0.0f, 0.0f, 1.0f);

		float sum = 0.0f;
		auto& buffer = graph.pull(filter->audioOutput);
		for (int b = 0; b < sSettleBuffers; ++b)
		{
			for (int i = 0; i < buffer.size(); ++i)
				sum += buffer[i];
			buffer = graph.pull(filter->audioOutput);
		}
		REQUIRE(sum == Catch::Approx(1.0f).margin(1e-3f));
	}
}


TEST_CASE("StereoPannerNode pans a mono signal with equal power", "[audio]")
{
	test::AudioFixture graph;
	auto source = graph.manager().makeSafe<test::TestNode>(graph.manager());
	source->setMode(test::TestNode::EMode::Constant);
	source->setValue(1.0f);

	auto panner = graph.manager().makeSafe<StereoPannerNode>(graph.manager());
	panner->leftInput.connect(source->output);
	graph.flush();

	SECTION("Center panning distributes the signal equally over both channels")
	{
		auto& left = graph.pull(panner->leftOutput);
		auto& right = graph.pull(panner->rightOutput);
		for (int i = 0; i < left.size(); ++i)
		{
			REQUIRE(left[i] == Catch::Approx(0.70710678f).margin(1e-4f));
			REQUIRE(right[i] == Catch::Approx(0.70710678f).margin(1e-4f));
		}
	}

	SECTION("Hard left panning sends everything to the left channel")
	{
		panner->setPanning(0.0f);
		auto& left = graph.pull(panner->leftOutput);
		auto& right = graph.pull(panner->rightOutput);
		for (int i = 0; i < left.size(); ++i)
		{
			REQUIRE(left[i] == Catch::Approx(1.0f).margin(1e-4f));
			REQUIRE(right[i] == Catch::Approx(0.0f).margin(1e-4f));
		}
	}

	SECTION("Hard right panning sends everything to the right channel")
	{
		panner->setPanning(1.0f);
		auto& left = graph.pull(panner->leftOutput);
		auto& right = graph.pull(panner->rightOutput);
		for (int i = 0; i < left.size(); ++i)
		{
			REQUIRE(left[i] == Catch::Approx(0.0f).margin(1e-4f));
			REQUIRE(right[i] == Catch::Approx(1.0f).margin(1e-4f));
		}
	}
}


TEST_CASE("ControlNode outputs a constant value", "[audio]")
{
	test::AudioFixture graph;
	auto control = graph.manager().makeSafe<ControlNode>(graph.manager());
	control->setValue(0.25f);

	auto& buffer = graph.pull(control->output);
	for (int i = 0; i < buffer.size(); ++i)
		REQUIRE(buffer[i] == Catch::Approx(0.25f).margin(1e-6f));
	REQUIRE(control->getValue() == Catch::Approx(0.25f).margin(1e-6f));
}


TEST_CASE("ControlNode ramps linearly to its destination", "[audio]")
{
	test::AudioFixture graph;
	auto control = graph.manager().makeSafe<ControlNode>(graph.manager());
	control->setValue(0.0f);
	graph.pull(control->output);

	// A ramp of 0.5 ms takes about 22 samples at 44100 Hz, well within one buffer
	control->ramp(1.0f, 0.5f, RampMode::Linear);

	// The ramp starts on the next processed buffer
	auto& buffer = graph.pull(control->output);
	REQUIRE(buffer[0] > 0.0f);
	REQUIRE(buffer[0] < 0.1f);
	for (int i = 1; i < buffer.size(); ++i)
		REQUIRE(buffer[i] >= buffer[i - 1]);
	REQUIRE(buffer[buffer.size() - 1] == Catch::Approx(1.0f).margin(1e-4f));
	REQUIRE_FALSE(control->isRamping());
}


TEST_CASE("LevelMeterNode passes its input to its output", "[audio]")
{
	test::AudioFixture graph;
	auto source = graph.manager().makeSafe<test::TestNode>(graph.manager());
	auto meter = graph.manager().makeSafe<LevelMeterNode>(graph.manager());
	meter->input.connect(source->output);
	graph.flush();

	auto& buffer = graph.pull(meter->output);
	REQUIRE(buffer[0] == Catch::Approx(1.0f).margin(1e-6f));
	for (int i = 1; i < buffer.size(); ++i)
		REQUIRE(buffer[i] == 0.0f);
}


TEST_CASE("LevelMeterNode measures the level of a constant signal", "[audio]")
{
	SECTION("In RMS mode the level of a constant signal is its amplitude")
	{
		test::AudioFixture graph;
		auto source = graph.manager().makeSafe<test::TestNode>(graph.manager());
		source->setMode(test::TestNode::EMode::Constant);
		source->setValue(0.5f);
		auto meter = graph.manager().makeSafe<LevelMeterNode>(graph.manager());
		meter->input.connect(source->output);
		graph.flush();

		// The analysis window is 10 ms = 441 samples, so pull a little more than that
		for (int b = 0; b < 8; ++b)
			graph.pull(meter->output);
		REQUIRE(meter->getLevel() == Catch::Approx(0.5f).margin(1e-3f));
	}

	SECTION("In peak mode the level of a constant signal is its amplitude")
	{
		test::AudioFixture graph;
		auto source = graph.manager().makeSafe<test::TestNode>(graph.manager());
		source->setMode(test::TestNode::EMode::Constant);
		source->setValue(0.5f);
		auto meter = graph.manager().makeSafe<LevelMeterNode>(graph.manager());
		meter->setType(LevelMeterNode::EType::PEAK);
		meter->input.connect(source->output);
		graph.flush();

		for (int b = 0; b < 8; ++b)
			graph.pull(meter->output);
		REQUIRE(meter->getLevel() == Catch::Approx(0.5f).margin(1e-3f));
	}
}


TEST_CASE("BufferPlayerNode plays back a buffer", "[audio]")
{
	test::AudioFixture graph;

	// A ramp from 0.0 to 1.27 over 128 samples
	auto buffer = graph.manager().makeSafe<MultiSampleBuffer>(1, 128);
	for (int i = 0; i < 128; ++i)
		(*buffer)[0][i] = i * 0.01f;

	auto player = graph.manager().makeSafe<BufferPlayerNode>(graph.manager());
	player->setBuffer(buffer.get());

	SECTION("At unit speed the output matches the buffer sample by sample")
	{
		player->play(0, 0, 1.0f);
		auto& output = graph.pull(player->audioOutput);
		for (int i = 0; i < output.size(); ++i)
			REQUIRE(output[i] == Catch::Approx(i * 0.01f).margin(1e-6f));
	}

	SECTION("At double speed the output reads every other sample")
	{
		player->play(0, 0, 2.0f);
		auto& output = graph.pull(player->audioOutput);
		for (int i = 0; i < output.size(); ++i)
			REQUIRE(output[i] == Catch::Approx(2 * i * 0.01f).margin(1e-6f));
	}

	SECTION("Playback stops at the end of the buffer")
	{
		// The player stops one sample before the end of the buffer, because it always
		// interpolates between position and position + 1.
		player->play(0, 120, 1.0f);
		auto& output = graph.pull(player->audioOutput);
		for (int i = 0; i < 7; ++i)
			REQUIRE(output[i] == Catch::Approx((120 + i) * 0.01f).margin(1e-6f));
		for (int i = 7; i < output.size(); ++i)
			REQUIRE(output[i] == 0.0f);
		REQUIRE(player->getPosition() == 127);

		// The player keeps outputting silence after the end
		auto& silence = graph.pull(player->audioOutput);
		for (int i = 0; i < silence.size(); ++i)
			REQUIRE(silence[i] == 0.0f);
	}

	SECTION("A stopped player outputs silence")
	{
		player->play(0, 0, 1.0f);
		graph.pull(player->audioOutput);
		player->stop();
		auto& output = graph.pull(player->audioOutput);
		for (int i = 0; i < output.size(); ++i)
			REQUIRE(output[i] == 0.0f);
	}
}


TEST_CASE("InputNode outputs the external input of its channel", "[audio]")
{
	test::AudioFixture graph;
	graph.manager().setInputChannelCount(1);
	graph.manager().setOutputChannelCount(1);

	// The external input the audio device would deliver
	SampleBuffer inputBuffer(test::AudioFixture::bufferSize);
	for (int i = 0; i < inputBuffer.size(); ++i)
		inputBuffer[i] = i * 0.01f;

	// The input node can only read the external input from within an audio callback,
	// so it is driven through a graph that ends in a root OutputNode.
	auto inputNode = graph.manager().makeSafe<InputNode>(graph.manager());
	auto mix = graph.manager().makeSafe<MixNode>(graph.manager());
	auto outputNode = graph.manager().makeSafe<OutputNode>(graph.manager());
	mix->inputs.connect(inputNode->audioOutput);
	outputNode->audioInput.connect(mix->audioOutput);
	outputNode->setOutputChannel(0);
	graph.manager().registerRootProcess(outputNode.get());
	graph.flush();

	SampleBuffer outputBuffer(test::AudioFixture::bufferSize);
	std::vector<SampleBuffer*> inputBuffers = { &inputBuffer };
	std::vector<SampleBuffer*> outputBuffers = { &outputBuffer };
	graph.manager().process(inputBuffers, outputBuffers, test::AudioFixture::bufferSize);

	REQUIRE(inputNode->getInputChannel() == 0);
	for (int i = 0; i < outputBuffer.size(); ++i)
		REQUIRE(outputBuffer[i] == Catch::Approx(i * 0.01f).margin(1e-6f));
}


TEST_CASE("OutputNode presents its input on the configured output channel", "[audio]")
{
	test::AudioFixture graph;
	graph.manager().setOutputChannelCount(2);

	auto source = graph.manager().makeSafe<test::TestNode>(graph.manager());
	auto outputNode = graph.manager().makeSafe<OutputNode>(graph.manager());
	outputNode->setOutputChannel(1);
	outputNode->audioInput.connect(source->output);
	graph.manager().registerRootProcess(outputNode.get());

	// Advance the sample clock before the callback: nodes only process once the
	// clock has moved past their last processed sample time.
	graph.flush();

	SampleBuffer channel0(test::AudioFixture::bufferSize);
	SampleBuffer channel1(test::AudioFixture::bufferSize);
	std::vector<SampleBuffer*> inputBuffers;
	std::vector<SampleBuffer*> outputBuffers = { &channel0, &channel1 };
	graph.manager().process(inputBuffers, outputBuffers, test::AudioFixture::bufferSize);

	// The impulse arrives on channel 1, channel 0 stays silent
	REQUIRE(channel1[0] == Catch::Approx(1.0f).margin(1e-6f));
	for (int i = 1; i < channel1.size(); ++i)
		REQUIRE(channel1[i] == 0.0f);
	for (int i = 0; i < channel0.size(); ++i)
		REQUIRE(channel0[i] == 0.0f);
}
