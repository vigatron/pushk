#include "vhplatform.hpp"
#include "vhlibbitptr.hpp"
#include <cstdio>

static void dmp(const char *txt)        { printf("%s", txt); }
static void dmp(int v)                  { printf("%X ", v); }
static void dmp(const char *txt, int v) { printf("%-5s %X\n", txt, v);}
static void dmpnl()                     { printf("\n"); }


int main() {

    uint8_t buff[32];

    // Инициализация
    VHBitPtr bitptr;
    bitptr.set(buff, 3);

    // Шаблон 101
    bitptr.PBit(1);
    bitptr.PBit(0);
    bitptr.PBit(1);

    // запись двойных битов
    for(int i=0; i <  4; i++)
        bitptr.P2Bts(i);

    // запись полубайтов, 4 бита
    for(int i=0; i < 16; i++)
        bitptr.PHalf(i);

    // запись байтов
    bitptr.PByte(0xAA);
    bitptr.PByte(0x55);

    // запись слов
    bitptr.PWord(0x0010);
    bitptr.PWord(0x1112);

    // Шаблон 010
    bitptr.PBit(0);
    bitptr.PBit(1);
    bitptr.PBit(0);

    // read data
    bitptr.setr(true);

    dmp("b1  ");    dmp(bitptr.GBit()); dmp(bitptr.GBit()); dmp(bitptr.GBit()); dmpnl();
    dmp("bW  ");    dmp(bitptr.GWord()); dmp(bitptr.GWord()); dmpnl();
    dmp("b8  ");    dmp(bitptr.GByte()); dmp(bitptr.GByte()); dmpnl();
    dmp("b4  ");    for(int i=0; i<16; i++) dmp(bitptr.GHalf()); dmpnl();
    dmp("b2  ");    for(int i=0; i <4; i++) dmp(bitptr.G2bts());
    dmp("b1  ");    dmp(bitptr.GBit()); dmp(bitptr.GBit()); dmp(bitptr.GBit()); dmpnl();
    
    dmpnl();
    dmpnl();
    dmpnl();

    return 0;
}
