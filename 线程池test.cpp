#include <iostream>
#include <chrono>
#include "ThreadPool.h" // 引入上面的头文件
// 1. 无参数，无返回值
void task1() {
    std::cout << "任务1: Hello from void task!" << std::endl;
}

// 2. 有参数，无返回值
void task2(int x, std::string str) {
    std::cout << "任务2: x = " << x << ", str = " << str << std::endl;
}

// 3. 有参数，有返回值
int task3(int a, int b) {
    std::this_thread::sleep_for(std::chrono::seconds(1)); // 模拟耗时
    return a + b;
}

// 4. 无参数，有返回值 (使用 Lambda)
auto task4 = []() {
    std::this_thread::sleep_for(std::chrono::seconds(1));
    return 3.14159;
    };

int main() {
    ThreadPool pool(4); // 创建包含4个线程的线程池

    // --- 测试1: 无返回值任务 ---
    pool.submit(task1); // 无参
    pool.submit(task2, 42, "Hello"); // 有参

    // --- 测试2: 有返回值任务 ---
    // 提交任务，获取 future 对象
    auto result1 = pool.submit(task3, 5, 3); // 5 + 3
    auto result2 = pool.submit(task4); // 执行 Lambda

    // --- 获取返回值 ---
    // 注意：.get() 会阻塞，直到任务完成
    std::cout << "任务3的结果: " << result1.get() << std::endl; // 输出 8
    std::cout << "任务4的结果: " << result2.get() << std::endl; // 输出 3.14159

    // 主函数结束时，pool 析构，自动等待所有线程结束
    return 0;
}