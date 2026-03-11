#pragma once
#include <vector>
#include <queue>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <future>
#include <stdexcept>
#include <iostream>
#include <type_traits>  

class ThreadPool {
public:
    // 构造函数：启动指定数量的工作线程
    explicit ThreadPool(size_t num_threads) : stop(false) {
        if (num_threads == 0) {
            throw std::invalid_argument("Thread count must be greater than 0");
        }

        workers.reserve(num_threads);
        for (size_t i = 0; i < num_threads; ++i) {
            workers.emplace_back([this] {
                while (true) {
                    std::function<void()> task;
                    {
                        std::unique_lock<std::mutex> lock(this->queue_mutex);
                        // 等待条件：有任务 或 需要停止
                        this->condition.wait(lock, [this] {
                            return this->stop || !this->tasks.empty();
                        });

                        // 如果停止且任务队列空，退出线程
                        if (this->stop && this->tasks.empty()) {
                            return;
                        }

                        // 取出任务
                        task = std::move(this->tasks.front());
                        this->tasks.pop();
                    }
                    // 执行任务（锁已释放，支持并发执行）
                    task();
                }
            });
        }
    }

    // 提交任务：支持任意函数、Lambda、成员函数，并返回 future 获取结果
    template<class F, class... Args>
    auto enqueue(F&& f, Args&&... args) 
        -> std::future<typename std::invoke_result<F, Args...>::type> 
    {
        using return_type = typename std::invoke_result<F, Args...>::type;

        // 包装任务，使其返回值为 void，但内部保存 result
        auto task = std::make_shared<std::packaged_task<return_type()>>(
            std::bind(std::forward<F>(f), std::forward<Args>(args)...)
        );

        std::future<return_type> res = task->get_future();
        {
            std::unique_lock<std::mutex> lock(queue_mutex);
            if (stop) {
                throw std::runtime_error("enqueue on stopped ThreadPool");
            }
            tasks.emplace([task]() { (*task)(); });
        }
        condition.notify_one();
        return res;
    }

    // 析构函数：优雅关闭所有线程
    ~ThreadPool() {
        {
            std::unique_lock<std::mutex> lock(queue_mutex);
            stop = true;
        }
        condition.notify_all(); // 唤醒所有等待的线程
        
        // join 所有线程，确保资源释放
        for (std::thread& worker : workers) {
            if (worker.joinable()) {
                worker.join();
            }
        }
    }

    // 禁止拷贝
    ThreadPool(const ThreadPool&) = delete;
    ThreadPool& operator=(const ThreadPool&) = delete;

private:
    std::vector<std::thread> workers;
    std::queue<std::function<void()>> tasks;

    std::mutex queue_mutex;
    std::condition_variable condition;
    bool stop;
};