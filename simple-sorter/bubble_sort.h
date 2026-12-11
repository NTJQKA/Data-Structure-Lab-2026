#ifndef LAB3_BUBBLE_SORT_H
#define LAB3_BUBBLE_SORT_H

#include <cstddef>
#include <iostream>
#include <utility>
#include <vector>

/*
冒泡排序模块说明

需要输入：
numbers 为待排序序列，支持 std::vector<int> 和 std::vector<double>。

对外输出：
原地升序排序，返回类型为 void。每一趟结束后输出完整序列，
长度小于 2 时没有中间结果。

调用顺序：
1. 在 main.cpp 中写 #include "bubble_sort.h"。
2. 若要保留原序列，先复制：auto b = original;
3. 调用 bubble_sort(b)，再用主程序的 print_sorted_result(b) 显示结果。
*/
template <typename T>
void bubble_sort(std::vector<T>& numbers) {
    // 每趟把未排序部分的最大值移到末尾，下一趟少比较一个位置。
    for (std::size_t pass = 1; pass < numbers.size(); ++pass) {
        for (std::size_t i = 0; i < numbers.size() - pass; ++i) {
            if (numbers[i] > numbers[i + 1]) {
                std::swap(numbers[i], numbers[i + 1]);
            }
        }

        std::cout << "第 " << pass << " 趟：";
        for (const auto& number : numbers) {
            std::cout << ' ' << number;
        }
        std::cout << '\n';
    }
}

#endif
