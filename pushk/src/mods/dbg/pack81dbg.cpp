#include "pack81dbg.hpp"
#include <cstdio>
#include <locale.h>
#include <stdio.h>

DBG::DBG() {
    setlocale(LC_ALL, "");
}

DBG::~DBG() {
    if (file.is_open())
        file.close();
}

void DBG::flush() {
    if (file.is_open())
        file << std::flush;
    else
        fflush(stdout);
}

void DBG::disiobuff() { setbuf(stdout, NULL); }

void DBG::nl() { lout("\n"); }

void DBG::spc() { lout(" "); }

void DBG::txt(const char *str) { lout(str); }

void DBG::txt(const std::string &str) { txt(str.c_str()); }

void DBG::txtnl(const char *str) {
    txt(str);
    nl();
}
void DBG::txtnl(const std::string &str) { txtnl(str.c_str()); }

void DBG::hx8(uint8_t val) { lout_h8(val); }

void DBG::itxt(const char *txt, int v) { lout_itxt(txt, v); }

void DBG::i1txt(const char *txt, int v) { lout_itxt(txt, v); }

void DBG::i2txt(const char *txt, int v1, int v2) { lout_i2txt(txt, v1, v2); }

void DBG::i3txt(const char *txt, int v1, int v2, int v3) { lout_i3txt(txt, v1, v2, v3); }

void DBG::I1(const char *txt, int v) {
    lout_itxt(txt, v);
    nl();
}
void DBG::I2(const char *txt, int v1, int v2) {
    lout_i2txt(txt, v1, v2);
    nl();
}
void DBG::I3(const char *txt, int v1, int v2, int v3) {
    lout_i3txt(txt, v1, v2, v3);
    nl();
}

void DBG::ftxt(const char *txt, float f) { lout_ftxt(txt, f); }
void DBG::sep() {
    for (int i = 0; i < 16; i++)
        lout("--------");
    nl();
}

/** */
void DBG::mem(const uint8_t *ptr, int wdt, int align) {
    for (int i = 0; i < wdt; i++) {
        hx8(ptr[i]);
        if (i != (wdt - 1))
            spc();
    }
    if (align != -1) {
        int ins = align - wdt;
        for (int i = 0; i < ins; i++) {
            txt("   ");
        }
    }
}

/** */
void DBG::mem(const std::vector<uint8_t> & arr, int align)
{
    mem(arr.data(), arr.size(), align);
}


// wdt		: длинна блока
// cntlim   : ограничение видимой части
// cntsides : количество байтов по краям : [left side ] ... [ right side ]
void DBG::memlim(const uint8_t *ptr, int wdt, int cntlim, int cntsides) {

    if (wdt <= cntlim) {
        for (int z = 0; z < wdt; z++)
            itxt("%.2X ", ptr[z]);
        for (int z = 0; z < (cntlim - wdt); z++)
            txt("   ");
    } else {
        int offsl = 0, offsr = wdt - cntsides - 1, cntmid = cntlim - cntsides * 2;
        for (int z = 0; z < cntsides; z++)
            itxt("%.2X ", ptr[offsl + z]);    // голова
        for (int z = 0; z < cntmid; z++)
            txt(".. ");    // середина
        for (int z = 0; z < cntsides; z++)
            itxt("%.2X ", ptr[offsr + z]);    // хвост
    }
}

void DBG::memblk(const uint8_t *ptr, int w, int icnt) {
    int rows = (w / icnt) + ((w % icnt) ? 1 : 0);
    for (int j = 0; j < rows; j++) {
        int offs = j * icnt;
        int cnt = (j != (rows - 1)) ? icnt : (w - offs);
        lout_i2txt("%8d %8X : ", offs, offs);
        for (int i = 0; i < cnt; i++) {
            uint8_t v = ptr[offs + i];
            if (!(i % 8)) {
                lout(" ");
            }
            lout_itxt("%.2x ", v);
        }
        nl();
    }
    flush();
}

void DBG::memblk(const std::vector<uint8_t> & arr, int icnt)
{
    memblk(arr.data(), arr.size(), icnt);
}


void DBG::memblk16spc(int16_t *ptr, int w, int icnt) {
    int rows = (w / icnt) + ((w % icnt) ? 1 : 0);
    for (int j = 0; j < rows; j++) {
        int offs = j * icnt;
        int cnt = (j != (rows - 1)) ? icnt : (w - offs);
        lout_i2txt("%8d %8X : ", offs, offs);
        for (int i = 0; i < cnt; i++) {
            int16_t v = ptr[offs + i];
            if (!(i % 8))
                lout(" ");
            if (v >= 0)
                lout_itxt("%.2x ", v);
            else
                lout("-- ");
        }
        nl();
    }
    flush();
}

void DBG::arru16(std::string str, std::vector<int> arr) {
    txtnl(str);
    lout_itxt("size=%d ", arr.size());
    for (int i = 0; i < arr.size(); i++) {
        if (!(i % 16))
            nl();
        lout_itxt("%5d ", arr[i]);
    }
    nl();
    flush();
}

void DBG::setfname(std::string fname) {
    if (file.is_open())
        file.close();
    _fname = fname;
    file.open(_fname);
}

void DBG::prnbuf() {
    if (!file.is_open())
        printf("%s", outBuf_.data());
    else {
        file << outBuf_.data();
    }
}

void DBG::lout(const char *txt) {
    snprintf(outBuf_.data(), kOutBufMax, "%s", txt);
    prnbuf();
}

void DBG::lout_h8(uint8_t val) {
    snprintf(outBuf_.data(), kOutBufMax, "%.2X", val);
    prnbuf();
}

void DBG::lout_itxt(const char *txt, int v) {
    snprintf(outBuf_.data(), kOutBufMax, txt, v);
    prnbuf();
}

void DBG::lout_i2txt(const char *txt, int v1, int v2) {
    snprintf(outBuf_.data(), kOutBufMax, txt, v1, v2);
    prnbuf();
}

void DBG::lout_i3txt(const char *txt, int v1, int v2, int v3) {
    snprintf(outBuf_.data(), kOutBufMax, txt, v1, v2, v3);
    prnbuf();
}

void DBG::lout_ftxt(const char *txt, float v) {
    snprintf(outBuf_.data(), kOutBufMax, txt, v);
    prnbuf();
}
