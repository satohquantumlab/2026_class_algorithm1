// アルゴリズム第1 第12回（整列4：ビンソート，基底法）  12/sort_fixed.c
// 12/sort.c にコメントを足した版（2026-12-27）。コンパイルされる部分は sort.c と同じ。
// スライド s25 のコードと同じ。count_sort はプログラム 3.6.1、bin_sort はプログラム 3.6.2 の C 版。
//
// [注 1] 作業用の配列（count_sort の b、bin_sort の next と b）は関数の中に置かれ、スタックを使う。
//        SIZE を大きくしすぎると実行時に落ちる。スタックが 8 MB の Linux（gcc 13.3）で試した範囲では、
//        count_sort は SIZE = 1000000 まで動き、2000000 で落ちた。bin_sort は 500000 まで動き、1000000 で落ちた。
// [注 2] 要素は 0 以上 M 未満の整数に限る。範囲の外の値は検査していない（配列の外を読み書きする）。
// [注 3] Pascal（スライド s10・s14）との違い: 添字が 0 始まり。count_sort は --count[a[i]] と先に減らしてから置く。
//        bin_sort はリストの終わりを -1 で表す（位置 0 を要素に使うため）。どちらも後ろから置くので安定。
// [注 4] 基底法（算法 3.6.3）の C 版は、このファイルには無い。

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

// 時間計測をする際には大きな数値にしてください。
#define SIZE 10
#define M 5

// 配列の要素は [0, m-1] の範囲とします。
void count_sort(int* a) {
    int count[M + 1] = {0};
    for (int i = 0; i < SIZE; i++) {
        count[a[i]]++;
    }

    for (int i = 0; i < M; i++) {
        count[i + 1] += count[i];
    }

    int b[SIZE];
    for (int i = SIZE - 1; i >= 0; i--) {
        int j = --count[a[i]];
        b[j] = a[i];
    }

    for (int i = 0; i < SIZE; i++) {
        a[i] = b[i];
    }
}

// 配列の要素は [0, m-1] の範囲とします。
void bin_sort(int* a) {
    int head[M];
    for (int i = 0; i < M; i++) {
        head[i] = -1;
    }

    int next[SIZE];
    for (int i = SIZE - 1; i >= 0; i--) {
        int value = a[i];
        next[i] = head[value];
        head[value] = i;
    }

    int b[SIZE];
    int i = 0;
    for (int j = 0; j < M; j++) {
        int p = head[j];
        while (p != -1) {
            b[i++] = a[p];
            p = next[p];
        }
    }

    for (int i = 0; i < SIZE; i++) {
        a[i] = b[i];
    }
}

void print(int* array) {
    for (int i = 0; i < SIZE; i++) {
        printf("%d ", array[i]);
    }
    printf("\n");
}

int main() {
    int array[SIZE];
    for (int i = 0; i < SIZE; i++) {
        array[i] = rand() % M;
    }

    printf("Before: ");
    print(array);

    double start_clock = (double)clock();

    count_sort(array);
    // bin_sort(array);

    double end_clock = (double)clock();
    printf("Time  : %.8lf s\n", (end_clock - start_clock) / CLOCKS_PER_SEC);

    printf("After : ");
    print(array);

    return 0;
}

// [注 5] 下の「実行結果」は 7, 8, 9 を含むので、M = 10 で実行したときのもの（別の処理系）。
//        このファイルのまま（SIZE = 10、M = 5）を Linux の gcc 13.3 で実行すると、次のようになる（Time は環境による）。
//          Before: 3 1 2 0 3 0 1 2 4 1
//          After : 0 0 1 1 1 2 2 3 3 4

// 実行結果
// Before: 1 7 4 0 9 4 8 8 2 4
// Time : 0.00000000 s
// After : 0 1 2 4 4 4 7 8 8 9
