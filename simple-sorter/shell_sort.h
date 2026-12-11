#ifndef SIMPLE_SORTER_SHELL_SORT_H
#define SIMPLE_SORTER_SHELL_SORT_H

#include <iostream>
#include <utility>
#include <vector>

/*
 * 希尔排序接口
 * void ShellSort(std::vector<int>& A);
 *
 * 参数：A 为待排序整数序列。
 * 功能：原地升序排序，采用 n/2 逐次折半至1的增量，n 为元素个数。
 * 输出：每趟的趟号、增量及完整序列，最后一趟为最终结果。
 * 返回类型：void；排序结果保存在 A 中。
 */
inline void ShellSort(std::vector<int>& A) {
    const std::size_t n = A.size();
    if (n == 0) {
        return;
    }

    // 内部辅助函数：按增量分组，各组通过相邻交换完成插入排序。
    const auto ShellInsert = [&A, n](std::size_t d) {
        for (std::size_t k = 0; k < d; ++k) {
            for (std::size_t i = k + d; i < n; i += d) {
                for (std::size_t j = i; j > k && A[j] < A[j - d]; j -= d) {
                    std::swap(A[j], A[j - d]);
                }
            }
        }
    };

    std::size_t pass = 0;
    // 单元素序列使用增量1，其余序列从 n/2 开始逐次折半。
    for (std::size_t d = n == 1 ? 1 : n / 2; d > 0; d /= 2) {
        ShellInsert(d);
        // 当前增量的所有分组排完后，输出一趟结果。
        std::cout << "第" << ++pass << "趟（d=" << d << "）：";
        for (std::size_t i = 0; i < n; ++i) {
            std::cout << (i == 0 ? "" : " ") << A[i];
        }
        std::cout << '\n';
    }
}

#endif
