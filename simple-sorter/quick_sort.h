#include <bits/stdc++.h>
#include "input.h"
#define prt(x) cerr << #x << " = "<< x << endl;
#define prtvec(a) {cerr << #a << "= "; for (auto &elem : a) cerr << elem; cerr << endl;}
using namespace std;

mt19937 myrand(time(0));

template<typename T>
void quick_sort(vector<T> &a, int l, int r, bool start) {
    //区间只有一个数，或者空区间，都不需要继续操作，直接return
    if (r == l + 1 || l == r) {
        return;
    }
    T x = a[myrand() % (r - l) + l];
    //以下从左到右维护3分区：[l, j), [j, k), [k, r)
    int j = l, k = l;
    for (int i = l; i < r; ++i) {
        if (a[i] < x) {
            swap(a[k], a[i]);
            swap(a[j], a[k]);
            j++, k++;
        }
        else if (a[i] == x) {
            swap(a[k], a[i]);
            k++;
        }
    }
    if (start) {
        start = false;
        cout << "快速排序的第一趟排序结果为：";
        for (auto &elem : a) cout << elem << " ";
        cout << endl;
    }
    quick_sort(a, l, j, start);
    quick_sort(a, k, r, start);
}