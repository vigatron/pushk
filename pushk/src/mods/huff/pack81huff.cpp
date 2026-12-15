#include "pack81huff.hpp"

#include <algorithm>    // std::find, std::reverse
#include <cstdlib>      // std::system
#include <iterator>     // std::distance
#include <string>
#include <vector>

#include "dbgclasses.hpp"
#include "dbg/globaldbg.hpp"

#include "tools/vhexttooltree/vhexttooltree.hpp"

/**
 * @brief Конструктор: сбрасывает внутреннее состояниеvia clr().
 */
Pack81Huff::Pack81Huff() {
    clr();
}

// ============================================================================
// Pack : Main entry point
// ============================================================================

/**
 * @brief Главная точка упаковки Хаффмана для локального блока.
 *
 * @details
 * Пишет в глобальный поток bitptr:
 * - префиксный бит моно-данных ('0') и байт ключа, если локальный RepCounter
 *   содержит ровно одну запись;
 * - префиксный бит '1' и далее TCode + spectrum + huffman-поток для остальных случаев.
 *
 * Этапы: 
 *      PrepareLocalSpectrum() ->
 *      LinkTreeFromSpectrum() ->
 *      TCodeGen()/SCodeGen() ->
 *      autoenum() ->
 *      bstrm_tcode() ->
 *      bstrm_local_idxs() ->
 *      bstrm_bstream().
 *
 * @param iparams  входные параметры (папки логов)
 * @param pck      структура упаковываемого блока
 * @param gkeys    глобальная база ключей
 * @param localreps локальные RepPoint-последовательности
 * @return vok при успехе, иначе код ошибки
 */
verr Pack81Huff::PackHuffm(
    sInParams *iparams,
    sPck *pck,
    VHBitPtr & bitptr,
    const KeysDB &gkeys,
    const RepCounter &localreps,
    const std::string & logfolder,
    size_t blockn) {

    clr();

    // Monodata : (Only single key ?)
    // Store it with '0' pfx bit
    if (localreps.size() == 1) {
        bitptr.PBit0();
        bitptr.PByte(localreps[0].keyidx);
        // TODO: put lkeyscnt ?
        return vok;
    } else {    // TODO: 2 reps ?
        // Multiple keys, store with TCode & huff bstream
        bitptr.PBit1();
    }

    if (vok != PrepareLocalSpectrum(pck, gkeys, localreps))
        return verrmsg(3, "Failed on PrepareLocalSpectrum()");

    gcnt = _keysarr.size();
    int symscnt = gcnt;

    // local keys == 1 , no tree
    if (gcnt == 1) {
        bitptr.PBit(0);
        bitptr.PByte(localreps.size());
        bitptr.PByte(_keysarr[0]);
        return vok;
    } else {
        // local keys >= 2
        bitptr.PBit(1);
    }

    if (vok != LinkTreeFromSpectrum(gcnt))
        return verrmsg(4, "Failed on LinkTreeFromSpectrum()");

    // std::string fld = iparams->getLogsPartFolder(pck->rnt_part);

    //
    int rootidx = gcnt - 1;
    TCodeGen(rootidx, symscnt);
    SCodeGen(rootidx, symscnt);

    //
    if (!GenSVGFromTCode(logfolder, tcode.asstr(), blockn))
        return verrmsg(1, "SVG-tcode generation error!");

    if (!GenSVGFromSpec(logfolder, strsvgspc, blockn))
        return verrmsg(1, "SVG-spect generation error!");

    arrsymspaths = TransformCalcBitpath(symscnt);

    // create xrefs srefs []
    autoenum(tcode.rootidx(), 0, 0);

    if (vok != bstrm_tcode(bitptr))
        return verrmsg(3, "Failed on bstrm_tcode()");

    if (vok != bstrm_local_idxs(bitptr))
        return verrmsg(4, "Failed on bstrm_local_idxs()");

    if (vok != bstrm_bstream(pck, bitptr, gkeys, localreps))
        return verrmsg(5, "Failed on bstrm_bstream()");

    return vok;
}

// ============================================================================
// Статистика
// ============================================================================

/**
 * @brief Считает статистику "бит до / бит после" по набору ключей.
 * @param keys база ключей
 */
void Pack81Huff::calcrate(const KeysDB &keys) {
    gbbits = 0;
    gabits = 0;
    for (int i = 0; i < keys.size(); i++) {
        const sKey &k = keys[i];
        u16 bbits = (k.symcnt * k.symlen * 8);
        u16 abits = (k.symcnt * BPath(i)) + (k.symlen) + 4;
        gbbits += bbits;
        gabits += abits;
    }
}

/**
 * @brief Бит до сжатия.
 * @return суммарное число бит исходных данных
 */
int Pack81Huff::gbits() const {
    return gbbits;
}

/**
 * @brief Бит после сжатия.
 * @return суммарное число бит упакованных данных
 */
int Pack81Huff::abits() const {
    return gabits;
}

// ============================================================================
// Generate Tree codes from ooo
// ============================================================================

/**
 * @brief Генерирует TCode из массива вершин ooo.
 * @param rootidx индекс корня дерева
 * @param symscnt число символов (листьев)
 */
void Pack81Huff::TCodeGen(int rootidx, int symscnt) {
    tcode.clear();
    TCodeGeni(rootidx, symscnt);
}

/**
 * @brief Генерирует SCode из массива вершин ooo.
 * @param rootidx индекс корня дерева
 * @param symscnt число символов (листьев)
 */
void Pack81Huff::SCodeGen(int rootidx, int symscnt) {
    scode.clear();
    SCodeGeni(rootidx, symscnt);
}

// ============================================================================
// Дерево Хаффмана
// ============================================================================

/**
 * @brief Сбрасывает одну вершину дерева в начальное состояние.
 * @param p указатель на вершину
 */
void Pack81Huff::clrelm(sttn *p) {
    p->v = 0;
    p->l = inv;
    p->r = inv;
    p->u = inv;
    p->x = 0;
    p->m = 0;
    p->y = 0;
}

/**
 * @brief Полный сброс состояния упаковщика (вершины + счётчики).
 */
void Pack81Huff::clr() {
    gcnt = 0;
    for (u16 i = 0; i < 512; i++) {
        clrelm(&ooo[i]);
    }
}

/**
 * @brief Связывает вершину i с потомками l и r (ссылки на родителя).
 * @param i индекс родителя
 * @param l индекс левого потомка
 * @param r индекс правого потомка
 */
void Pack81Huff::NSLRU(u16 i, u16 l, u16 r) {
    ooo[i].l = l;
    ooo[i].r = r;
    ooo[l].u = i;
    ooo[r].u = i;
}

/**
 * @brief Ищет первую неотмеченную вершину, начиная с *pidx.
 * @param pidx вход/выход: текущая позиция поиска
 */
void Pack81Huff::FindFirst(u16 *pidx) {
    for (; *pidx < gcnt; (*pidx)++)
        if (!ooo[*pidx].m) {
            return;
        }
}

/**
 * @brief Находит две вершины с минимальными весами v.
 * @param r1 выход: индекс первой минимальной вершины
 * @param r2 выход: индекс второй минимальной вершины
 */
void Pack81Huff::Find2Min(u16 *r1, u16 *r2) {
    u16 idx = 0, t, min1, min2;
    FindFirst(&idx);
    min1 = ooo[idx].v;
    *r1 = idx++;
    FindFirst(&idx);
    min2 = ooo[idx].v;
    *r2 = idx++;
    // swap: min2 should be always > min1
    if (min1 > min2) {
        t = min2;
        min2 = min1;
        min1 = t;
        t = *r1;
        *r1 = *r2;
        *r2 = t;
    }
    for (; idx < gcnt; idx++)
        if (!ooo[idx].m) {
            if (ooo[idx].v < min1) {
                *r2 = *r1;
                min2 = min1;
                *r1 = idx;
                min1 = ooo[idx].v;
            } else if (ooo[idx].v < min2) {
                *r2 = idx;
                min2 = ooo[idx].v;
            }
        }
}

/**
 * @brief Создаёт новую вершину-родителя из двух минимальных (шаг Хаффмана).
 */
void Pack81Huff::NLnk() {
    u16 idx1, idx2;
    Find2Min(&idx1, &idx2);
    ooo[idx1].m = 1;
    ooo[idx2].m = 1;
    ooo[gcnt].v = ooo[idx1].v + ooo[idx2].v;
    dmpnlnk(idx1, idx2, gcnt, ooo[gcnt].v);
    NSLRU(gcnt, idx1, idx2);
    ooo[gcnt].m = 0;
    gcnt++;
}

// --------------------------------------------------------------------------
// BPath : Binary path of endpoint
// --------------------------------------------------------------------------

/**
 * @brief Двоичная длина пути от вершины idx до корня.
 * @param idx индекс вершины
 * @return число рёбер до корня
 */
uint8_t Pack81Huff::BPath(u16 idx) {
    uint8_t lenb = 0;
    while (idx != (gcnt - 1)) {
        lenb++;
        idx = ooo[idx].u;
    }
    return lenb;
}

// --------------------------------------------------------------------------
// BPath : Text path of endpoint ( started from root )
// --------------------------------------------------------------------------

/**
 * @brief Текстовый путь ('0'/'1') от корня до вершины idx.
 * @param idx индекс вершины
 * @return строка пути
 */
std::string Pack81Huff::TPath(uint16_t idx) {
    std::string r;
    while (idx != (gcnt - 1)) {
        r += '0' + ((ooo[ooo[idx].u].l == idx) ? 0 : 1);
        idx = ooo[idx].u;
    }
    std::reverse(r.begin(), r.end());
    return r;
}

// -----------------------------------------------------------------------------

/**
 * @brief Определяет тип узла дерева кодирования.
 * @param nodeid индекс узла
 * @param symscnt число символов (граница листьев)
 * @return тип узла (F/L/R/B)
 */
Pack81Huff::enNodeType Pack81Huff::nodetype(uint16_t nodeid, int symscnt) {
    uint8_t r = 0;
    if (nodeid >= symscnt) {
        r += (ooo[nodeid].l < symscnt) ? 0 : (1 << 0);    // +1 for left  (01)
        r += (ooo[nodeid].r < symscnt) ? 0 : (1 << 1);    // +2 for right (10)
    }
    return (enNodeType)r;
}

// -----------------------------------------------------------------------------

/**
 * @brief Рекурсивная генерация SCode (обход дерева).
 * @param idx индекс текущего узла
 * @param symscnt число символов (граница листьев)
 */
void Pack81Huff::SCodeGeni(int idx, int symscnt) {
    enNodeType tt = nodetype(idx, symscnt);
    scode.add(tt);
    if ((tt == eNodeL) || (tt == eNodeB)) {
        SCodeGeni(ooo[idx].l, symscnt);
    }
    if ((tt == eNodeR) || (tt == eNodeB)) {
        SCodeGeni(ooo[idx].r, symscnt);
    }
}

// -----------------------------------------------------------------------------

/**
 * @brief Рекурсивная генерация TCode (обход дерева).
 * @param idx индекс текущего узла
 * @param symscnt число символов (граница листьев)
 */
void Pack81Huff::TCodeGeni(int idx, int symscnt) {
    enNodeType tt = nodetype(idx, symscnt);
    tcode.add(tt);
    if ((tt == eNodeL) || (tt == eNodeB)) {
        TCodeGeni(ooo[idx].l, symscnt);
    }
    if ((tt == eNodeR) || (tt == eNodeB)) {
        TCodeGeni(ooo[idx].r, symscnt);
    }
}

// -----------------------------------------------------------------------------

/**
 * @brief Автонумерация: регистрирует левый потомок.
 * @param lidx индекс левого потомка
 */
void Pack81Huff::autol(uint16_t lidx) {
    ooo[_autocnt].s = lidx;
    ooo[lidx].x = _autocnt++;
}

/**
 * @brief Автонумерация: регистрирует правый потомок.
 * @param ridx индекс правого потомка
 */
void Pack81Huff::autor(uint16_t ridx) {
    ooo[_autocnt].s = ridx;
    ooo[ridx].x = _autocnt++;
}

// -----------------------------------------------------------------------------

/**
 * @brief Рекурсивная автонумерация ссылок дерева TCode.
 * @param tid индекс текущего узла ooo
 * @param tcodeidx позиция в TCode
 * @param lay слой (глубина)
 * @return обновлённая позиция в TCode
 */
int Pack81Huff::autoenum(int tid, int tcodeidx, int lay) {

    int tt = tcode.tt(tcodeidx);
    int r = tcodeidx;
    int layn = lay + 1;
    int lidx = ooo[tid].l;
    int ridx = ooo[tid].r;

    ooo[tid].y = lay;
    if (!tcodeidx) {
        _autocnt = 0;
    }

    // printf("AUTOENUM Enter >   #%2d LAY=%2d [%d:%d] )\n", tid, lay, tid, tt);
    switch (tt) {
    case eNodeL: {
        autor(ridx);
        r = autoenum(lidx, r + 1, layn);
    } break;
    case eNodeR: {
        autol(lidx);
        r = autoenum(ridx, r + 1, layn);
    } break;
    case eNodeB: {
        r = autoenum(lidx, r + 1, layn);
        r = autoenum(ridx, r + 1, layn);
    } break;
    default: {
        autol(lidx);
        autor(ridx);
    } break;
    }
    // printf("AUTOENUM Exit  <   #%2d LAY=%2d [%d:%d] )\n", tid, lay, tid, tt);
    return r;
}

// -------------------------------------------------------------

/**
 * @brief Ищет индекс значения val в массиве arr.
 * @param arr массив (по значению)
 * @param val искомое значение
 * @return индекс или -1, если не найдено
 */
int Pack81Huff::FindIndexOfInt(std::vector<int> arr, int val) {
    std::vector<int>::iterator it = std::find(arr.begin(), arr.end(), val);
    return (it != arr.end()) ? std::distance(arr.begin(), it) : -1;
}

// -------------------------------------------------------------
// Calc : Spectrum
// -------------------------------------------------------------

/**
 * @brief Готовит локальный спектр по локальным RepPoint.
 * @param pck структура упаковываемого блока
 * @param keys глобальная база ключей
 * @param repslocal локальные RepPoint-последовательности
 * @return vok при успехе, иначе код ошибки
 */
verr Pack81Huff::PrepareLocalSpectrum(sPck *pck, const KeysDB &keys,
                                  const RepCounter &repslocal) {

    if (!repslocal.size())
        return verrmsg(100, "Unhandled localreps zero array");

    _keysarr.clear();
    _valsarr.clear();

    _repcnt = 0;

    // Calc Spectrum
    for (int i = 0; i < repslocal.size(); i++) {

        const RepPoint &rep = repslocal[i];
        const sKey &k = keys[rep.keyidx];

        // if( rep->offs != curoffs) return verror(1);
        // dbg.i2txt("repidx: %d @ %.6d\n", repidx, curoffs);

        int keyidxlcl = FindIndexOfInt(_keysarr, rep.keyidx);
        if (keyidxlcl == -1) {
            keyidxlcl = _keysarr.size();
            _keysarr.push_back(rep.keyidx);
        }

        ooo[keyidxlcl].v += k.symlen;
        _repcnt++;
    }

    strsvgspc = spc_to_str();

    dump_local_keysarr();
    dump_local_spectrum();

    return vok;
}

// -------------------------------------------------------------
// Spectrum coma separated string
// -------------------------------------------------------------

/**
 * @brief Строит строку спектра, разделённую точками.
 * @return строка вида "v0.v1.v2"
 */
std::string Pack81Huff::spc_to_str() {
    std::string rstr = "";
    for (int i = 0; i < _keysarr.size(); i++) {
        bool last = i == _keysarr.size() - 1;
        int val = ooo[i].v;    // karr[i]
        rstr += std::to_string(val) + (last ? "" : ".");
    }
    return rstr;
}

// -------------------------------------------------------------
// Links Tree : global cnt modified !
// -------------------------------------------------------------

/**
 * @brief Строит дерево Хаффмана из текущего спектра (NLnk до одного корня).
 * @param symscnt число символов
 * @return vok при успехе, иначе код ошибки
 */
verr Pack81Huff::LinkTreeFromSpectrum(uint16_t symscnt) {
    if (gcnt == 1) {           // Monoblock ?
        return verror(151);    // TODO
        // bitptr.PHalf(0); bitptr.PByte(pck->rnt_src[0]);
        return vok;
    }
    while (symscnt-- >= 2)
        NLnk();
    return vok;
}

// -------------------------------------------------------------
// Tree transformation - calc bitpaths
// Global var : arrsymspaths
// -------------------------------------------------------------

/**
 * @brief Вычисляет текстовые пути для всех символов.
 * @param symscount число символов
 * @return вектор путей
 */
std::vector<std::string> Pack81Huff::TransformCalcBitpath(uint16_t symscount) {
    std::vector<std::string> r;
    for (int i = 0; i < symscount; i++) {
        r.push_back(TPath(i));
    }
    return r;
}

// -------------------------------------------------------------
// Bitstream : Store tcode
// -------------------------------------------------------------

/**
 * @brief Записывает TCode в поток bitptr.
 * @return vok при успехе, иначе код ошибки
 */
verr Pack81Huff::bstrm_tcode(VHBitPtr & bitptr) {
    dmpTCode();
    dbghuff.txt(" : ");
    dmpSCode();
    dbghuff.nl();                             // Dump huffman log
    dbgtcode.txtnl(tcode.asstr().c_str());    // dump Dcodes list log
    const std::vector<uint8_t> tcodebin = tcode.arr();
    uint8_t tcode_l = tcodebin[0];
    if (tcode_l >= 0x80)
        return verror(err_tcode_len);
    bitptr.PByte(tcode_l);
    for (int i = 0; i < tcode_l + 1; i++) {
        uint8_t tt = tcode.tt(i);
        bitptr.P2Bts(tt);
    }
    return vok;
}

// -------------------------------------------------------------
// Bitstream : Store local indexes
// -------------------------------------------------------------

/**
 * @brief Записывает локальные индексы ключей в поток bitptr.
 * @return vok
 */
verr Pack81Huff::bstrm_local_idxs(VHBitPtr & bitptr) {
    // bitptr.PByte( _keysarr.size() );
    dbghuff.I1("bstrm_local_idxs() cnt=%d", _keysarr.size());
    for (int i = 0; i < _keysarr.size(); i++) {
        int idx = _keysarr[i];
        dbghuff.I2("#%2d  %2d", i, idx);
        bitptr.PByte(idx);
    }
    return vok;
}

// -------------------------------------------------------------
// Bitstream : ??
// -------------------------------------------------------------

/**
 * @brief Записывает сжатый huffman-поток данных блока.
 * @param pck  структура упаковываемого блока
 * @param keys глобальная база ключей
 * @param lreps локальные RepPoint-последовательности
 * @return vok при успехе, иначе код ошибки
 */
verr Pack81Huff::bstrm_bstream(
    sPck *pck,
    VHBitPtr & bitptr,
    const KeysDB &keys,
    const RepCounter &lreps) {

    // Syms count
    bitptr.PWord(_repcnt);

    dump_paths(tcode.sizesyms());

    for (int i = 0; i < _repcnt; i++) {
        int lidx = FindIndexOfInt(_keysarr, lreps[i].keyidx);
        if (lidx == -1)
            return verror(1);
        std::string path = TPath(ooo[lidx].s);
        for (char sbit : path) {
            if (sbit == '0')
                bitptr.PBit0();
            else
                bitptr.PBit1();
        }

        //
        if (bitptr.bitscnt() >= F1K * 32) {
            asm("nop");
        }
    }

    // Show path & key
    // dbg.txt(path.c_str()); dbg.txt(" - ");
    // const sKey * pkey = keys.get(kidx);
    // dbg.itxt("#%d  ", kidx);
    // for(int n=0;n<pkey->symlen;n++) dbg.itxt("%.2X ", pkey->keybin[n]);
    // dbg.nl();

    // calcrate(keys);
    // dump_rate(keys);

    return vok;
}

// --------------------------------------------------------------------------

/**
 * 
 */
bool Pack81Huff::GenSVGFromTCode(
    std::string stroutfolder,
    std::string strTCode,
    int blkn) {

    verr vret = VHExtToolTree::CallToolSVGTree(strTCode, "", blkn, stroutfolder);
    if(vret != vok)
        return false;

    return true;
}

/**
 * 
 */
bool Pack81Huff::GenSVGFromSpec(
    std::string stroutfolder,
    std::string strSpc,
    int blkn) {

    verr vret = VHExtToolTree::CallToolSVGTree("", strSpc, blkn, stroutfolder);
    if(vret != vok)
        return false;

    return true;
}

// --------------------------------------------------------------------------

/**
 * @brief Дамп одного элемента спектра.
 * @param i индекс элемента
 */
void Pack81Huff::dump_spcelm(int i) {
    dbghuff.i2txt(" #%d cnt= %d ", i, ooo[i].v);
}

/**
 * @brief Дамп суммарного числа байт по вершинам.
 */
void Pack81Huff::dump_totalb() {
    int s = 0;
    for (int i = 0; i < gcnt; i++) {
        s += ooo[i].v;
    }
    dbghuff.itxt("Total bytes : summ = %d\n", s);
}

/**
 * @brief Дамп шага связывания вершин.
 * @param il индекс левого
 * @param ir индекс правого
 * @param cnt индекс новой вершины
 * @param v её вес
 */
void Pack81Huff::dmpnlnk(int il, int ir, int cnt, int v) {
    dbghuff.i2txt("Link #%2d & #%2d ", il, ir);
    dbghuff.i2txt(" vals[%3d]=%3d\n", cnt, v);
}

/**
 * @brief Дамп всего спектра.
 */
void Pack81Huff::dump_spc() {
    dbghuff.txtnl("dump_spc");
    for (int i = 0; i < gcnt; i++)
        dump_spcelm(i);
    dbghuff.nl();
}

/**
 * @brief Дамп длин путей для первых scnt символов.
 * @param scnt число символов
 */
void Pack81Huff::dump_paths(u8 scnt) {
    dbghuff.txtnl("Bitpath : ");
    for (int i = 0; i < scnt; i++) {
        std::string path = TPath(i);
        dbghuff.i2txt(" #%2d:%d ", i, path.size());
        dbghuff.txt(path.c_str());
        dbghuff.nl();
    }
    dbghuff.nl();
    dbghuff.flush();
}

/**
 * @brief Дамп коэффициента сжатия (байты до/после).
 */
void Pack81Huff::dump_rate() {
    // const KeysDB & keys
    // dbg::i3txt("#%3d  bits_b = %4d bits_a = %4d\n", i, bbits, abits);
    // dbg::i2txt("Original bits  %6d compressed to %6d\n", gbbits, gabits);
    dbghuff.i2txt("Rate: %d to %d bytes ( original vs compressed )\n",
                  gbbits / 8, gabits / 8);
}

/**
 * @brief Дамп TCode в лог.
 */
void Pack81Huff::dmpTCode() {
    std::string strTCode = tcode.asstr();
    dbghuff.txt(strTCode.c_str());
}

/**
 * @brief Дамп SCode в лог.
 */
void Pack81Huff::dmpSCode() {
    std::string strSCode = scode.asstr();
    dbghuff.txt(strSCode.c_str());
}

/**
 * @brief Дамп индексов локально использованных ключей.
 */
void Pack81Huff::dump_local_keysarr() {
    std::string stridxs = "";    // Keys used string
    for (int i = 0; i < _keysarr.size(); i++) {
        bool last = i == _keysarr.size() - 1;
        stridxs += std::to_string(_keysarr[i]) + (last ? "" : ",");
    }
    dbghuff.txt("Local Keys Indexes : ");
    dbghuff.txtnl(stridxs.c_str());
}

/**
 * @brief Дамп значений локального спектра.
 */
void Pack81Huff::dump_local_spectrum() {
    dbghuff.txt("Spcs Values  : ");
    dbghuff.txtnl(strsvgspc);
    for (int i = 0; i < _keysarr.size(); i++) {
        dbghuff.I2("SYM #%2d S=%5d", i, ooo[i].v);
    }
}


// if( vok != calcspc(keys)) return verror(1);

// // Store keys
// verr bstrm_keys( const KeysDB & keys ) {
//     uint8_t kcnt = keys.size();
//     if(kcnt>0x80) return verror(err_kcnt_max);
//     bitptr.PByte(kcnt-1); // Keys count
//     for(int i=0;i<kcnt;i++) { bstrm_key ( keys, ooo[i].s ); }
//     return vok; }

// void setspc(u8 pos, u16 val) { ooo[pos].v = val; }

// verr calcspc (const KeysDB & keys) { clr();
//     if(keys.size() >= 255) return verror(1);
//     for(int i=0; i < keys.size(); i++) { setspc(i, keys.kfreq(i)); }
//     cnt=keys.size(); cnto=cnt;
//     dump_spc(); dump_totalb();
//     return vok; }

// void EXCP_HUFFM(uint8_t errcode) {
//     verrmsg(errcode, "!!! Huffman Exception #%d\n");
//     std::exit(1);
// }
