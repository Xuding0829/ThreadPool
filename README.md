# C++17 High-Concurrency Thread Pool

一个基于 C++17 标准实现的轻量级、高性能线程池。它利用 RAII 机制自动管理线程生命周期，支持任意可调用对象（函数、Lambda、成员函数）的异步提交，并通过 `std::future` 安全地获取任务返回值或捕获异常。

## 🚀 核心特性

- **RAII 资源管理**: 构造函数启动线程，析构函数优雅关闭（Join），杜绝资源泄漏。
- **泛型任务提交**: `enqueue` 模板函数支持任意返回值和参数的函数，利用 `std::bind` 和 `std::forward` 实现完美转发。
- **异步结果获取**: 返回 `std::future`，调用者可同步等待结果或在后台轮询。
- **异常安全**: 任务内部抛出的异常会被捕获并传递到 `future::get()` 调用处，不会导致进程崩溃。
- **高效同步**: 使用 `std::condition_variable` 实现无忙等待（No Busy-Waiting）的任务队列，CPU 占用极低。
- **线程安全**: 任务队列通过 `std::mutex` 保护，支持多线程并发提交任务。

## 🛠 技术栈

- **Language**: C++17
- **Concurrency**: `std::thread`, `std::mutex`, `std::condition_variable`
- **Functional**: `std::function`, `std::bind`, `std::future`, `std::packaged_task`
- **Template Metaprogramming**: `std::invoke_result`, variadic templates

## 📂 项目结构

```text
.
├── include/
│   └── ThreadPool.h      # 单头文件实现，开箱即用
├── src/
│   └── main.cpp          # 功能演示（计算、异常处理、性能测试）
├── .gitignore
└── README.md
```