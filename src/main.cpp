#include <iostream>
#include <chrono>
#include <vector>
#include <numeric>
#include "../include/ThreadPool.h"

using namespace std;
using namespace std::chrono;

// 模拟耗时计算任务
int heavy_compute(int x) {
    int res = 0;
    for (int i = 0; i < 1000000; ++i) res += i * x;
    return res;
}

// 模拟带异常的任务
void risky_task(int id) {
    if (id % 3 == 0) {
        throw runtime_error("Error in task " + to_string(id));
    }
    cout << "Task " << id << " completed successfully." << endl;
}

int main() {
    cout << "=== C++17 High Performance Thread Pool Demo ===" << endl;
    
    // 创建拥有 4 个线程的池子
    ThreadPool pool(4);
    vector<future<int>> results;

    cout << "\n[1] Submitting 8 heavy compute tasks..." << endl;
    auto start = high_resolution_clock::now();

    for (int i = 0; i < 8; ++i) {
        // 提交任务，立即返回 future
        results.emplace_back(pool.enqueue(heavy_compute, i));
    }

    // 获取结果（这会阻塞直到任务完成）
    cout << "Waiting for results..." << endl;
    int total_sum = 0;
    for (auto& res : results) {
        try {
            total_sum += res.get(); // 获取返回值
        } catch (const exception& e) {
            cerr << "Compute error: " << e.what() << endl;
        }
    }

    auto end = high_resolution_clock::now();
    auto duration = duration_cast<milliseconds>(end - start).count();
    cout << "Total Sum: " << total_sum << endl;
    cout << "Time taken: " << duration << " ms" << endl;

    cout << "\n[2] Testing Exception Handling..." << endl;
    vector<future<void>> void_results;
    for (int i = 0; i < 6; ++i) {
        void_results.emplace_back(pool.enqueue(risky_task, i));
    }

    for (auto& res : void_results) {
        try {
            res.get(); // 这里会抛出任务内部的异常
        } catch (const exception& e) {
            cerr << "Caught exception from thread: " << e.what() << endl;
        }
    }

    cout << "\n[3] All tasks finished. ThreadPool shutting down gracefully..." << endl;
    // pool 析构函数会自动 join 所有线程
    
    return 0;
}