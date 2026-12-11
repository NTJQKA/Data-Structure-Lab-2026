#ifndef SIMPLE_SORTER_INPUT_H
#define SIMPLE_SORTER_INPUT_H

#include <iostream>
#include <vector>

// 读入指定数量的元素；成功返回 true，失败返回 false（原数组不变）。
template<typename T>
bool input(std::vector<T>& a) {
    int n;
    std::cout << "请输入数组长度" << std::endl;
    if (!(std::cin >> n) || n < 0) {
        std::cerr << "数组长度无效，应为非负整数。" << std::endl;
        return false;
    }

    std::vector<T> values;
    values.reserve(n);
    std::cout << "请输入数组中各个元素，中间以空格隔开" << std::endl;
    for (int i = 0; i < n; ++i) {
        T value{};
        if (!(std::cin >> value)) {
            std::cerr << "第 " << i + 1 << " 个元素输入无效。" << std::endl;
            return false;
        }
        values.push_back(value);
    }

    a.swap(values);
    return true;
}

#endif // SIMPLE_SORTER_INPUT_H
