#pragma once
#include <thread>
#include <queue>
#include <cstddef>
#include <vector>
#include <mutex>
#include <atomic>
#include <condition_variable>  // For wake up the Thread
#include <functional>  // For function variable
#ifdef _WIN32  // Windows 32bit
    #include <windows.h>
#elif _WIN64  // Windows 64bit
    #include <windows.h>
#else  // Unix Like
    #include <unistd.h>
#endif

#define ENABLE_MULTI_THREAD
//#define CREATE_DEFAULT_POOL


size_t getCPUCores() {
    // thread::hardware_concurrency()
    #ifdef _WIN32  // Windows 32bit
        SYSTEM_INFO sysInfo;
        GetSystemInfo(&sysInfo);
        return sysInfo.dwNumberOfProcessors;
    #elif _WIN64  // Windows 64bit
        SYSTEM_INFO sysInfo;
        GetSystemInfo(&sysInfo);
        return sysInfo.dwNumberOfProcessors;
    #elif __linux__  // Linux
        return sysconf(_SC_NPROCESSORS_ONLN);
    #elif __APPLE__  // MacOS
        return sysconf(_SC_NPROCESSORS_ONLN);
    #endif
}


class ThreadPool {
private:
    std::vector<std::thread> workers;  // Threads
    std::queue<std::function<void()>> tasks;  // Task queue

    std::mutex queueMutex;
    std::condition_variable condition;
    std::atomic<bool> stop;
public:
    size_t threads;
    ThreadPool(size_t thread) : threads(thread), stop(false) {
        for (size_t i = 0; i < threads; i++) {
            workers.emplace_back([this]() {
                while (true) {
                    std::function<void()> task;

                    // Lock Scope
                    {
                        std::unique_lock<std::mutex> lock(this->queueMutex);
                        this->condition.wait(lock, [this]() {
                            return this->stop || !this->tasks.empty();
                        });

                        if (this->stop && this->tasks.empty()) {
                            return;
                        }

                        task = std::move(this->tasks.front());
                        tasks.pop();
                    }

                    task();
                }
            });
        }
    }

    // Add Task
    void enqueue(std::function<void()> task) {
        {
            std::unique_lock<std::mutex> lock(queueMutex);
            tasks.push(std::move(task));
        }
        condition.notify_one();
    }


    // Close ThreadPool
    ~ThreadPool() {
        stop = true;
        condition.notify_all();
        for (std::thread &worker : workers) {
            worker.join();
        }
    }
};


#ifdef CREATE_DEFAULT_POOL
    ThreadPool GlobalThreadPool(getCPUCores());
#endif

// Example
/*
int main() {
    ThreadPool pool(3); // 3 Threaded Pool

    for (int i = 1; i <= 10; i++) {
        pool.enqueue([i]() {
            std::cout << "Task " << i << " runing. Thread ID: " << std::this_thread::get_id() << std::endl;
            std::this_thread::sleep_for(std::chrono::milliseconds(500)); // Simulation
        });
    }

    // When the pool destructor is called, it waits until all tasks are completed.
    return 0;
}
*/
