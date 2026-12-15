#include "outstream.hpp"

static void EXCP_BSTRM(uint8_t errcode) {
    verrmsg(errcode, "!!! Write Bitstream Exception #%d\n");
    std::exit(1);
}

/**
 * 
 */
void VHPck81OutBitStream::Setup(uint8_t *ptr) {
    bptr.set(ptr);
}

/**
 * @brief Writes the PUSHK file header to the bitstream.
 * @param ver1 Major version (header field @c mver).
 * @param ver2 Minor version (header field @c sver).
 * @param opt1 Reserved header option byte (header field @c opt1).
 * @param opt2 Header option byte carrying the source data type
 *        (header field @c opt2).
 * @param fsizeorig Header field @c fsize.
 * @param crc32 Header field @c crc.
 * @param pbitscount Receives the header size in bits.
 */
void VHPck81OutBitStream::BitstreamWriteHeader(
    uint8_t ver1,
    uint8_t ver2,
    uint8_t opt1,
    uint8_t opt2,
    uint32_t fsizeorig,
    uint32_t crc32,
    uint16_t *pbitscount) {

    dbghuff.txtnl("Write Header");

    PushkFileHeaderR010 shdr = {
        .hdr = {'P', 'S', 'H', 'K'},
        .mver = ver1,
        .sver = ver2,
        .opt1 = opt1,
        .opt2 = opt2,
        .fsize = fsizeorig,
        .crc = crc32};

    uint8_t *pptr = (uint8_t *)&shdr;
    for (int i = 0; i < sizeof(shdr); i++)
        bptr.PByte(*pptr++);

    dbghuff.I1("Header size %d bytes", bptr.bytescnt());

    *pbitscount = sizeof(shdr) * 8;
}

/**
 * 
 */
void VHPck81OutBitStream::WriteResoByte(uint8_t reso, uint8_t v) {
    if (!reso || reso > 8) {
        EXCP_BSTRM(1);
    }
    switch (reso) {
    case 8: {
        bptr.PByte(v);
    } break;
    case 7: {
        bptr.P7Bts(v);
    } break;
    case 6: {
        bptr.P6Bts(v);
    } break;
    case 5: {
        bptr.P5Bts(v);
    } break;
    case 4: {
        bptr.PHalf(v);
    } break;
    case 3: {
        bptr.P3Bts(v);
    } break;
    case 2: {
        bptr.P2Bts(v);
    } break;
    case 1: {
        bptr.PBit(v);
    } break;
    default: {
        EXCP_BSTRM(2);
    }
    }
}

/**
 * 
 */

void VHPck81OutBitStream::WriteKeySingle(const sKey &k) {
    bptr.PByte(k.keybin[0]);
}

/**
 * 
 */
void VHPck81OutBitStream::WriteKeyMono(const sKey &k) {
    bptr.P6Bts(k.symlen - 1);
    bptr.PByte(k.keybin[0]);
}

/**
 * 
 */
void VHPck81OutBitStream::WriteKeyMulti(const sKey &k) {
    bptr.P3Bts(k.maxreso - 1);
    bptr.P6Bts(k.symlen - 1);
    for (int n = 0; n < k.symlen; n++)
        WriteResoByte(k.maxreso, k.keybin[n]);
}

/**
 * 
 */
void VHPck81OutBitStream::WriteKeyUpst(const sKey &k) {
    bptr.P6Bts(k.symlen - 1);
    bptr.PByte(k.upsfrom);
    bptr.PByte(k.upsstep);
}

// -------------------------------------------------------------
// Bit stream store key
// -------------------------------------------------------------
// 00 - single byte
// 01 - multibyte mono
// 10 - multibyte
// 11 - upstairs
// -------------------------------------------------------------
void VHPck81OutBitStream::WriteKey(const KeysDB &keys, int i) {
    const sKey &k = keys[i];
    int wdth = k.symlen - 1;
    uint8_t reso = k.maxreso;

    bptr.P2Bts(k.keytype);

    switch (k.keytype) {
    case eKeyTypeSingle:
        WriteKeySingle(k);
        break;
    case eKeyTypeMono:
        WriteKeyMono(k);
        break;
    case eKeyTypeMulti:
        WriteKeyMulti(k);
        break;
    case eKeyTypeUp:
        WriteKeyUpst(k);
        break;
    default: {
        EXCP_BSTRM(3);
    } break;
    }
}

/**
 * Bitstream : Write Global Keys
 */
void VHPck81OutBitStream::BitstreamWriteGlobalKeys(const KeysDB &keys_glb) {

    dbghuff.txtnl("Write global keys");
    uint16_t kcntwr = keys_glb.size() - 1;

    // 65536 max
    bptr.PByte((kcntwr >> 8) & 0xFF);
    bptr.PByte((kcntwr >> 0) & 0xFF);

    for (int i = 0; i < keys_glb.size(); i++)
        WriteKey(keys_glb, i);
}
