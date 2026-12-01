/*
 * hash_fixed.c -- hash.c の修正版
 *
 * アルゴリズム第 1 第 8 回「探索 4：多分木，ハッシュ法」
 * ハッシュ法（開番地法・線形走査法）で表現した表への挿入と探索
 * （石畑『アルゴリズムとデータ構造』§2.7 の Pascal プログラムを C に直したもの）
 *   insert ... プログラム 2.7.5（hash(key) の位置から順に、空いている場所を探して入れる）
 *   search ... プログラム 2.7.6（hash(target) の位置から順に調べ、見つかるか、使用中でない場所に着いたら止まる）
 *   print  ... 原著には無い（表の全要素を表示する）
 *
 * 元のファイル hash.c からの変更点
 *   1. insert: assert(table->length < SIZE) を assert(table->length < SIZE - 1) にした
 *      （空きを 1 か所残す。教科書プログラム 2.7.5 の「if n >= m - 1 then error」に当たる。
 *        元は満杯（10 件）まで入り、満杯の表で、表に無いキーを search すると while が止まらない）
 *   2. print: 空いている場所の value（NULL）を %s にそのまま渡さない
 *      （NULL を %s に渡した結果は C の規格では未定義。表示は元と同じ "(null)" にしてある）
 *   3. hash_func: assert(i > 0) を追加した
 *      （i = 0 は 0 で割った値を int に直すことになり、結果は未定義。負の i は負の添字になり、表の外を読み書きする。
 *        キーは 1 以上の整数とする）
 *   4. コメントを追加した（動作は 1.〜3. 以外変えていない。main の実行結果は元と同じ）
 *   講義スライド（第 8 回 s32）のコードには 1. だけを載せてある。2.・3. はこのファイルだけの変更
 *
 * コンパイルと実行（Ubuntu 24.04 / gcc 13.3 で確認。-std=c11 / -std=c2x とも警告 0、
 *                    AddressSanitizer・UndefinedBehaviorSanitizer・LeakSanitizer・valgrind で異常なし）
 *   gcc -std=c11 -Wall -Wextra -Wpedantic hash_fixed.c
 *   ./a.out        入力は無い。キー 1, 2, 3, 4 を挿入して表を表示し、3 と 5 を探索する
 *
 * 教科書（Pascal）との対応
 *   m（表の大きさ）は SIZE = 10、n（入っている件数）は table->length。
 *   mark : (free, used, deleted) は enum の FREE、USED、DELETED。DELETED は削除のための印で、このプログラムでは使わない。
 *   削除は実装していない。削除した場所を FREE に戻すと、その先へ押し出されたレコードが search で見つからなくなる
 *   （教科書 §2.7(g)。削除するなら DELETED の印を付け、search はそこで止まらずに先へ進む）。
 *   error は assert、探索の結果（found と pos）は、見つかったレコードへのポインタ（無ければ NULL）で返す。
 */

#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SIZE 10

typedef struct {
    int key;
    char* value;
    enum {
        FREE,
        USED,
        DELETED,
    } mark;
} record;

typedef struct {
    int length;
    record records[SIZE];
} hash_table;

// 簡単なハッシュ関数
// あえて衝突するようにしている悪いアルゴリズムです。
// キー 1, 2, 4, 5 の値はどれも 0、キー 3 の値は 6 になります。キーは 1 以上の整数とします。
int hash_func(int i) {
    assert(i > 0);
    double m = (3.14 / i) * 10000;
    return (int)m % SIZE;
}

// (key, value) を表に入れます。同じキーがすでにあると assert で止まります。
void insert(hash_table* table, int key, char* value) {
    // 空きを 1 か所残します（満杯にすると、表に無いキーの search が止まらなくなります）。
    assert(table->length < SIZE - 1);

    int h = hash_func(key);
    printf("hash(%d) = %d\n", key, h);
    while (table->records[h].mark == USED) {
        assert(key != table->records[h].key);
        h = (h + 1) % SIZE;  // 衝突したら、次の位置へ（線形走査法）。末尾の次は先頭に戻ります。
    }
    record rec = {key, value, USED};
    table->records[h] = rec;
    table->length++;
}

// target と一致する record を探索し
// 見つかった場合はそのポインタを返します。
// 見つからなかった場合は NULL を返します。
record* search(hash_table* table, int target) {
    int pos = hash_func(target);
    while (table->records[pos].mark == USED &&
           target != table->records[pos].key) {
        pos = (pos + 1) % SIZE;
    }
    if (table->records[pos].mark == USED) {
        return &table->records[pos];
    }
    return NULL;
}

// 表の全要素を {キー, 値, mark} の形で表示します。mark は 0 が FREE、1 が USED です。
void print(hash_table* table) {
    printf("TABLE:\n");
    for (int i = 0; i < SIZE; i++) {
        const char* value = table->records[i].value;
        printf("  {%d, %s, %d}\n", table->records[i].key,
               value ? value : "(null)", table->records[i].mark);
    }
}

int main() {
    hash_table table = {0};
    insert(&table, 1, "AA");
    insert(&table, 2, "BB");
    insert(&table, 3, "CC");
    insert(&table, 4, "DD");
    print(&table);

    int target = 3;
    record* rec = search(&table, target);
    if (rec) {
        printf("%d is %s\n", target, rec->value);
    } else {
        printf("%d is NULL\n", target);
    }

    target = 5;
    rec = search(&table, target);
    if (rec) {
        printf("%d is %s\n", target, rec->value);
    } else {
        printf("%d is NULL\n", target);
    }

    return 0;
}

// 実行結果
// hash(1) = 0
// hash(2) = 0
// hash(3) = 6
// hash(4) = 0
// TABLE:
//   {1, AA, 1}
//   {2, BB, 1}
//   {4, DD, 1}
//   {0, (null), 0}
//   {0, (null), 0}
//   {0, (null), 0}
//   {3, CC, 1}
//   {0, (null), 0}
//   {0, (null), 0}
//   {0, (null), 0}
// 3 is CC
// 5 is NULL
