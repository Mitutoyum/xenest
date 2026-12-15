#pragma once

#include <queue>
#include <mutex>
#include <atomic>
#include <thread>
#include <vector>
#include <functional>
#include <condition_variable>

namespace Executor {
	class ThreadPool {
	private:
		std::vector<std::thread> workers;
		std::queue<std::function<void()>> jobs;
		std::mutex mutex;
		std::condition_variable cv;

		std::atomic<bool> is_running;
		int thread_count;

		void Worker();
	public:
		ThreadPool(int thread_count = std::thread::hardware_concurrency());
		~ThreadPool();

		void Start();
		void Stop();

		void Enqueue(std::function<void()> job);
	};
}