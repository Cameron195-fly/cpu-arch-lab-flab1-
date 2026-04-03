#include <iostream>
#include <vector>
#include <chrono>
#include <iomanip>
#include <cmath>
#include <windows.h>
using namespace std;

// 第一题
// 逐列访问 (使用一维数组映射二维)
vector<double> matrix_vec_dot(const vector<double>& matrix, const vector<double>& vec, int n) {
    vector<double> res(n, 0.0);
    for(int j = 0; j < n; ++j){
        for(int i = 0; i < n; ++i){
            res[j] += matrix[i * n + j] * vec[i];
        }
    }
    return res;
}

// cache优化 (使用一维数组映射二维)
vector<double> op_matrix_vec_dot(const vector<double>& matrix, const vector<double>& vec, int n) {
    vector<double> res(n, 0.0); 
    for (int i = 0; i < n; ++i) {
        double v_i = vec[i]; 
        for (int j = 0; j < n; ++j) {
            res[j] += matrix[i * n + j] * v_i; 
        }
    }
    return res;
}

// 第二题
// 逐个累加
double count_sum(vector<double>&vec){
    double sum=0;
    for(int i=0;i<vec.size();++i){
        sum+=vec[i];
    }
    return sum;
}

// 两路链式累加 (超标量优化)
double count_sum_two_way(vector<double>& vec) {
    double sum1 = 0, sum2 = 0;
    int n = vec.size();
    for (int i = 0; i < n - 1; i += 2) {
        sum1 += vec[i];
        sum2 += vec[i + 1];
    }
    if (n % 2 != 0) sum1 += vec[n - 1];
    return sum1 + sum2;
}

// 递归求和
double sum_recursive_iterative(vector<double>&vec){
    int n=vec.size();
    while(n>1){
        int half=n/2;
        for(int i=0;i<half;++i){
            vec[i]=vec[i]+vec[i+half];
        }
        if(n%2!=0){
            vec[0]+=vec[n-1];
        }
        n=half;
    }
    return vec[0];
}

// 检查向量结果是否一致
bool check_vec_correctness(const vector<double>& v1, const vector<double>& v2) {
    if(v1.size() != v2.size()) return false;
    for(size_t i = 0; i < v1.size(); ++i) {
        if(abs(v1[i] - v2[i]) > 1e-5) return false;
    }
    return true;
}

void test_matrix_vector_dot(int n, int repeats) {
    cout << "---------------------------------------" << endl;
    cout << "测试矩阵列与向量内积|矩阵规模 N = " << n << " |重复次数 = " << repeats << endl;
    
    vector<double> matrix(n * n, 1.0);
    vector<double> vec(n, 2.0);
    
    auto start1 = chrono::high_resolution_clock::now();
    vector<double> res1;
    for(int r = 0; r < repeats; ++r) {
        res1 = matrix_vec_dot(matrix, vec, n);
    }
    auto end1 = chrono::high_resolution_clock::now();
    chrono::duration<double, milli> time1 = end1 - start1;
    
    auto start2 = chrono::high_resolution_clock::now();
    vector<double> res2;
    for(int r = 0; r < repeats; ++r) {
        res2 = op_matrix_vec_dot(matrix, vec, n);
    }
    auto end2 = chrono::high_resolution_clock::now();
    chrono::duration<double, milli> time2 = end2 - start2;
    
    if(check_vec_correctness(res1, res2)) {
        cout << "校验通过，两种算法结果一致。" << endl;
    } else {
        cout << "校验失败，算法结果不一致！" << endl;
    }

    cout << "平凡算法总耗时 : " << fixed << setprecision(3) << time1.count() << " ms\n";
    cout << "Cache优化总耗时: " << fixed << setprecision(3) << time2.count() << " ms\n";
    cout << "性能提升倍数   : " << time1.count() / time2.count() << " x\n";

    volatile double dummy = res1[0] + res2[0];
}

void test_vector_sum(int n, int repeats) {
    cout << "---------------------------------------" << endl;
    cout << "测试向量求和|向量规模 N = " << n << " |重复次数 = " << repeats << endl;
    
    vector<double> vec(n, 1.5);
    double final_total = 0; // 用于防止循环被完全消除

    // 1. 逐个累加 (平凡)
    auto start1 = chrono::high_resolution_clock::now();
    double sum1 = 0;
    for(int r = 0; r < repeats; ++r) {
        sum1 = count_sum(vec);
        // 强制编译器认为 sum1 会被内存使用，防止跳过循环
        #ifdef __GNUC__
        asm volatile("" : "+m" (sum1)); 
        #endif
        final_total += sum1;
    }
    auto end1 = chrono::high_resolution_clock::now();
    chrono::duration<double, micro> time1 = end1 - start1;

    // 2. 两路链式累加 (超标量)
    auto start2 = chrono::high_resolution_clock::now();
    double sum2 = 0;
    for(int r = 0; r < repeats; ++r) {
        sum2 = count_sum_two_way(vec);
        #ifdef __GNUC__
        asm volatile("" : "+m" (sum2));
        #endif
        final_total += sum2;
    }
    auto end2 = chrono::high_resolution_clock::now();
    chrono::duration<double, micro> time2 = end2 - start2;

    // 3. 递归迭代计时部分
    // 先测纯拷贝的耗时
    auto copy_start = chrono::high_resolution_clock::now();
    for(int r = 0; r < repeats; ++r) {
        vector<double> temp_vec = vec; 
        #ifdef __GNUC__
        asm volatile("" : "+m" (temp_vec[0]));
        #endif
    }
    auto copy_end = chrono::high_resolution_clock::now();
    chrono::duration<double, micro> copy_time = copy_end - copy_start;

    // 测“拷贝 + 算法”的总耗时
    auto start3 = chrono::high_resolution_clock::now();
    double sum3 = 0;
    for(int r = 0; r < repeats; ++r) {
        vector<double> temp_vec = vec; 
        sum3 = sum_recursive_iterative(temp_vec);
        #ifdef __GNUC__
        asm volatile("" : "+m" (sum3));
        #endif
        final_total += sum3;
    }
    auto end3 = chrono::high_resolution_clock::now();
    chrono::duration<double, micro> time3 = end3 - start3;
    double pure_algo_time = time3.count() - copy_time.count();

    if(abs(sum1 - sum2) < 1e-5 && abs(sum1 - sum3) < 1e-5) {
        cout << "校验通过, 三种算法结果一致。" << endl;
    } else {
        cout << "校验失败, 算法结果不一致！" << endl;
    }

    cout << "逐个累加(平凡)总耗时: " << fixed << setprecision(3) << time1.count() / 1000.0 << " ms\n";
    cout << "两路链式(超标量)耗时: " << fixed << setprecision(3) << time2.count() / 1000.0 << " ms\n";
    cout << "递归迭代耗时: " << fixed << setprecision(3) << (pure_algo_time > 0 ? pure_algo_time / 1000.0 : 0.0) << " ms \n";
    
    // 强制使用 final_total 防止整个函数被优化
    if(final_total == 0) cout << " "; 
}

int main() {
    SetConsoleOutputCP(65001);

    test_matrix_vector_dot(512, 5000);
    test_matrix_vector_dot(2048, 1000);
    test_matrix_vector_dot(8192, 10);

    test_vector_sum(100000, 10000);
    test_vector_sum(2000000, 1000);
    test_vector_sum(20000000, 100);

    return 0;
}