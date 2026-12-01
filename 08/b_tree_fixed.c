/*
 * b_tree_fixed.c -- b_tree.c の修正版
 *
 * アルゴリズム第 1 第 8 回「探索 4：多分木，ハッシュ法」
 * B 木で表現した表の探索と挿入
 * （石畑『アルゴリズムとデータ構造』§2.6 の Pascal プログラムを C に直したもの）
 *   locate         ... プログラム 2.6.4（内点の中で、どの子へ降りるかを 2 分探索で決める）
 *   search         ... プログラム 2.6.3（根から葉まで locate で降り、葉で 1 回だけキーを比べる）
 *   insert         ... プログラム 2.6.6 の insertsub（葉まで降りて新しい葉を作り、戻りながら親に枝を足す。満杯なら頂点を分割する）
 *   insert_to_root ... プログラム 2.6.6 の insert（木が空のとき、根が分割されたときの処理）
 *   print, shuffle ... 原著には無い（木の表示と、入力の並べ替え）
 *   clear          ... 原著には無い後始末（全頂点を解放）。この版で追加
 *
 * 元のファイル b_tree.c からの変更点
 *   1. insert_to_root の末尾に free(secondary) を追加した
 *      （元は呼び出しのたびに malloc した pair を解放せずに残す。main の 15 件の挿入で 14 個・224 バイト）
 *   2. clear を追加し、main の最後で全頂点を解放する（元は解放せずに終了する。20 頂点・1,920 バイト）
 *   3. init_internal_node、init_external_node、insert_to_root: malloc の失敗（NULL）を assert で止める
 *      （元は検査せず NULL を書きに行く）
 *   4. init_external_node と insert: strcpy を snprintf にして value[32] からのあふれを防ぐ
 *      （元は 32 文字以上の value で壊れる）
 *   5. コメントを追加した（動作は 1.〜4. 以外変えていない。main の実行結果は元と同じ）
 *   講義スライド（第 8 回 s16〜s18）のコードには 1. だけを載せてある。2.〜4. はこのファイルだけの変更
 *
 * コンパイルと実行（Ubuntu 24.04 / gcc 13.3 で確認。-std=c11 / -std=c2x とも警告 0、
 *                    AddressSanitizer・UndefinedBehaviorSanitizer・LeakSanitizer・valgrind で異常なし）
 *   gcc -std=c11 -Wall -Wextra -Wpedantic b_tree_fixed.c
 *   ./a.out        入力は無い。0〜14 を並べ替えた順に挿入し、できた木を表示して、8 を探索する
 *
 * 教科書（Pascal）との対応
 *   m（子の最大数）は M = 5。添字は 1..m ではなく 0..M-1 を使う。
 *   child[1].bound（使わない）に当たるのは children[0].bound。locate の low が 1 から始まるのはこのため。
 *   可変レコード（case tag : nodetype of …）は、tag と無名共用体で表す。
 *   教科書の葉はレコード 1 件。このプログラムも同じ（1 つの葉に複数のレコードは入れない）。
 *   変数引数 var p : tree は node**、親に足してもらう枝（頂点と境界値）は pair* secondary で受け渡す。
 *   教科書は新しい葉と古い葉をポインタの入替えで並べ直すが、このプログラムは中身（キーと値）を入れ替える。
 *   new(p) は malloc、error は assert、nil は NULL。削除（プログラム 2.6.7）は実装していない。
 */

#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// 1 つの内点が持てる子の最大数（教科書の m）。根以外の内点は (M + 1) / 2 個以上の子を持つ
#define M 5

typedef enum {
    INTERNAL,
    EXTERNAL,
} node_type;

typedef struct node_ node;

// 内点の中の 1 本の枝（教科書の pair）
typedef struct {
    node* ptr;  // 子へのポインタ
    int bound;  // 境界値。この子の部分木のキーは、すべて bound 以上（children[0] の bound は使わない）
} pair;

struct node_ {
    node_type tag;

    // 各インスタンスは internal か external の一方の
    // データのみを必要とするため、無名共用体を使います。
    union {
        struct {
            int count;         // 子の個数
            pair children[M];  // children[0] 〜 children[count - 1] を使う
        } internal;

        struct {
            int key;         // キー
            char value[32];  // キー以外のフィールド（31 文字 + 終端の '\0'）
        } external;
    };
};

// 子が count 個の内点を作る（children の中身は呼び出し側で入れる）
node* init_internal_node(int count) {
    node* new_node = (node*)malloc(sizeof(node));
    assert(new_node != NULL);
    new_node->tag = INTERNAL;
    new_node->internal.count = count;
    return new_node;
}

// レコード 1 件の葉を作る
node* init_external_node(int key, const char* value) {
    node* new_node = (node*)malloc(sizeof(node));
    assert(new_node != NULL);
    new_node->tag = EXTERNAL;
    new_node->external.key = key;
    snprintf(new_node->external.value, sizeof(new_node->external.value), "%s", value);
    return new_node;
}

// 内点 n の中で target が属する子の番号を返す（教科書プログラム 2.6.4）
// children[k].bound <= target < children[k + 1].bound となる k。target がどの境界値より小さければ 0。
// 境界値と等しいキーは、その境界値を持つ子（右側）へ進む
int locate(node* n, int target) {
    int low = 1;
    int high = n->internal.count - 1;
    while (low <= high) {
        int middle = (low + high) / 2;
        if (target < n->internal.children[middle].bound) {
            high = middle - 1;
        } else {
            low = middle + 1;
        }
    }
    return high;
}

// target が見つかった場合はその node へのポインタを返し、
// 見つからなかった場合は NULL を返します。
node* search(node* root, int target) {
    if (root == NULL) {
        return NULL;
    }

    node* current = root;
    while (current->tag == INTERNAL) {
        int index = locate(current, target);
        current = current->internal.children[index].ptr;
    }
    if (current->external.key == target) {
        return current;
    }
    return NULL;
}

// ノードを挿入するための再帰関数です。
// 親ノードに対して新たに子ノードを追加する必要があるかどうかを返します。
// p_secondary: 関数内から親ノードに対して新たに挿入を依頼するためのノード情報
bool insert(node** p_current, int key, const char* value, pair** p_secondary) {
    node* current = *p_current;
    pair* secondary = *p_secondary;
    if (current->tag == EXTERNAL) {
        assert(current->external.key != key);

        node* new_node = init_external_node(key, value);
        if (key < current->external.key) {
            // swap current and new_node
            new_node->external.key = current->external.key;
            current->external.key = key;
            strcpy(new_node->external.value, current->external.value);  // 同じ大きさの配列どうし
            snprintf(current->external.value, sizeof(current->external.value), "%s", value);
        }

        secondary->ptr = new_node;
        secondary->bound = new_node->external.key;
        return true;
    }

    // これ以降は current は内点です。
    int index = locate(current, key);
    node* child = current->internal.children[index].ptr;
    bool expanded = insert(&child, key, value, p_secondary);
    if (!expanded) {
        // このノードに対して新しい頂点を追加しなかったのであれば終了します。
        return false;
    }

    // まだ子ノードを入れられる場合は、そのまま入れて終了します。
    if (current->internal.count < M) {
        // insert: 4
        // before: [1][3][5][7][ ]
        // after:  [1][3][4][5][7]
        //               ^^^ added

        for (int j = current->internal.count - 1; j >= index + 1; j--) {
            current->internal.children[j + 1] = current->internal.children[j];
        }
        current->internal.children[index + 1] = *secondary;
        current->internal.count++;
        return false;
    }

    // これ以降は、もう子ノードを入れられない場合です。
    // これ以上追加できないため、ノードを分割します。
    // 分割してノードの半数を移動するための新しい内点を作成します。
    node* new_node = init_internal_node(0);

    int split_index = (M + 1) / 2 - 1;
    if (index >= split_index) {
        // ノードを追加したい箇所が split_index 以上であれば、
        // 分割して新しく作った方の内点に追加します。
        // insert 6 (index=2)
        // before: [1][3][5][7][9]
        // after1: [1][3][5][ ]  [7][9][ ][ ]
        //                       ^^^^^^^^^^^^ new internal node
        // after2: [1][3][5][ ]  [6][7][9][ ]
        //                       ^^^ added

        int new_index = 0;
        for (int j = split_index + 1; j <= index; j++) {
            new_node->internal.children[new_index++] = current->internal.children[j];
        }
        new_node->internal.children[new_index++] = *secondary;
        for (int j = index + 1; j < M; j++) {
            new_node->internal.children[new_index++] = current->internal.children[j];
        }
    } else {  // index < split_index
        // ノードを追加したい箇所が split_index 未満であれば、
        // 分割して残った方の内点に追加します。
        // insert 2 (index=0)
        // before: [1][3][5][7][9]
        // after1: [1][3][ ][ ]  [5][7][9][ ]
        //                       ^^^^^^^^^^^^ new internal node
        // after2: [1][2][3][ ]  [5][7][9][ ]
        //            ^^^ added

        // new_node に子ノードの半分を移動させます。
        int new_index = 0;
        for (int j = split_index; j < M; j++) {
            new_node->internal.children[new_index++] = current->internal.children[j];
        }

        // current に新しい子ノードを追加します。
        for (int j = split_index - 1; j >= index + 1; j--) {
            current->internal.children[j + 1] = current->internal.children[j];
        }
        current->internal.children[index + 1] = *secondary;
    }
    current->internal.count = split_index + 1;
    new_node->internal.count = M - split_index;
    secondary->ptr = new_node;
    secondary->bound = new_node->internal.children[0].bound;
    return true;
}

// 木（根は *p_root）に (key, value) を挿入します。同じキーがすでにあると assert で止まります。
void insert_to_root(node** p_root, int key, const char* value) {
    if (*p_root == NULL) {
        *p_root = init_external_node(key, value);
        return;
    }

    pair* secondary = (pair*)malloc(sizeof(pair));
    assert(secondary != NULL);
    if (insert(p_root, key, value, &secondary)) {
        // 根が分割された（または根が葉 1 つだった）ので、新しい根を作ります。木が高くなるのはここだけです。
        node* new_root = init_internal_node(2);
        new_root->internal.children[0].ptr = *p_root;
        new_root->internal.children[1] = *secondary;
        *p_root = new_root;
    }
    free(secondary);
}

// 木の全頂点を解放します（後始末。教科書には無い）。
void clear(node* current) {
    if (current == NULL) {
        return;
    }
    if (current->tag == INTERNAL) {
        for (int i = 0; i < current->internal.count; i++) {
            clear(current->internal.children[i].ptr);
        }
    }
    free(current);
}

// 木を字下げ付きで表示します。[ ] は内点の境界値、{ } は葉のレコードです。
void print(node* current, int depth) {
    if (current == NULL) {
        return;
    }

    for (int i = 0; i < depth; i++) {
        printf("  ");
    }

    if (current->tag == INTERNAL) {
        printf("[ ");
        for (int i = 1; i < current->internal.count; i++) {
            printf("%d ", current->internal.children[i].bound);
        }
        printf("]\n");

        for (int i = 0; i < current->internal.count; i++) {
            print(current->internal.children[i].ptr, depth + 1);
        }
    } else {
        printf("{%d, %s}\n", current->external.key, current->external.value);
    }
}

// 入力をシャッフルするために用意した本題とは関係ない関数です。
void shuffle(int* array, int length) {
    int i = length;
    while (i > 1) {
        int j = rand() % i--;
        int tmp = array[i];
        array[i] = array[j];
        array[j] = tmp;
    }
}

int main() {
    // create inputs
    int length = 15;
    int inputs[15];
    for (int i = 0; i < length; i++) {
        inputs[i] = i;
    }
    shuffle(inputs, length);

    // insert to root
    node* root = NULL;
    for (int i = 0; i < length; i++) {
        printf("insert %d\n", inputs[i]);
        insert_to_root(&root, inputs[i], "A");
    }
    print(root, 0);

    // try to search
    int target = 8;
    node* result = search(root, target);
    if (result) {
        printf("%d was %s\n", target, result->external.value);
    } else {
        printf("%d was not found\n", target);
    }

    clear(root);
    return 0;
}

// 実行結果
// insert 0
// insert 9
// insert 12
// insert 3
// insert 2
// insert 6
// insert 8
// insert 14
// insert 10
// insert 5
// insert 1
// insert 7
// insert 11
// insert 4
// insert 13
// [ 3 6 10 ]
//   [ 1 2 ]
//     {0, A}
//     {1, A}
//     {2, A}
//   [ 4 5 ]
//     {3, A}
//     {4, A}
//     {5, A}
//   [ 7 8 9 ]
//     {6, A}
//     {7, A}
//     {8, A}
//     {9, A}
//   [ 11 12 13 14 ]
//     {10, A}
//     {11, A}
//     {12, A}
//     {13, A}
//     {14, A}
// 8 was A
