/*
 * sort_fixed.c -- sort.c にコメントを足した版（動作は sort.c と同じ）
 *
 * アルゴリズム第 1 第 10 回「整列 2：シェルソート，クイックソート」
 * 石畑『アルゴリズムとデータ構造』§3.2・§3.3 の Pascal プログラムを C に直したもの
 *   shell_sort ... プログラム 3.2.2（シェルソート）。ただし書き方が違う（関数のコメントを参照）
 *   quick      ... プログラム 3.3.5（クイックソート 改良版）の手続き sort
 *   quick_sort ... プログラム 3.3.5 の本体（sort(1, n) の呼出し）
 *   単純版（プログラム 3.3.4）の C は、このファイルには無い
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
 *   swap(i, j) は添字でなく、要素へのポインタを受け取る。
 */

#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// 時間計測をする際には大きな数値にしてください。
// （100000、1000000 と 10 倍にすると、時間はおよそ 11〜15 倍になる。そのときは main の print(array); を 2 つともコメントにする）
// 上限の目安は 1000000。配列を main の中（スタック）に置いているので、これより大きくすると異常終了することがある
// （int が 4 バイトなら 1000000 個で約 4 MB。スタックの大きさの標準は、Linux で 8 MB。Windows では 1〜2 MB なので、
//   Windows でそのまま動かす場合は 100000 までにする）
#define SIZE 10

// a と b が指す要素を入れ替える（プログラム 3.1.2）。代入は 3 回
void swap(int* a, int* b) {
    int tmp = *a;
    *a = *b;
    *b = tmp;
}

// シェルソート（プログラム 3.2.2）
// 刻み幅 h を 1, 4, 13, 40, ...（h = 3h + 1）と SIZE 以上になるまで増やし、3 で割りながら使う。
// SIZE が 10 なら、作るのは 1 → 4 → 13、使うのは 4 → 1（13 は使わない）。最後は必ず h = 1（通常の挿入法）。
// 各 h について、h 個おきの要素だけを挿入法で整列する。
//
// 教科書との違い: 教科書は、挿入する値を変数 w に取り出し、大きい要素を h ずつ右へずらして、空いた場所に w を入れる。
// ここでは、h だけ離れた要素どうしの交換を繰り返して、同じ位置まで運ぶ。各 h の処理が終わった時点の配列は、教科書と同じ。
// 交換 1 回は代入 3 回なので、代入の回数は教科書の方法より多い。
// 教科書の「if j <= 0 then goto 1」（左端を越えたら抜ける）は、内側の for の条件 j >= 0 に当たる。番兵は使わない。
//
// 計算量: この刻み幅では、最悪 O(n^(3/2))。乱数列での実測は、およそ n^1.25 に比例する（証明された値ではない）
void shell_sort(int* array) {
    int h = 1;
    while (h < SIZE) {
        h = 3 * h + 1;
    }
    while (h > 1) {
        h /= 3;
        for (int i = h; i < SIZE; i++) {
            // array[i] を、h 個おきの列（…, i - 2h, i - h, i）の正しい位置まで左へ運ぶ
            for (int j = i - h; j >= 0; j -= h) {
                if (array[j] > array[j + h]) {
                    swap(&array[j], &array[j + h]);
                } else {
                    break;  // 左の要素の方が小さい（か等しい）。この列の中では、ここが正しい位置
                }
            }
        }
    }
}

// クイックソート 改良版（プログラム 3.3.5）の手続き sort。array[left]〜array[right] を整列する
// 1. 中央の要素の値を基準値 pivot にする（値を変数に写す。要素は動かさない）
// 2. 左から i、右から j を進める。i は pivot 以上の要素で、j は pivot 以下の要素で止まる。
//    止まった 2 つを交換して、i と j を 1 つずつ内側へ進める。i > j になったら分割は終わり
// 3. array[left]〜array[j] と array[i]〜array[right] を、それぞれ同じ方法で整列する（再帰）
//
// 2 つの while に、配列の端の検査（i <= right、j >= left）が無い理由:
//   i は、基準値そのものか、交換で右側へ移った要素（基準値以上）に必ず突き当たる。j も同じ（基準値が番兵として働く）。
//   比較を「<=」「>=」に変えると、この保証が無くなり、配列の外を読む。
// i と j が同じ位置で止まったとき（その要素は基準値と等しい）は、同じ要素どうしの交換になり、配列は変わらない。
//   その後 i と j がすれ違い、この要素は、どちらの再帰にも含まれない（すでに正しい位置にある）。
//
// 計算量: 比較の回数は、平均でおよそ 1.39 n log2 n。最悪（毎回、基準値が区間の最大か最小になる場合）は O(n^2)。
// 再帰の深さは、平均で O(log n)、最悪で O(n)。
// (left + right) / 2 は、left + right が int の範囲を超えるほど大きい配列ではあふれる（このプログラムの SIZE では起こらない）
void quick(int* array, int left, int right) {
    if (left >= right) {
        return;  // 要素が 1 個以下。何もしない（再帰の終点）
    }

    int pivot = array[(left + right) / 2];
    int i = left;
    int j = right;
    do {
        while (array[i] < pivot) {
            i++;
        }
        while (array[j] > pivot) {
            j--;
        }
        if (i <= j) {
            swap(&array[i], &array[j]);
            i++;
            j--;
        }
    } while (i <= j);
    // ここで j < i。array[left]〜array[j] は pivot 以下、array[i]〜array[right] は pivot 以上
    quick(array, left, j);
    quick(array, i, right);
}

// 配列全体を整列する（教科書の sort(1, n) に当たる）
void quick_sort(int* array) { quick(array, 0, SIZE - 1); }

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
    // shell_sort(array);
    quick_sort(array);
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
