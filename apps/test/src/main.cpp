#include <pthread.h>
#include <sched.h>
#include <time.h>
#include <iostream>
#include <thread>
#include <sys/mman.h>

bool running = true;

void setRealtimePriority(std::thread& t, int priority = 80)
{
	sched_param param{};
	param.sched_priority = priority;   // 1..99, higher = more important
	int ret = pthread_setschedparam(t.native_handle(), SCHED_FIFO, &param);
	if (ret != 0)
		std::cerr << "RT priority failed: " << strerror(ret) << std::endl;
}

void rtLoop()
{
	// Lock memory: no page faults after warmup
	mlockall(MCL_CURRENT | MCL_FUTURE);

	struct timespec next;
	clock_gettime(CLOCK_MONOTONIC, &next);

	const auto slice = std::chrono::milliseconds(10);   // your time slice

	while (running)
	{
		// ---- do the periodic work here ----

		// Absolute sleep: no drift accumulation
		next.tv_nsec += std::chrono::duration_cast<std::chrono::nanoseconds>(slice).count();
		while (next.tv_nsec >= 1000000000) { next.tv_nsec -= 1000000000; ++next.tv_sec; }
		clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &next, nullptr);
	}
}

int main()
{
	std::thread t(rtLoop);
	setRealtimePriority(t, 80);

	t.join();
}
