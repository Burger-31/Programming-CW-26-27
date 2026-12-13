#include <stdio.h>
#include <assert.h>
#include "index.h"

int main(void) {
    struct TermNode *index = NULL;
    const char *save_path = "test_saved_index.txt";
    const char *broken_path = "test_broken_index.txt";

    printf("========== [1] 基础建索引与查询测试 ==========\n");
    /* 模拟 3 篇文档的词项插入 */
    index = insert_word(index, "renewable", 1);
    index = insert_word(index, "energy", 1);
    index = insert_word(index, "renewable", 1);

    index = insert_word(index, "energy", 2);
    index = insert_word(index, "solar", 2);

    index = insert_word(index, "renewable", 3);

    print_index(index);

    printf("\n查询 'energy':\n");
    struct Record *res = search_word(index, "energy");
    assert(res != NULL);
    while (res != NULL) {
        printf("  doc %d, freq %d\n", res->doc_id, res->freq);
        res = res->next;
    }

    printf("\n查询不存在的词 'water':\n");
    assert(search_word(index, "water") == NULL);
    printf("  not found (符合预期)\n");

    printf("\n========== [2] 索引统计函数测试 ==========\n");
    print_index_stats(index);
    assert(count_unique_terms(index) == 3);
    assert(count_total_postings(index) == 5);
    assert(get_doc_freq(index, "renewable") == 2);
    assert(get_doc_freq(index, "solar") == 1);
    assert(get_doc_freq(index, "water") == 0);
    printf("统计结果验证通过！\n");

    printf("\n========== [3] 边界与异常输入测试 ==========\n");
    /* 非法参数插入不应改变原索引，也不应崩溃 */
    index = insert_word(index, NULL, 1);
    index = insert_word(index, "", 1);
    index = insert_word(index, "wind", -5);
    assert(count_unique_terms(index) == 3);
    assert(count_total_postings(index) == 5);

    /* 非法查询参数应安全返回 NULL */
    assert(search_word(index, NULL) == NULL);
    assert(search_word(index, "") == NULL);
    assert(search_word(NULL, "energy") == NULL);

    /* 空索引与非法路径保存/加载保护 */
    assert(save_index(NULL, save_path) == 0);
    assert(save_index(index, NULL) == 0);
    assert(save_index(index, "") == 0);
    assert(load_index(NULL) == NULL);
    assert(load_index("") == NULL);
    assert(load_index("file_that_does_not_exist.txt") == NULL);
    printf("空指针、空字符串与缺失文件边界保护通过！\n");

    printf("\n========== [4] 索引保存与重新加载闭环测试 ==========\n");
    int saved = save_index(index, save_path);
    assert(saved == 1);
    printf("索引已保存到 %s，释放原内存后重新加载...\n", save_path);

    /* 释放原内存索引，验证完全从文件恢复 */
    free_index(index);
    index = NULL;

    struct TermNode *reloaded = load_index(save_path);
    assert(reloaded != NULL);
    print_index(reloaded);

    assert(count_unique_terms(reloaded) == 3);
    assert(count_total_postings(reloaded) == 5);
    assert(get_doc_freq(reloaded, "renewable") == 2);

    struct Record *ren_rec = search_word(reloaded, "renewable");
    assert(ren_rec != NULL && ren_rec->doc_id == 3 && ren_rec->freq == 1);
    assert(ren_rec->next != NULL && ren_rec->next->doc_id == 1 && ren_rec->next->freq == 2);
    printf("重新加载的数据与保存前完全一致！\n");

    /* 测试加载格式错误的普通文本文件时不崩溃且无内存泄漏 */
    FILE *bad_fp = fopen(broken_path, "w");
    if (bad_fp != NULL) {
        fprintf(bad_fp, "INDEX_V1 2\n5 hello 1 1 3\nBROKEN_LINE\n");
        fclose(bad_fp);
        assert(load_index(broken_path) == NULL);
        remove(broken_path);
        printf("损坏索引文件拦截与内存清理测试通过！\n");
    }

    remove(save_path);
    free_index(reloaded);

    printf("\n========== [5] 全组 types.h / main.c 公共接口联调测试 ==========\n");
    char *doc1_terms[] = {"renewable", "energy", "renewable"};
    char *doc2_terms[] = {"energy", "solar"};
    Document docs[2] = {
        {1, "doc01.txt", doc1_terms, 3},
        {2, "doc02.txt", doc2_terms, 2}
    };
    Collection col = {docs, 2};
    Index shared_idx = {NULL, 0, 0};

    assert(index_build(&shared_idx, &col) == 1);
    assert(shared_idx.term_count == 3);
    assert(shared_idx.posting_count == 4);

    const Posting *p_ren = index_search(&shared_idx, "renewable");
    assert(p_ren != NULL && p_ren->doc_id == 1 && p_ren->frequency == 2);
    assert(index_search(&shared_idx, "missing") == NULL);

    assert(index_save(&shared_idx, save_path) == 1);
    index_free(&shared_idx);
    assert(shared_idx.head == NULL && shared_idx.term_count == 0);

    assert(index_load(&shared_idx, save_path) == 1);
    assert(shared_idx.term_count == 3 && shared_idx.posting_count == 4);
    remove(save_path);
    index_free(&shared_idx);
    printf("types.h 公共接口 (index_build/index_search/index_save/index_load/index_free) 测试通过！\n");

    printf("\n========== 全部测试通过，动态内存已全部释放 ==========\n");

    return 0;
}
