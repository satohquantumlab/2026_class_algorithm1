/*
 * sort_fixed.c -- sort.c にコメントを足した版（動作は sort.c と同じ）
 *
 * アルゴリズム第 1 第 11 回「整列 3：ヒープソート，マージソート」
 * 石畑『アルゴリズムとデータ構造』§3.4・§3.5 の Pascal プログラムを C に直したもの
 *   down_heap  ... プログラム 3.4.8（ヒープソート 完成版）の中の手続き downheap（値を退避する版）
 *   heap_sort  ... プログラム 3.4.8 の本体（ヒープの生成 → 最大値の取出しの繰返し）
 *   merge      ... プログラム 3.5.5（単純マージソート）の手続き mergeseqs。1 回の呼出しで、配列全体を 1 段ぶんマージする
 *   merge_sort ... プログラム 3.5.5 の本体
 *   2 本の列のマージだけを取り出したプログラム 3.5.2・3.5.3（番兵つき）の C は、このファイルには無い
 *
 * 元のファイル sort.c からの変更点
 *   コメントを追加しただけ。コンパイルされる部分は sort.c と同じで、実行結果も同じ
 *
 * コンパイルと実行（Ubuntu 24.04 / gcc 13.3 で確認。-std=c11 / -std=c2x とも警告 0）
 *   gcc -std=c11 -Wall -Wextra -Wpedantic sort_fixed.c
 *   ./a.out        入力は無い。0〜9 を並べ替えた配列を整列し、前後の配列と、かかった時間を表示する
 *
 * 教科書（Pascal）との対応
 *   教科書の a[1]〜a[n] は、ここでは array[0]〜array[SIZE-1]（添字が 1 つずれる。n は SIZE）。
 *   そのため、ヒープの親子の添字も変わる: 教科書は a[k] の子が a[2k] と a[2k+1]、ここでは array[k] の子が array[2k+1] と array[2k+2]。
 *   swap(i, j) は添字でなく、要素へのポインタを受け取る。
 */

#include <assert.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// 時間計測をする際には大きな数値にしてください。
// （100000 にすると、どちらの方法も 0.01〜0.02 秒程度。そのときは main の print(array); を 2 つともコメントにする）
// 上限の目安は 100000。配列を関数の中（スタック）に置いているので、大きくしすぎると異常終了する。
// merge_sort は、main の array のほかに、同じ大きさの作業用の配列 b もスタックに置く（合わせて SIZE の 2 倍）。
// （int が 4 バイトなら 100000 個 × 2 で約 0.8 MB。スタックの大きさの標準は、Linux で 8 MB、Windows で 1〜2 MB。
//   スタックが 8 MB の環境では、merge_sort は 1000000 まで動き、2000000 で異常終了した。heap_sort は 2000000 でも動いた）
#define SIZE 10

// a と b が指す要素を入れ替える（プログラム 3.1.2）。代入は 3 回
void swap(int* a, int* b) {
    int tmp = *a;
    *a = *b;
    *b = tmp;
}

// 小さい方を返すマクロ。引数を 2 回評価するので、i++ のような式を渡してはいけない（このファイルでは渡していない）
#define min(a, b) (((a) < (b)) ? (a) : (b))

// プログラム 3.4.8 の手続き downheap。array[k] を、ヒープ array[0]〜array[r] の中の正しい位置まで下げる
// 前提: array[k] の左右の子を根とする部分木は、どちらもすでにヒープになっている（崩れているのは k とその子の間だけ）
// r は「ヒープの最後の要素の添字」（教科書の r は要素の個数。添字が 0 から始まるので、値は 1 小さい）
//
// 親と子を交換する代わりに、最初に array[k] の値を v に退避し、大きい方の子を 1 段ずつ上へ移し、最後に v を書き戻す。
// t 段下がるときの代入は、交換（1 回 3 代入）を繰り返す 3t 回から、t + 2 回に減る（スライドのプログラム 3.4.4 は交換版）。
// 計算量: 下がる段数は木の高さ以下なので O(log n)
void down_heap(int* array, int k, int r) {
    int v = array[k];
    while (true) {
        int j = k + k + 1;  // 左の子の添字（教科書の 2 * k に当たる）
        if (j > r) {
            break;  // 子が無い（k は葉）
        }
        if (j != r && array[j + 1] > array[j]) {  // 右の子があり（j != r）、右の方が大きければ、右の子を選ぶ
            j++;
        }
        if (v >= array[j]) {
            break;  // 退避した値が、大きい方の子以上。ここが正しい位置
        }
        array[k] = array[j];  // 大きい方の子を、親の位置へ上げる
        k = j;
    }
    array[k] = v;
}

// ヒープソート（プログラム 3.4.8 の本体）
// 1. ヒープの生成: 添字の大きい方から順に down_heap を呼ぶ。終わると、array[0] が最大値になる
//    教科書は、子を持つ最後の頂点（n div 2）から始める。ここでは最後の要素（葉）から始めている。
//    葉では down_heap が何もせずに戻るので、結果は同じ（呼出しが約 n/2 回多いだけ）。
// 2. 最大値の取出し: 根 array[0] と末尾 array[i] を交換し（最大値が array[i] に確定する）、
//    残りの array[0]〜array[i-1] を down_heap で直す。i を SIZE-1 から 1 まで減らしながら繰り返す
//
// 計算量: ヒープの生成は O(n)、取出しは 1 回 O(log n) を n-1 回。全体で、どんな入力でも O(n log n)。
// 作業用の配列は使わない。安定ではない（同じ値の要素の順序が、入力と変わることがある）
void heap_sort(int* array) {
    for (int i = SIZE - 1; i >= 0; i--) {
        down_heap(array, i, SIZE - 1);
    }
    for (int i = SIZE - 1; i > 0; i--) {
        swap(&array[0], &array[i]);
        down_heap(array, 0, i - 1);
    }
}

// プログラム 3.5.5 の手続き mergeseqs。from の中の、長さ length の整列済みの列を 2 本ずつマージして、into へ書く
// （1 回の呼出しで、配列全体を 1 段ぶん処理する。できる列の長さは 2 * length）
// 最後の組は、配列の端で短くなることがある（i_end・j_end を SIZE で打ち切る）。
// 相手の列が無い場合（start + length が SIZE 以上）は、j が j_end 以上になるので比較をせず、残りを into へ写すだけになる。
//
// 番兵は使わない（プログラム 3.5.2 と同じ形: 両方に残りがある間だけ比べ、片方が尽きたら残りを写す）。
// from[i] <= from[j] の等号により、同じ値のときは左の列から取る。同じ値の要素の順序が入力のまま保たれる（安定）
void merge(int* from, int* into, int length) {
    int start = 0;
    while (start < SIZE) {
        int i = start;  // 左の列の先頭
        int j = start + length;  // 右の列の先頭
        int k = start;  // 書き込む位置
        int i_end = min(start + length, SIZE);
        int j_end = min(start + length + length, SIZE);
        while (i < i_end && j < j_end) {
            if (from[i] <= from[j]) {
                into[k++] = from[i++];
            } else {
                into[k++] = from[j++];
            }
        }
        while (i < i_end) {  // 左の列の残りを写す（下の while とは、どちらか一方だけが実行される）
            into[k++] = from[i++];
        }
        while (j < j_end) {  // 右の列の残りを写す
            into[k++] = from[j++];
        }
        start += length + length;
    }
}

// 単純マージソート（プログラム 3.5.5 の本体）。列の長さを 1, 2, 4, 8, ... と 2 倍にしながら、下から順にマージする
// a → b、b → a の 2 回を 1 組にする（length は 1 組で 4 倍）。こうすると、結果は必ず a に戻る。
// 最後の組で、2 回目のマージの長さ 2 * length が SIZE 以上になったときは、マージする相手が無く、b を a へ写すだけになる。
// SIZE が 10 なら、merge(a, b, 1)、merge(b, a, 2)、merge(a, b, 4)、merge(b, a, 8) の 4 回
//
// 計算量: 段の数は log2 SIZE の切上げ（それを偶数に切り上げた回数だけ merge を呼ぶ）。どの段でも全要素を写すので、
// 入力の並びによらず O(n log n)。比較の回数は多くても n × (log2 n の切上げ)。
// 作業用の配列 b（SIZE 個）が要る。b は関数の中（スタック）に置いている（SIZE の上限は、上の #define のコメントを参照）
void merge_sort(int* a) {
    int b[SIZE];
    int length = 1;
    while (length < SIZE) {
        merge(a, b, length);
        merge(b, a, 2 * length);
        length *= 4;
    }
}

void print(int* array) {
    for (int i = 0; i < SIZE; i++) {
        printf("%d ", array[i]);
    }
    printf("\n");
}

// 配列をでたらめな順に並べ替える。
// srand を呼んでいないので、rand の列は毎回同じで、実行するたびに同じ並びになる。
// SIZE が RAND_MAX（処理系によっては 32767）より大きいと、rand() % i は 0〜i-1 の全部の値を取れず、並びが偏る
void shuffle(int* array, int length) {
    int i = length;
    while (i > 1) {
        int j = rand() % i--;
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

    // 下の 2 行のうち、コメントでない方が実行される。入れ替えて、2 つの方法を比べる
    // clock() は、プログラムが使った CPU 時間を返す。SIZE が 10 では短すぎて、0 に近い値になる
    double start_clock = (double)clock();
    // heap_sort(array);
    merge_sort(array);
    double end_clock = (double)clock();
    printf("Time  : %.8lf s\n", (end_clock - start_clock) / CLOCKS_PER_SEC);

    printf("After : ");
    print(array);

    return 0;
}

// 実行結果
// Before: 9 8 4 2 0 6 5 1 7 3
// Time  : 0.00000100 s
// After : 0 1 2 3 4 5 6 7 8 9
