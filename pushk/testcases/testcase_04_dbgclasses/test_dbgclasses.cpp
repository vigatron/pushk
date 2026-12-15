#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include "dbgclasses.hpp"
#include "globaldbg.hpp"

/**
 * @brief Проверка условия теста: при провале печатает сообщение и завершает процесс с кодом 1.
 * @param msg Описание проверяемого условия.
 * @param expr Проверяемое условие.
 */
static void safeassert(const std::string &msg, bool expr) {
    if (!expr) {
        std::cout << "safeassert() FAILED on " << msg << std::endl;
        exit(1);
    }
}

/**
 * @brief Читает весь файл в строку.
 * @param path Путь к файлу относительно рабочей папки теста (каталог сборки под ctest).
 * @return Содержимое файла.
 */
static std::string readFile(const std::string &path) {
    std::ifstream in(path);
    safeassert("cannot open file for reading: " + path, in.good());
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

/**
 * @brief Проверяет, что строка содержит подстроку.
 * @param text Проверяемый текст (фактический вывод).
 * @param needle Ожидаемая подстрока.
 * @param msg Описание проверки для сообщения о провале.
 */
static void safeassertContains(const std::string &text, const std::string &needle,
                               const std::string &msg) {
    if (text.find(needle) == std::string::npos) {
        std::cout << "safeassert() FAILED on " << msg << std::endl;
        std::cout << "  expected substring: \"" << needle << "\"" << std::endl;
        std::cout << "  actual output:\n---\n" << text << "\n---" << std::endl;
        exit(1);
    }
}

/** @brief Группы логов enLogGroup — непересекающиеся степени двойки. */
static void testLogGroups() {
    std::cout << "\n[Test 1] enLogGroup bit values" << std::endl;
    safeassert("eLogGroup_Def == 1", eLogGroup_Def == 1);
    safeassert("eLogGroup_gkeys == 2", eLogGroup_gkeys == 2);
    safeassert("eLogGroup_lkeys == 4", eLogGroup_lkeys == 4);
    safeassert("eLogGroup_huff == 8", eLogGroup_huff == 8);
    safeassert("all groups combined == 15",
               (eLogGroup_Def | eLogGroup_gkeys | eLogGroup_lkeys | eLogGroup_huff) == 15);
    const int groups[] = {eLogGroup_Def, eLogGroup_gkeys, eLogGroup_lkeys, eLogGroup_huff};
    for (int i = 0; i < 4; i++) {
        for (int j = i + 1; j < 4; j++) {
            safeassert("log groups are disjoint bits", (groups[i] & groups[j]) == 0);
        }
    }
    std::cout << "  PASS" << std::endl;
}

/** @brief DBGChunk пишет форматированную строку диапазона в заданный DBG (файл). */
static void testDBGChunkToFile() {
    std::cout << "\n[Test 2] DBGChunk writes chunk range to DBG file" << std::endl;
    const std::string path = "test_dbgclasses_chunk.txt";
    {
        DBG out;
        out.setfname(path);
        const VHRange chunk(10, 32);
        DBGChunk(chunk, &out);
        out.nl();
        out.flush();
    }
    const std::string content = readFile(path);
    safeassertContains(content, "[pos=   10 len=   32 : epos=   42]",
                       "DBGChunk format '[pos=%5d len=%5d : epos=%5d]'");
    std::filesystem::remove(path);
    std::cout << "  PASS" << std::endl;
}

/**
 * @brief DBGChunksDump/DBGCut/DBGCutMsg пишут в глобальный dbgcut.
 * @details dbgcut перенаправляется в файл через setfname(), вывод проверяется чтением файла.
 */
static void testGlobalCutDump() {
    std::cout << "\n[Test 3] DBGChunksDump + DBGCut + DBGCutMsg write to global dbgcut file"
              << std::endl;
    const std::string path = "test_dbgclasses_cut.txt";
    dbgcut.setfname(path);

    VHRangesList chunks;
    chunks.insert(0, 64);
    chunks.insert(96, 32);
    safeassert("chunks size == 2", chunks.size() == 2);
    safeassert("chunk[0] is [0,64)", chunks[0].pos() == 0 && chunks[0].w() == 64);
    safeassert("chunk[1] is [96,32)", chunks[1].pos() == 96 && chunks[1].w() == 32);

    DBGChunksDump(chunks);
    DBGCut(64, 32);
    DBGCutMsg("cut done");
    dbgcut.flush();

    const std::string content = readFile(path);
    safeassertContains(content, "0>", "DBGChunksDump prints index 0");
    safeassertContains(content, "1>", "DBGChunksDump prints index 1");
    safeassertContains(content, "[pos=    0 len=   64 : epos=   64]",
                       "DBGChunksDump prints first chunk");
    safeassertContains(content, "[pos=   96 len=   32 : epos=  128]",
                       "DBGChunksDump prints second chunk");
    safeassertContains(content, "Cut @ [64:32]", "DBGCut format 'Cut @ [%d:%d]\\n'");
    safeassertContains(content, "cut done", "DBGCutMsg prints message with newline");
    std::filesystem::remove(path);
    std::cout << "  PASS" << std::endl;
}

/** @brief Дамп пустого списка не падает и пишет только перевод строки. */
static void testEmptyChunksDump() {
    std::cout << "\n[Test 4] DBGChunksDump of empty list" << std::endl;
    const std::string path = "test_dbgclasses_empty.txt";
    dbgcut.setfname(path);

    VHRangesList chunks;
    safeassert("chunks empty initially", chunks.empty());
    DBGChunksDump(chunks);
    dbgcut.flush();

    const std::string content = readFile(path);
    safeassert("empty dump is a single newline", content == "\n");
    std::filesystem::remove(path);
    std::cout << "  PASS" << std::endl;
}

int main() {
    std::cout << "=== DBGClasses Test Suite ===" << std::endl;

    LOGinit();
    std::cout << "\n[Test 0] LOGinit smoke call" << std::endl;
    std::cout << "  PASS" << std::endl;

    testLogGroups();
    testDBGChunkToFile();
    testGlobalCutDump();
    testEmptyChunksDump();

    std::cout << "\n=== ALL TESTS PASSED ===" << std::endl;
    return 0;
}
