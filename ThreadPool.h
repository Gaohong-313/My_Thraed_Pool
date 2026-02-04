#ifndef THREADPOOL_H
#define THREADPOOL_H
#include <vector>
#include <queue>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <future>

class ThreadPool {
public:
    // 构造函数：初始化指定数量的线程
    explicit ThreadPool(size_t threads) : stop(false) {
        workers.reserve(threads);
        for (size_t i = 0; i < threads; ++i) {
            workers.emplace_back([this] {
                while (true) {
                    std::function<void()> task;
                    {
                        std::unique_lock<std::mutex> lock(queue_mutex);
                        // 等待条件：停止标志 或 队列非空
                        condition.wait(lock, [this] { return stop || !tasks.empty(); });

                        if (stop && tasks.empty()) return; // 退出线程

                        task = std::move(tasks.front());
                        tasks.pop();
                    }
                    task(); // 执行任务
                }
                });
        }
    }

    // 提交任务函数 (核心)
    // F 是函数类型，Args 是参数类型包
    template<class F, class... Args>
    auto submit(F&& f, Args&&... args) -> std::future<decltype(f(args...))> {
        // 推导函数的返回值类型
        using return_type = decltype(f(args...));

        // 1. 使用 std::make_shared 包装 packaged_task
        //    std::bind 将函数 f 和参数 args... 绑定在一起

        using task_type = std::packaged_task<return_type()>;

        // 先构造 bind 对象，并显式构造 packaged_task
        auto packaged_task = std::make_shared<task_type>(
            std::bind(std::forward<F>(f), std::forward<Args>(args)...)
        );
        // 2. 获取 future，用于外部获取结果
        std::future<return_type> result = packaged_task->get_future();

        // 3. 将任务加入队列
        {
            std::unique_lock<std::mutex> lock(queue_mutex);
            if (stop) throw std::runtime_error("submit on stopped ThreadPool");

            // 将 packaged_task 包装成 void() 类型放入队列
            tasks.emplace([packaged_task]() { (*packaged_task)(); });
        }

        condition.notify_one();
        return result;
    }

    // 析构函数：等待所有线程完成
    ~ThreadPool() {
        {
            std::unique_lock<std::mutex> lock(queue_mutex);
            stop = true;
        }
        condition.notify_all();
        for (std::thread& worker : workers) {
            if (worker.joinable()) {
                worker.join();
            }
        }
    }
private:
    std::vector<std::thread> workers;       // 线程列表
    std::queue<std::function<void()>> tasks; // 任务队列
    std::mutex queue_mutex;                 // 互斥锁
    std::condition_variable condition;      // 条件变量
    std::atomic<bool> stop;                 // 停止标志
};
#endif // THREADPOOL_H