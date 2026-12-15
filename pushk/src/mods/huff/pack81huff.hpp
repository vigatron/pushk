#pragma once

#include "vhlibbitptr.hpp"

#include "pack81defs.hpp"
#include "pack81keysdb.hpp"
#include "pack81repsc.hpp"
#include "pack81scode.hpp"
#include "pack81tcode.hpp"

#include <string>
#include <vector>


class Pack81Huff {

  public:
    using u8 = uint8_t;
    using u16 = uint16_t;

    enum enNodeType {
        eNodeF = 0,    // F Fin
        eNodeL = 1,    // L Left
        eNodeR = 2,    // R Right
        eNodeB = 3     // B Both
    };

    enum enErrors { eok,
                    err_tcode_len = 100,
                    err_kcnt_max };

    Pack81Huff();

    /**
     * @brief Pack : Main entry point
     *
     * @details
     * Главная точка упаковки Хаффмана для локального блока. Пишет в глобальный
     * поток bitptr префиксный бит, TCode, локальные индексы и huffman-поток.
     *
     * @param iparams   входные параметры (папки логов)
     * @param pck       структура упаковываемого блока
     * @param gkeys     глобальная база ключей
     * @param localreps локальные RepPoint-последовательности
     * @return vok при успехе, иначе код ошибки
     */
    verr PackHuffm(
        sInParams *iparams,
        sPck *pck,
        VHBitPtr & bitptr,
        const KeysDB &gkeys,
        const RepCounter &localreps,
        const std::string & logfolder,
        size_t blockn
    );

    /**
     * @brief Считает статистику "бит до / бит после" по набору ключей.
     * @param keys база ключей
     */
    void calcrate(const KeysDB &keys);

    /**
     * @brief Бит до сжатия.
     * @return суммарное число бит исходных данных
     */
    int gbits() const;

    /**
     * @brief Бит после сжатия.
     * @return суммарное число бит упакованных данных
     */
    int abits() const;

    // ----------------------------------------------------------------------------
    // Generate Tree codes from ooo
    // ----------------------------------------------------------------------------

    /**
     * @brief Генерирует TCode из массива вершин ooo.
     * @param rootidx индекс корня дерева
     * @param symscnt число символов (листьев)
     */
    void TCodeGen(int rootidx, int symscnt);

    /**
     * @brief Генерирует SCode из массива вершин ooo.
     * @param rootidx индекс корня дерева
     * @param symscnt число символов (листьев)
     */
    void SCodeGen(int rootidx, int symscnt);

  private:

    //
    struct sttn {
        uint16_t v;    // Сумма веток
        uint16_t l;    // Link # from left
        uint16_t r;    // Link # from right
        uint16_t u;    // Parent

        uint8_t x;    // autoenumerated ref ( tcode #sym on huffman )
        uint8_t s;    // autoenumerated seq ( huffman #sym on tcode )
        uint8_t m;    // mark linked flag
        uint8_t y;    // layer
    };

    const u16 inv = 0xFFFF;

    Pack81SCode scode;
    Pack81TCode tcode;

    sttn ooo[512];

    uint16_t gcnt;

    int gbbits;    // Stat : bits before
    int gabits;    // Stat : bits after

    std::string strsvgspc;

    // BPath array :
    // Used for Huffman Tree to TCode tree transformation
    std::vector<std::string> arrsymspaths;

    std::vector<int> _keysarr;    // Keys references
    std::vector<int> _valsarr;    // Vals array
    int _repcnt;

    // ----------------------------------------------------------------------------
    // Дерево Хаффмана
    // ----------------------------------------------------------------------------

    /**
     * @brief Сбрасывает одну вершину дерева в начальное состояние.
     * @param p указатель на вершину
     */
    void clrelm(sttn *p);

    /**
     * @brief Полный сброс состояния упаковщика (вершины + счётчики).
     */
    void clr();

    /**
     * @brief Связывает вершину i с потомками l и r (ссылки на родителя).
     * @param i индекс родителя
     * @param l индекс левого потомка
     * @param r индекс правого потомка
     */
    void NSLRU(u16 i, u16 l, u16 r);

    /**
     * @brief Ищет первую неотмеченную вершину, начиная с *pidx.
     * @param pidx вход/выход: текущая позиция поиска
     */
    void FindFirst(u16 *pidx);

    /**
     * @brief Находит две вершины с минимальными весами v.
     * @param r1 выход: индекс первой минимальной вершины
     * @param r2 выход: индекс второй минимальной вершины
     */
    void Find2Min(u16 *r1, u16 *r2);

    /**
     * @brief Создаёт новую вершину-родителя из двух минимальных (шаг Хаффмана).
     */
    void NLnk();

    // --------------------------------------------------------------------------
    // BPath : Binary path of endpoint
    // --------------------------------------------------------------------------

    /**
     * @brief Двоичная длина пути от вершины idx до корня.
     * @param idx индекс вершины
     * @return число рёбер до корня
     */
    uint8_t BPath(u16 idx);

    // --------------------------------------------------------------------------
    // BPath : Text path of endpoint ( started from root )
    // --------------------------------------------------------------------------

    /**
     * @brief Текстовый путь ('0'/'1') от корня до вершины idx.
     * @param idx индекс вершины
     * @return строка пути
     */
    std::string TPath(uint16_t idx);

    // --------------------------------------------------------------------------

    /**
     * @brief Определяет тип узла дерева кодирования.
     * @param nodeid индекс узла
     * @param symscnt число символов (граница листьев)
     * @return тип узла (F/L/R/B)
     */
    enNodeType nodetype(uint16_t nodeid, int symscnt);

    // -----------------------------------------------------------------------------

    /**
     * @brief Рекурсивная генерация SCode (обход дерева).
     * @param idx индекс текущего узла
     * @param symscnt число символов (граница листьев)
     */
    void SCodeGeni(int idx, int symscnt);

    // -----------------------------------------------------------------------------

    /**
     * @brief Рекурсивная генерация TCode (обход дерева).
     * @param idx индекс текущего узла
     * @param symscnt число символов (граница листьев)
     */
    void TCodeGeni(int idx, int symscnt);

    // -----------------------------------------------------------------------------

    int _autocnt;    // TODO : y ?

    /**
     * @brief Автонумерация: регистрирует левый потомок.
     * @param lidx индекс левого потомка
     */
    void autol(uint16_t lidx);

    /**
     * @brief Автонумерация: регистрирует правый потомок.
     * @param ridx индекс правого потомка
     */
    void autor(uint16_t ridx);

    // -----------------------------------------------------------------------------

    /**
     * @brief Рекурсивная автонумерация ссылок дерева TCode.
     * @param tid индекс текущего узла ooo
     * @param tcodeidx позиция в TCode
     * @param lay слой (глубина)
     * @return обновлённая позиция в TCode
     */
    int autoenum(int tid, int tcodeidx, int lay);

    // -------------------------------------------------------------

    /**
     * @brief Ищет индекс значения val в массиве arr.
     * @param arr массив (по значению)
     * @param val искомое значение
     * @return индекс или -1, если не найдено
     */
    int FindIndexOfInt(std::vector<int> arr, int val);

    // -------------------------------------------------------------
    // Calc : Spectrum
    // -------------------------------------------------------------

    /**
     * @brief Готовит локальный спектр по локальным RepPoint.
     * @param pck       структура упаковываемого блока
     * @param keys      глобальная база ключей
     * @param repslocal локальные RepPoint-последовательности
     * @return vok при успехе, иначе код ошибки
     */
    verr PrepareLocalSpectrum(sPck *pck, const KeysDB &keys,
                              const RepCounter &repslocal);

    // -------------------------------------------------------------
    // Spectrum coma separated string
    // -------------------------------------------------------------

    /**
     * @brief Строит строку спектра, разделённую точками.
     * @return строка вида "v0.v1.v2"
     */
    std::string spc_to_str();

    // -------------------------------------------------------------
    // Links Tree : global cnt modified !
    // -------------------------------------------------------------

    /**
     * @brief Строит дерево Хаффмана из текущего спектра (NLnk до одного корня).
     * @param symscnt число символов
     * @return vok при успехе, иначе код ошибки
     */
    verr LinkTreeFromSpectrum(uint16_t symscnt);

    // -------------------------------------------------------------
    // Tree transformation - calc bitpaths
    // Global var : arrsymspaths
    // -------------------------------------------------------------

    /**
     * @brief Вычисляет текстовые пути для всех символов.
     * @param symscount число символов
     * @return вектор путей
     */
    std::vector<std::string> TransformCalcBitpath(uint16_t symscount);

    // -------------------------------------------------------------
    // Bitstream : Store tcode
    // -------------------------------------------------------------

    /**
     * @brief Записывает TCode в поток bitptr.
     * @return vok при успехе, иначе код ошибки
     */
    verr bstrm_tcode(VHBitPtr & bitptr);

    // -------------------------------------------------------------
    // Bitstream : Store local indexes
    // -------------------------------------------------------------

    /**
     * @brief Записывает локальные индексы ключей в поток bitptr.
     * @return vok
     */
    verr bstrm_local_idxs(VHBitPtr & bitptr);

    // -------------------------------------------------------------
    // Bitstream : ??
    // -------------------------------------------------------------

    /**
     * @brief Записывает сжатый huffman-поток данных блока.
     * @param pck   структура упаковываемого блока
     * @param keys  глобальная база ключей
     * @param lreps локальные RepPoint-последовательности
     * @return vok при успехе, иначе код ошибки
     */
    verr bstrm_bstream(sPck *pck, VHBitPtr & bitptr, const KeysDB &keys, const RepCounter &lreps);

    // --------------------------------------------------------------------------

    /**
     * @brief Генерирует SVG-визуализацию дерева через внешнюю утилиту.
     * @param stroutfolder папка назначения
     * @param strtcd       строка TCode
     * @param blkn         номер блока
     * @return true при успешном завершении утилиты
     */
    bool GenSVGFromTCode(std::string stroutfolder, std::string strTCode, int blkn);

    /**
     * @param strspc       строка спектра
     * @param blkn         номер блока
     */
    bool GenSVGFromSpec(std::string stroutfolder, std::string strSpc, int blkn);

    // --------------------------------------------------------------------------

    /**
     * @brief Дамп одного элемента спектра.
     * @param i индекс элемента
     */
    void dump_spcelm(int i);

    /**
     * @brief Дамп суммарного числа байт по вершинам.
     */
    void dump_totalb();

    /**
     * @brief Дамп шага связывания вершин.
     * @param il  индекс левого
     * @param ir  индекс правого
     * @param cnt индекс новой вершины
     * @param v   её вес
     */
    void dmpnlnk(int il, int ir, int cnt, int v);

    /**
     * @brief Дамп всего спектра.
     */
    void dump_spc();

    /**
     * @brief Дамп длин путей для первых scnt символов.
     * @param scnt число символов
     */
    void dump_paths(u8 scnt);

    /**
     * @brief Дамп коэффициента сжатия (байты до/после).
     */
    void dump_rate();

    /**
     * @brief Дамп TCode в лог.
     */
    void dmpTCode();

    /**
     * @brief Дамп SCode в лог.
     */
    void dmpSCode();

    /**
     * @brief Дамп индексов локально использованных ключей.
     */
    void dump_local_keysarr();

    /**
     * @brief Дамп значений локального спектра.
     */
    void dump_local_spectrum();
};