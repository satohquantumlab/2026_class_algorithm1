/*
 * sort_fixed.c -- sort.c にコメントを足した版（動作は sort.c と同じ）
 *
 * アルゴリズム第 1 第 9 回「整列 1：選択法，挿入法」
 * 単純な整列 4 つ（どれも O(n^2)）。石畑『アルゴリズムとデータ構造』§3.1 の Pascal プログラムを C に直したもの
 *   simple_sort    ... プログラム 3.1.1（単純なソート）
 *   bubble_sort    ... バブルソート（教科書は名前だけ。講義スライド s11）
 *   selection_sort ... プログラム 3.1.4（選択法）
 *   insertion_sort ... プログラム 3.1.7（挿入法）。ただし書き方が違う（関数のコメントを参照）
 *
 * 元のファイル sort.c からの変更点
 *   1. コメントを追加した
 *   2. main に、コメントにした呼出し「// selection_sort(array);」を 1 行足した（元は bubble と insertion の 2 行だけ）
 *   コンパイルされる部分は sort.c と同じで、実行結果も同じ
 *
 * コンパイルと実行（Ubuntu 24.04 / gcc 13.3 で確認。-std=c11 / -std=c2x とも警告 0）
 *   gcc -std=c11 -Wall -Wextra -Wpedantic sort_fixed.c
 *   ./a.out        入力は無い。0〜9 を並べ替えた配列を整列し、前後の配列と、かかった時間を表示する
 *
 * 教科書（Pascal）との対応
 *   教科書の a[1]〜a[n] は、ここでは array[0]〜array[SIZE-1]（添字が 1 つずれる。n は SIZE）。
 *   swap(i, j) は添字でなく、要素へのポインタを受け取る。
 */

#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// 時間計測をする際には大きな数値にしてください。
// （10000、20000、40000 と 2 倍ずつにすると、時間はおよそ 4 倍ずつになる。そのときは main の print(array); を 2 つともコメントにする）
#define SIZE 10

// a と b が指す要素を入れ替える（プログラム 3.1.2）。代入は 3 回
void swap(int* a, int* b) {
    int tmp = *a;
    *a = *b;
    *b = tmp;
}

// 単純なソート（プログラム 3.1.1）
// 内側の for が終わると、array[i]〜array[SIZE-1] の最小値が array[i] に来る。
// 比較は入力によらず n(n-1)/2 回。交換は 0 回（昇順の入力）から n(n-1)/2 回（降順の入力）
void simple_sort(int* array) {
    for (int i = 0; i < SIZE - 1; i++) {
        for (int j = i + 1; j < SIZE; j++) {
            if (array[i] > array[j]) {
                swap(&array[i], &array[j]);
            }
        }
    }
}

// バブルソート
// 右端から左へ、隣どうしを比べて、逆順なら交換する。1 回の走査で、残りの最小値が array[i] まで運ばれる。
// 比較は n(n-1)/2 回
void bubble_sort(int* array) {
    for (int i = 0; i < SIZE - 1; i++) {
        for (int j = SIZE - 1; j > i; j--) {
            if (array[j - 1] > array[j]) {
                swap(&array[j - 1], &array[j]);
            }
        }
    }
}

// 選択法（プログラム 3.1.4）
// 内側の for では最小値の場所 min_pos を覚えるだけで、交換は外側のループ 1 回につき 1 回。
// 比較は n(n-1)/2 回、交換は n-1 回（i と min_pos が同じときも呼ぶ）
void selection_sort(int* array) {
    for (int i = 0; i < SIZE - 1; i++) {
        int min_pos = i;
        for (int j = i + 1; j < SIZE; j++) {
            if (array[j] < array[min_pos]) {
                min_pos = j;
            }
        }
        swap(&array[i], &array[min_pos]);
    }
}

// 挿入法（プログラム 3.1.7 に当たる）
// array[0]〜array[i-1] が整列済みのとき、array[i] を正しい位置まで左へ運ぶ。
// 教科書は、挿入する値を w に取っておき、大きい要素を 1 つずつ右へずらしてから w を入れる（番兵 a[0] を使う）。
// ここでは、隣どうしの交換を繰り返して同じ結果にしている。番兵は使わず、j >= 0 を毎回調べる。
// 各 i の終了時の配列は教科書のプログラムと同じ。交換の回数は、入力の中で順序が逆になっている組の数
void insertion_sort(int* array) {
    for (int i = 1; i < SIZE; i++) {
        for (int j = i - 1; j >= 0; j--) {
            if (array[j] <= array[j + 1]) break;   // 左隣が大きくなければ、そこが入る位置
            swap(&array[j], &array[j + 1]);
        }
    }
}

// 配列の全要素を 1 行に表示する
void print(int* array) {
    for (int i = 0; i < SIZE; i++) {
        printf("%d ", array[i]);
    }
    printf("\n");
}

// 配列をでたらめな順に並べ替える。
// i は「まだ決まっていない要素の個数」。その中から 1 つ（j 番）を選び、末尾（i-1 番）と入れ替える。
// srand を呼んでいないので、実行のたびに同じ並びになる
void shuffle(int* array, int length) {
    int i = length;
    while (i > 1) {
        int j = rand() % i--;            // j は 0 以上 i-1 以下。i は、この行の後で 1 減っている
        swap(&array[i], &array[j]);
    }
}

int main() {
    int array[SIZE];
    for (int i = 0; i < SIZE; i++) {
        array[i] = i;
    }
    shuffle(array, SIZE);

    printf("Before: ");
    print(array);

    double start_clock = (double)clock();

    // 下の 4 行のうち 1 行だけを有効にする（ほかの方法を試すときは、コメントを付け替える）
    simple_sort(array);
    // bubble_sort(array);
    // selection_sort(array);
    // insertion_sort(array);

    double end_clock = (double)clock();
    // clock() は、プログラムが使った CPU 時間。SIZE が 10 では短すぎて、ほぼ 0 になる
    printf("Time  : %.8lf s\n", (end_clock - start_clock) / CLOCKS_PER_SEC);

    printf("After : ");
    print(array);

    return 0;
}

// 実行結果
// Before: 9 8 4 2 0 6 5 1 7 3
// Time  : 0.00000100 s
// After : 0 1 2 3 4 5 6 7 8 9
