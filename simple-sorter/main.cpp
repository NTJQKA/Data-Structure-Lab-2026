// 排序模块尚未完成，待对应头文件创建后取消相关注释。
#include "input.h"
#include "quick_sort.h"
// #include "merge_sort.h"
// #include "heap_sort.h"
template<typename T>
void print_sorted_result(vector<T> &a) {
    cout << "排序结果为：";
    for (auto &elem : a) cout << elem << " ";
    cout << endl;
}
int main() {
    std::vector<double> original;

    if (!input(original)) return 1;

    auto a = original;
    // auto b = original;
    // auto c = original;

    quick_sort(a, 0, a.size(), true);
    print_sorted_result(a);
    // merge_sort(b);
    // heap_sort(c);

    return 0;
}
