#pragma once

#include "globaldbg.hpp"
#include "vhlibbitptr.hpp"

#include "pack81keysdb.hpp"
#include "structs/structfileheader.hpp"

class VHPck81OutBitStream {
  public:
    void Setup(uint8_t *ptr);

    VHBitPtr &GetBitPtrObj() { return bptr; }

    void BitstreamWriteHeader(
        uint8_t ver1,
        uint8_t ver2,
        uint8_t opt1,
        uint8_t opt2,
        uint32_t fsizeorig,
        uint32_t crc32,
        uint16_t *pbitscount);

    void WriteResoByte(uint8_t reso, uint8_t v);
    void BitstreamWriteGlobalKeys(const KeysDB &keys_glb);

  private:
    //
    VHBitPtr bptr;

    //
    void WriteKeySingle(const sKey &k);
    void WriteKeyMono(const sKey &k);
    void WriteKeyMulti(const sKey &k);
    void WriteKeyUpst(const sKey &k);

    void WriteKey(const KeysDB &keys, int i);
};
