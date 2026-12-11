#ifndef HEAP_SORT_H
#define HEAP_SORT_H

#include <iostream>
#include <vector>
using namespace std;

inline vector<double> a;
inline int n;

//向下调整
inline void adjustdown(int pa, int len) {
	int child = 2 * pa + 1;
	while (child < len) {
		if (child + 1 < len && a[child + 1] > a[child]) {
			child++;
		}
		if (a[pa] >= a[child]) {
			return;
		}
		swap(a[pa], a[child]);
		pa = child;
		child = 2 * pa + 1;
	}
}

//堆排序----大根堆
inline void HeapSort() {
	int flag = 1;
	//建堆
	for (int i = n / 2; i >= 0; i--) {
		adjustdown(i, n);
	}
	for (int i = n - 1; i > 0; i--) {
		swap(a[0], a[i]);
		adjustdown(0, i);
		for (int j = 0; j < n; j++) {
			if (j == 0) {
				cout << "第" << flag++ << "趟结果：" << endl;
			}
			cout << a[j] << " ";
		}
		cout << endl;
	}
}

#endif
