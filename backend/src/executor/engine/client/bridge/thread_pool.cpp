#include "thread_pool.h"

namespace Executor {
	ThreadPool::ThreadPool(int thread_count) : thread_count(thread_count) {}

	ThreadPool::~ThreadPool() {
		Stop();
	}

	void ThreadPool::Start() {
		if (is_running.exchange(true))
			return;

		for (int i = 0; i < thread_count; i++) {
			workers.emplace_back(&ThreadPool::Worker, this);
		}
	}

	void ThreadPool::Stop() {
		is_running.store(false, std::memory_order_release);

		cv.notify_all();

		for (auto& worker : workers) {
			if (worker.joinable())
				worker.join();
		}

		workers.clear();
	}

	void ThreadPool::Enqueue(std::function<void()> job) {
		{
			std::lock_guard lock(mutex);
			if (!is_running)
				return;

			jobs.push(std::move(job));
		}

		cv.notify_one();
	}

	void ThreadPool::Worker() {
		while (is_running.load(std::memory_order_acquire)) {
			std::function<void()> job;

			{
				std::unique_lock lock(mutex);

				cv.wait(lock, [&]() {
					return !jobs.empty() || !is_running.load(std::memory_order_acquire);
					});

				if (!is_running.load(std::memory_order_acquire)) {
					break;
				}

				job = std::move(jobs.front());
				jobs.pop();
			}

			job();
		}
	}
}