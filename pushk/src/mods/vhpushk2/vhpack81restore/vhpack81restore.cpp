#include "vhpack81restore.hpp"
#include "dbg/globaldbg.hpp"
#include "dbg/dbgclasses.hpp"

#include <cstring>
#include <iterator>  // std::size

#include "vhbits.hpp"

#include "vhpack81pipeline.hpp"
#include "vhpushk2/vhpack81crc32/vhpack81crc32.hpp"
#include "tools/vhexttool1move/vhexttool1move.hpp"
#include "tools/vhexttool3rdrop/vhexttool3rdrop.hpp"

#include "log/logkeyslist/logkeyslist.hpp"

/**
 * @brief Reads and validates the PUSHK file header from an open file.
 *
 * @details Reads the on-disk PushkFileHeaderR010 from the beginning of the
 *          file and validates the magic signature ("PSHK"), the major
 *          version (mver == 0) and the minor version (sver == 1).
 *          On success the header is kept in the member hdr.
 *
 * @param file File opened in read mode; the header is read from offset 0.
 * @return vok on success, error code on validation/I/O failure.
 */
verr VHPack81Restore::LoadHeader(VHFile &file)
{
    if (!file.read((uint8_t *)&hdr, sizeof(hdr), 0))
        return verrmsgi(verrWrongHeader, "File I/O read issue");

    if (memcmp(hdr.hdr, "PSHK", sizeof(hdr.hdr)) != 0)
        return verrmsgi(verrWrongHeader, "Wrong magic signature");

    if (hdr.mver != 0 || hdr.sver != 1)
        return verrmsgi(verrWrongHeader, "Unsupported header version");

    return vok;
}

/**
 * @brief Returns a human-readable text name for a PUSHK v81 data type.
 *
 * @param dType Data type byte from the file header (DataArrType value).
 * @return Text name of the data type, "unknown" for out-of-range values.
 */
std::string VHPack81Restore::dataTypeAsText(uint8_t dType)
{
    switch (static_cast<DataArrType>(dType))
    {
        case DataArrType::Def:        return "def";
        case DataArrType::CellsStd:   return "cells_std";
        case DataArrType::CellsVGrad: return "cells_vrt";
        case DataArrType::ZxScr:      return "zxscr";
        case DataArrType::Xsvf:       return "xsvf";
        case DataArrType::Bf16:       return "bf16";
        default:                      return "unknown";
    }
}

/**
 * @brief Reads the file content (without the header) into a byte array.
 *
 * @details Reads @p contentsize bytes starting right after the on-disk
 *          PushkFileHeaderR010 header into a newly allocated vector.
 *
 * @param contentsize Number of payload bytes to read (file size minus header size).
 * @param file File opened in read mode, positioned after LoadHeader().
 * @return Vector with the file content, empty vector on I/O failure
 *         or when contentsize is zero.
 */
std::vector<uint8_t> VHPack81Restore::ReadFileContent(uint32_t contentsize, VHFile & file)
{
    if (contentsize == 0)
        return std::vector<uint8_t>();

    std::vector<uint8_t> arrdst;
    arrdst.resize(contentsize);

    if (!file.read(arrdst.data(), contentsize, sizeof(PushkFileHeaderR010)))
        return std::vector<uint8_t>();

    return arrdst;
}

/**
 * @brief Calculates the actual CRC32 of the content and compares it with hdrcrc.
 *
 * @details Computes the CRC32 (VHPack81CRC32) over the content array read
 *          from the file and compares the result with the value stored
 *          in the header field crc.
 *
 * @param arrcontent Content array read by ReadFileContent().
 * @param hdrcrc Expected CRC32 value from the file header (hdr.crc).
 * @return vok when the values match, verrCrcMismatch error otherwise.
 */
verr VHPack81Restore::CheckSourceFileCRC32(const std::vector<uint8_t> & arrcontent, uint32_t hdrcrc)
{
    uint32_t factcrc = VHPack81CRC32::CalcBlockCRC32(arrcontent.data(), arrcontent.size());

    dbg.I2("Content CRC32 expected / actual: %08x / %08x", hdrcrc, factcrc);

    if (factcrc != hdrcrc)
        return verrmsgi(verrCrcMismatch, "Content CRC32 mismatch");

    return vok;
}

/**
 * @brief Reads the number of data blocks from the container content prefix.
 *
 * @details The content prefix starts with a single byte holding the number
 *          of data blocks (tracks) stored in the container.
 *
 * @param arrcontent Content array read by ReadFileContent().
 * @return Number of data blocks, 0 when the content array is empty.
 */
size_t VHPack81Restore::ReadDataBlocksCount(const std::vector<uint8_t> & arrcontent)
{
    if (arrcontent.empty())
        return 0;

    return arrcontent[0];
}

/**
 * @brief Reads the data block sizes array from the container content prefix.
 *
 * @details The content prefix has the layout 1 + 2*N bytes: the first byte
 *          is the number of blocks N, followed by an array of uint16_t
 *          little-endian block sizes in bytes. Validates that the prefix
 *          fits into the content, that no block size is zero and that the
 *          sum of the sizes together with the prefix covers the whole
 *          content array (mirrors VHPushK2::SerializeTracksInfoCountAndSizes).
 *
 * @param arrcontent Content array read by ReadFileContent().
 * @return Vector with the block sizes, empty vector on any validation
 *         failure (caller maps it to verrInvalidBlockSizes).
 */
std::vector<uint16_t> VHPack81Restore::ReadDataBlockSizes(const std::vector<uint8_t> & arrcontent)
{
    const size_t blockscount = ReadDataBlocksCount(arrcontent);
    if (blockscount == 0)
        return std::vector<uint16_t>();

    const size_t prefixsize = 1 + 2 * blockscount;
    if (arrcontent.size() < prefixsize)
        return std::vector<uint16_t>();

    std::vector<uint16_t> arrsizes;
    arrsizes.reserve(blockscount);

    size_t totalsize = 0;
    for (size_t blkidx = 0; blkidx < blockscount; blkidx++)
    {
        const size_t off = 1 + 2 * blkidx;
        const uint16_t bsize = (uint16_t)(arrcontent[off] | ((uint16_t)arrcontent[off + 1] << 8));

        if (bsize == 0)
            return std::vector<uint16_t>();

        totalsize += bsize;
        arrsizes.push_back(bsize);
    }

    if (totalsize + prefixsize != arrcontent.size())
        return std::vector<uint16_t>();

    for (size_t blkidx = 0; blkidx < arrsizes.size(); blkidx++)
        dbg.I2("Data block %d size %d bytes", (int)blkidx, (int)arrsizes[blkidx]);

    dbg.I1("Summ of data blocks sizes %d bytes", (int)totalsize);

    return arrsizes;
}

/**
 * @brief Раскладывает блоки данных контейнера по трекам конвейера.
 *
 * @details Блоки данных контейнера хранятся в том же порядке, в котором
 *          pack-сторона сериализовала финальные треки
 *          (VHPack81Pipeline::GetPipelineSerializedBlocks()), поэтому блок
 *          с индексом i записывается в трек arrSerializedTracks[i].
 *          Layout контента: [1 байт: N][N × uint16_t LE: размеры блоков]
 *          [данные блоков]. Треки 0..15 очищаются перед раскладкой, чтобы
 *          не сохранять содержимое предыдущего вызова.
 *
 * @param dType Тип данных контейнера (DataArrType).
 * @param arrcontent Контент контейнера, прочитанный ReadFileContent().
 * @return vok при успехе; verrInvalidBlockSizes — префикс/размеры невалидны;
 *         verrInvalidDataType — для типа нет списка сериализуемых треков;
 *         verrSerializedTracksMismatch — число блоков не совпало с числом
 *         сериализуемых треков; verrInvalidTrackId — некорректный id трека
 *         в пресете.
 */
verr VHPack81Restore::ReadDataBlockAsTracks(uint8_t dType, const std::vector<uint8_t> & arrcontent)
{
    std::vector<uint16_t> arrBlockSizes = ReadDataBlockSizes(arrcontent);
    if (arrBlockSizes.empty())
        return verrmsgi(verrInvalidBlockSizes, "Wrong datablock sizes");

    const std::vector<uint8_t> arrSerializedTracks =
        VHPack81Pipeline::GetPipelineSerializedBlocks(static_cast<DataArrType>(dType));
    if (arrSerializedTracks.empty())
        return verrmsgi(verrInvalidDataType, "No serialized tracks for data type");

    if (arrSerializedTracks.size() != arrBlockSizes.size())
        return verrmsgi(verrSerializedTracksMismatch,
                        "Serialized tracks count " + std::to_string(arrSerializedTracks.size()) +
                        " does not match data blocks count " + std::to_string(arrBlockSizes.size()));

    dbg.I1("Data blocks count %d", (int)arrBlockSizes.size());

    // Сброс возможного содержимого предыдущего вызова
    for (VHPack81Track &track : arrTracks)
        track.SetContent(std::vector<uint8_t>());

    // Данные блоков начинаются сразу после префикса 1 + 2*N
    size_t offset = 1 + 2 * arrBlockSizes.size();

    for (size_t blkidx = 0; blkidx < arrBlockSizes.size(); blkidx++)
    {
        const uint8_t trackId = arrSerializedTracks[blkidx];
        if (trackId == 0 || trackId >= std::size(arrTracks))
            return verrmsgi(verrInvalidTrackId,
                            "Invalid serialized track id " + std::to_string((int)trackId));

        const size_t blocksize = arrBlockSizes[blkidx];
        if (offset + blocksize > arrcontent.size())
            return verrmsgi(verrInvalidBlockSizes, "Data block out of content bounds");

        const std::vector<uint8_t> arrblock(arrcontent.begin() + offset,
                                            arrcontent.begin() + offset + blocksize);
        arrTracks[trackId].SetContent(arrblock);
        offset += blocksize;

        dbg.I2("Track %d content size %d bytes", (int)trackId, (int)blocksize);
    }

    dbg.I1("Summ of restored tracks content size %d bytes", (int)(offset - (1 + 2 * arrBlockSizes.size())));

    return vok;
}

/**
 * @brief Восстанавливает таблицу глобальных ключей `tblgkeys` из битового префикса трека.
 *
 * @details Формат области GKeys (MSB-first) пишет
 *          `VHPck81OutBitStream::BitstreamWriteGlobalKeys()`: 2 байта
 *          `count - 1`, затем для каждого ключа 2 бита типа и тело ключа.
 *          После разбора заполняются `tblgkeys`, `gkeysbits` (точное число
 *          потреблённых бит) и `huffstartbits` (байт-выровненный старт
 *          Huffman-потока). Восстановленный список выводится в `dbggkeys`
 *          через `LOGKeysList()`.
 *
 * @param bs Читатель, привязанный к содержимому трека (позиция 0, `Setup`).
 * @return vok при успехе; verrGKeysTruncated — пустой поток или ключ
 *         выходит за границы; verrGKeysEntry — недопустимый тип ключа.
 */
verr VHPack81Restore::RecoverGlobalKeys(VHPack81InBitStream &bs)
{
    gkeysbits = 0;
    huffstartbits = 0;
    tblgkeys.clear();

    if (bs.BitsTotal() == 0)
        return verrmsgi(verrGKeysTruncated, "Empty G-Keys area");

    // В потоке хранится count - 1 (VHPck81OutBitStream::BitstreamWriteGlobalKeys)
    const uint32_t keyscount = (uint32_t)bs.GWord() + 1;
    if (bs.IsOverflow())
        return verrmsgi(verrGKeysTruncated, "G-Keys count is out of stream");

    dbggkeys.I1("Global keys count : %d", (int)keyscount);

    for (uint32_t keyidx = 0; keyidx < keyscount; keyidx++)
    {
        const uint8_t ktype = bs.G2Bits();
        sKey key{};

        verr vRetCodeKey = vok;
        switch ((enKeyType)ktype)
        {
            case eKeyTypeSingle: vRetCodeKey = ReadKeySingle(bs, key); break;
            case eKeyTypeMono:   vRetCodeKey = ReadKeyMono(bs, key);   break;
            case eKeyTypeMulti:  vRetCodeKey = ReadKeyMulti(bs, key);  break;
            case eKeyTypeUp:     vRetCodeKey = ReadKeyUpst(bs, key);   break;
            default:
                return verrmsgi(verrGKeysEntry,
                                "Invalid G-Key type " + std::to_string((int)ktype));
        }

        if (vRetCodeKey != vok || bs.IsOverflow())
        {
            tblgkeys.clear();
            return verrmsgi(verrGKeysTruncated,
                            "G-Key #" + std::to_string((int)keyidx) + " is out of stream");
        }

        // sortidx назначается по позиции ключа, как на pack-стороне (SortByRate)
        key.sortidx = (uint8_t)keyidx;
        tblgkeys.add(key);
    }

    gkeysbits = (uint32_t)bs.BitsCount();
    huffstartbits = (uint32_t)(VHBits::RoundBytes(gkeysbits) * 8);

    dbggkeys.I3("G-Keys area : %d bits (%d bytes), Huffman starts at bit %d",
                (int)gkeysbits, (int)bs.BytesCount(), (int)huffstartbits);

    LOGKeysList(eLogGroup_gkeys, tblgkeys, false, false);

    return vok;
}

/**
 * @brief Читает тело ключа типа single: один байт.
 * @param bs Читатель битового потока, позиционированный на тело ключа.
 * @param key Приёмник ключа (обнулён вызывающим).
 * @return vok при успехе.
 */
verr VHPack81Restore::ReadKeySingle(VHPack81InBitStream & bs, sKey & key)
{
    key.symlen = 1;
    key.keytype = (uint8_t)eKeyTypeSingle;
    key.keybin[0] = bs.GByte();
    key.maxreso = VHBits::MemBlockMaxReso(key.keybin, key.symlen);

    return vok;
}

/**
 * @brief Читает тело ключа типа mono: длина (6 бит) и повторяемый байт.
 * @param bs Читатель битового потока, позиционированный на тело ключа.
 * @param key Приёмник ключа (обнулён вызывающим).
 * @return vok при успехе.
 */
verr VHPack81Restore::ReadKeyMono(VHPack81InBitStream & bs, sKey & key)
{
    key.symlen = (uint8_t)(bs.G6Bits() + 1);
    key.keytype = (uint8_t)eKeyTypeMono;

    const uint8_t byteval = bs.GByte();
    for (uint8_t n = 0; n < key.symlen; n++)
        key.keybin[n] = byteval;

    key.maxreso = VHBits::MemBlockMaxReso(key.keybin, key.symlen);

    return vok;
}

/**
 * @brief Читает тело ключа типа multi: разрядность (3 бита), длина (6 бит), байты.
 * @param bs Читатель битового потока, позиционированный на тело ключа.
 * @param key Приёмник ключа (обнулён вызывающим).
 * @return vok при успехе.
 */
verr VHPack81Restore::ReadKeyMulti(VHPack81InBitStream & bs, sKey & key)
{
    // В потоке хранится maxreso - 1
    const uint8_t reso = (uint8_t)(bs.G3Bits() + 1);

    key.symlen = (uint8_t)(bs.G6Bits() + 1);
    key.keytype = (uint8_t)eKeyTypeMulti;
    key.maxreso = reso;

    for (uint8_t n = 0; n < key.symlen; n++)
        key.keybin[n] = bs.GReso(reso);

    // При выходе за поток значение не проверяем: ошибку фиксирует вызывающий
    if (!bs.IsOverflow())
    {
        const uint8_t factreso = VHBits::MemBlockMaxReso(key.keybin, key.symlen);
        if (factreso != reso)
            dbggkeys.I2("G-Key maxreso mismatch: wire %d, calculated %d",
                        (int)reso, (int)factreso);
    }

    return vok;
}

/**
 * @brief Читает тело ключа типа upstairs: длина (6 бит), from, step.
 * @param bs Читатель битового потока, позиционированный на тело ключа.
 * @param key Приёмник ключа (обнулён вызывающим).
 * @return vok при успехе.
 */
verr VHPack81Restore::ReadKeyUpst(VHPack81InBitStream & bs, sKey & key)
{
    key.symlen = (uint8_t)(bs.G6Bits() + 1);
    key.keytype = (uint8_t)eKeyTypeUp;
    key.upsfrom = bs.GByte();
    key.upsstep = bs.GByte();

    for (uint8_t n = 0; n < key.symlen; n++)
        key.keybin[n] = (uint8_t)(key.upsfrom + n * key.upsstep);

    key.maxreso = VHBits::MemBlockMaxReso(key.keybin, key.symlen);

    return vok;
}


/**
 * @brief Размер блока кодирования Huffman для оператора `HuffPack*`.
 * @param opid Идентификатор оператора конвейера.
 * @return 256/512/1024 для `HuffPack256/512/1024`, иначе 0.
 */
uint16_t VHPack81Restore::HuffmanBlockSize(OperatorID opid)
{
    switch (opid)
    {
        case OperatorID::HuffPack256:  return 256;
        case OperatorID::HuffPack512:  return 512;
        case OperatorID::HuffPack1024: return 1024;
        default:
            return 0;
    }
}

/**
 * @brief Размер блока RDROP для оператора `CellsRDrop*`.
 * @param opid Идентификатор оператора конвейера.
 * @return 32/64/2048 для `CellsRDrop32/64/2048`, иначе 0.
 */
uint16_t VHPack81Restore::RDropBlockSize(OperatorID opid)
{
    switch (opid)
    {
        case OperatorID::CellsRDrop32:   return 32;
        case OperatorID::CellsRDrop64:   return 64;
        case OperatorID::CellsRDrop2048: return 2048;
        default:
            return 0;
    }
}

/**
 * @brief Восстанавливает трек `restored_track_id` из Huffman-потока трека `packed_track_id`.
 *
 * @details Читает область GKeys, выравнивает позицию до байта
 *          (`huffstartbits`) и декодирует Huffman-блоки в отдельный буфер,
 *          который записывается в целевой трек только по завершении.
 *
 * @param packed_track_id Трек с упакованным содержимым (выход `HuffPack*`).
 * @param restored_track_id Трек-приёмник восстановленных данных.
 * @param bsize Размер блока кодирования оператора (256/512/1024), 0 — без проверки.
 * @return vok при успехе; коды ошибок GKeys/Huffman-потока.
 */
verr VHPack81Restore::UnpackHuffman(uint8_t packed_track_id, uint8_t restored_track_id, uint16_t bsize)
{
    if (packed_track_id >= std::size(arrTracks) || restored_track_id >= std::size(arrTracks))
        return verrmsgi(verrInvalidTrackId, "Invalid Huffman track id");

    // Копия нужна, т.к. читатель держит указатель внутрь содержимого трека,
    // а целевой трек может совпасть с источником
    std::vector<uint8_t> arrstream = arrTracks[packed_track_id].GetContent();
    if (arrstream.empty())
        return verrmsgi(verrHuffStream, "Empty packed track");

    VHPack81InBitStream bs;
    bs.Setup(arrstream);

    verr vRetCodeRecoverGKeys = RecoverGlobalKeys(bs);
    if (vRetCodeRecoverGKeys != vok)
        return vRetCodeRecoverGKeys;

    // GKeys и Huffman склеены как байтовые массивы: старт Huffman — huffstartbits
    if (!bs.AlignByte() || (uint32_t)bs.BitsCount() != huffstartbits)
        return verrmsgi(verrHuffStream, "Huffman stream alignment issue");

    std::vector<uint8_t> arrout;
    verr vRetCodeBlocks = DecodeHuffmanBlocks(bs, arrout, bsize);
    if (vRetCodeBlocks != vok)
        return vRetCodeBlocks;

    arrTracks[restored_track_id].SetContent(arrout);
    dbg.I2("Huffman restored track %d : %d bytes", (int)restored_track_id, (int)arrout.size());

    if (!arrout.empty())
        dbg.I2("Huffman restored track %d CRC32 : %08X",
               (int)restored_track_id,
               (int)VHPack81CRC32::CalcBlockCRC32(arrout.data(), arrout.size()));

    return vok;
}

/**
 * @brief Декодирует все Huffman-блоки потока в `arrout`.
 * @param bs Читатель, позиционированный на первый блок Huffman-потока.
 * @param arrout Приёмник восстановленных байтов (накапливается).
 * @param bsize Предел размера одного блока в байтах, 0 — без проверки.
 * @return vok при успехе; коды ошибок блока или verrHuffStream.
 */
verr VHPack81Restore::DecodeHuffmanBlocks(VHPack81InBitStream &bs, std::vector<uint8_t> &arrout, uint16_t bsize)
{
    size_t blockscnt = 0;

    // Правило §7.4: пока остаётся >= 8 бит — читаем следующий блок
    while (bs.BitsTotal() - bs.BitsCount() >= 8)
    {
        const size_t blockstart = bs.BitsCount();
        const size_t outstart = arrout.size();

        verr vRetCodeBlock = DecodeHuffmanBlock(bs, arrout);
        if (vRetCodeBlock != vok)
            return vRetCodeBlock;

        if (bs.IsOverflow())
            return verrmsgi(verrHuffStream, "Huffman block is out of stream");

        const size_t outsize = arrout.size() - outstart;
        if (bsize != 0 && outsize > bsize)
            return verrmsgi(verrHuffStream,
                            "Huffman block #" + std::to_string((int)blockscnt) +
                            " exceeds block size " + std::to_string((int)bsize));

        dbghuff.I3("Huffman block #%d : %d bytes, %d bits",
                   (int)blockscnt, (int)outsize, (int)(bs.BitsCount() - blockstart));
        blockscnt++;
    }

    if (blockscnt == 0)
        return verrmsgi(verrHuffStream, "Empty Huffman stream");

    dbghuff.I3("Huffman stream : %d blocks, %d bytes, %d tail bits",
               (int)blockscnt, (int)arrout.size(), (int)(bs.BitsTotal() - bs.BitsCount()));

    return vok;
}

/**
 * @brief Декодирует один Huffman-блок.
 * @param bs Читатель, позиционированный на начало блока.
 * @param arrout Приёмник восстановленных байтов (накапливается).
 * @return vok при успехе; verrLocalIdx/verrTcodeStream/verrHuffStream.
 */
verr VHPack81Restore::DecodeHuffmanBlock(VHPack81InBitStream &bs, std::vector<uint8_t> &arrout)
{
    // Ветка A = 0: блок из одного повтора, счётчик не пишется
    if (bs.GBit() == 0)
        return AppendKey(bs.GByte(), 1, arrout);

    // Ветка A = 1, B = 0: один ключ и 8-битный счётчик повторов
    if (bs.GBit() == 0)
    {
        const uint8_t repscnt = bs.GByte();
        const uint8_t keyidx = bs.GByte();
        return AppendKey(keyidx, repscnt, arrout);
    }

    // Ветка A = 1, B = 1: TCode + local idx + пути
    return DecodeHuffmanTreeBlock(bs, arrout);
}

/**
 * @brief Декодирует ветку `A = 1, B = 1`: TCode → local idx → пути.
 * @param bs Читатель, позиционированный на байт `tcodeN - 1`.
 * @param arrout Приёмник восстановленных байтов (накапливается).
 * @return vok при успехе; verrTcodeStream/verrLocalIdx/verrHuffStream.
 */
verr VHPack81Restore::DecodeHuffmanTreeBlock(VHPack81InBitStream &bs, std::vector<uint8_t> &arrout)
{
    std::vector<uint8_t> arrtcode;
    uint16_t entries = 0;

    verr vRetCodeTcode = ReadTcode(bs, arrtcode, entries);
    if (vRetCodeTcode != vok)
        return vRetCodeTcode;

    sHuffmanTree tree;
    verr vRetCodeTree = BuildTreeFromTCode(arrtcode, tree);
    if (vRetCodeTree != vok)
        return vRetCodeTree;

    // local idx: по байту на лист, значение — глобальный индекс ключа
    std::vector<uint8_t> arrlocalidx;
    arrlocalidx.reserve(tree.leaves);
    for (uint16_t n = 0; n < tree.leaves; n++)
        arrlocalidx.push_back(bs.GByte());

    const uint16_t repscnt = bs.GWord();
    if (bs.IsOverflow())
        return verrmsgi(verrHuffStream, "Huffman tree block header is out of stream");

    dbghuff.I3("Huffman tree block : %d entries, %d leaves, %d reps",
               (int)entries, (int)tree.leaves, (int)repscnt);

    return DecodeTreePaths(bs, tree, arrlocalidx, repscnt, arrout);
}

/**
 * @brief Читает TCode блока: байт `tcodeN - 1` и `tcodeN` двухбитных узлов.
 * @param bs Читатель, позиционированный на байт `tcodeN - 1`.
 * @param arrtcode Приёмник кодов узлов.
 * @param entries Приёмник числа внутренних узлов (`tcodeN`).
 * @return vok при успехе; verrTcodeStream — длина вне потока или `>= 0x80`.
 */
verr VHPack81Restore::ReadTcode(VHPack81InBitStream &bs, std::vector<uint8_t> &arrtcode, uint16_t &entries)
{
    const uint8_t tcodem1 = bs.GByte();    // в потоке tcodeN - 1
    if (bs.IsOverflow())
        return verrmsgi(verrTcodeStream, "TCode length is out of stream");

    if (tcodem1 >= 0x80)
        return verrmsgi(verrTcodeStream, "TCode length limit is exceeded");

    entries = (uint16_t)tcodem1 + 1;
    arrtcode.clear();
    arrtcode.reserve(entries);

    for (uint16_t n = 0; n < entries; n++)
        arrtcode.push_back(bs.G2Bits());

    if (bs.IsOverflow())
        return verrmsgi(verrTcodeStream, "TCode nodes are out of stream");

    return vok;
}

/**
 * @brief Строит дерево из TCode с нумерацией листьев, совпадающей с encoder.
 * @param arrtcode Коды узлов, прочитанные `ReadTcode()`.
 * @param tree Приёмник дерева.
 * @return vok при успехе; verrTcodeStream — форма/инварианты нарушены.
 */
verr VHPack81Restore::BuildTreeFromTCode(const std::vector<uint8_t> &arrtcode, sHuffmanTree &tree)
{
    if (arrtcode.empty())
        return verrmsgi(verrTcodeStream, "Empty TCode");

    // Веса узлов: F = 2, L = 1, R = 1, B = 0; для полного дерева #leaves = tcodeN + 1
    uint32_t leaves = 0;
    for (uint8_t tt : arrtcode)
    {
        if (tt > (uint8_t)eHuffNodeB)
            return verrmsgi(verrTcodeStream, "Invalid TCode node type");

        leaves += (tt == eHuffNodeB) ? 0 : ((tt == eHuffNodeF) ? 2 : 1);
    }

    if ((leaves != arrtcode.size() + 1) || (leaves > kHuffmanMaxLeaves))
        return verrmsgi(verrTcodeStream, "TCode leaves count mismatch");

    tree.leaves = (uint16_t)leaves;
    tree.entries = (uint16_t)arrtcode.size();
    tree.leafnum = 0;

    const uint16_t nodescnt = (uint16_t)(tree.leaves + tree.entries);
    tree.left.assign(nodescnt, 0);
    tree.right.assign(nodescnt, 0);

    // Корень — последний узел; листья занимают индексы 0..#leaves-1
    size_t tcidx = 0;
    uint16_t nextfree = (uint16_t)(nodescnt - 1);
    verr vRetCodeNode = BuildTreeNode(nextfree, tcidx, arrtcode, tree, nextfree);
    if (vRetCodeNode != vok)
        return vRetCodeNode;

    if ((tcidx != arrtcode.size()) || (tree.leafnum != tree.leaves))
        return verrmsgi(verrTcodeStream, "TCode is not fully consumed");

    return vok;
}

/**
 * @brief Рекурсивно разбирает один узел TCode в preorder.
 * @param nodeid Индекс текущего (внутреннего) узла дерева.
 * @param tcidx Текущая позиция в `arrtcode` (сквозной счётчик обхода).
 * @param arrtcode Коды узлов блока.
 * @param tree Строящееся дерево.
 * @param nextfree Свободный индекс внутреннего узла для следующего потомка.
 * @return vok при успехе; verrTcodeStream — выход за границы/конец TCode.
 */
verr VHPack81Restore::BuildTreeNode(
    uint16_t nodeid,
    size_t &tcidx,
    const std::vector<uint8_t> &arrtcode,
    sHuffmanTree &tree,
    uint16_t &nextfree)
{
    if ((nodeid < tree.leaves) || (nodeid >= tree.left.size()))
        return verrmsgi(verrTcodeStream, "TCode internal node id is out of range");

    if (tcidx >= arrtcode.size())
        return verrmsgi(verrTcodeStream, "TCode is truncated");

    const uint8_t tt = arrtcode[tcidx++];
    nextfree = nodeid;

    switch ((enHuffmanNode)tt)
    {
        case eHuffNodeF:
            tree.left[nodeid] = tree.leafnum++;
            tree.right[nodeid] = tree.leafnum++;
            break;

        case eHuffNodeL:
            tree.right[nodeid] = tree.leafnum++;    // сначала нумеруется правый лист
            nextfree = (uint16_t)(nextfree - 1);
            tree.left[nodeid] = nextfree;
            return BuildTreeNode(nextfree, tcidx, arrtcode, tree, nextfree);

        case eHuffNodeR:
            tree.left[nodeid] = tree.leafnum++;     // сначала нумеруется левый лист
            nextfree = (uint16_t)(nextfree - 1);
            tree.right[nodeid] = nextfree;
            return BuildTreeNode(nextfree, tcidx, arrtcode, tree, nextfree);

        case eHuffNodeB:
        {
            nextfree = (uint16_t)(nextfree - 1);
            tree.left[nodeid] = nextfree;

            verr vRetCodeLeft = BuildTreeNode(nextfree, tcidx, arrtcode, tree, nextfree);
            if (vRetCodeLeft != vok)
                return vRetCodeLeft;

            nextfree = (uint16_t)(nextfree - 1);
            tree.right[nodeid] = nextfree;
            return BuildTreeNode(nextfree, tcidx, arrtcode, tree, nextfree);
        }

        default:
            return verrmsgi(verrTcodeStream, "Invalid TCode node type");
    }

    return vok;
}

/**
 * @brief Декодирует пути `repscnt` повторов по готовому дереву.
 * @param bs Читатель, позиционированный на первый бит путей.
 * @param tree Дерево блока.
 * @param arrlocalidx Массив local idx (глобальные индексы `tblgkeys`) по листьям.
 * @param repscnt Число повторов в блоке.
 * @param arrout Приёмник восстановленных байтов (накапливается).
 * @return vok при успехе; verrLocalIdx/verrTcodeStream/verrHuffStream.
 */
verr VHPack81Restore::DecodeTreePaths(
    VHPack81InBitStream &bs,
    const sHuffmanTree &tree,
    const std::vector<uint8_t> &arrlocalidx,
    uint16_t repscnt,
    std::vector<uint8_t> &arrout)
{
    const uint16_t rootid = (uint16_t)(tree.left.size() - 1);

    for (uint16_t rep = 0; rep < repscnt; rep++)
    {
        uint16_t nodeid = rootid;

        // Узлы 0..#leaves-1 — листья; остальные — внутренние
        while (nodeid >= tree.leaves)
        {
            if (bs.IsOverflow())
                return verrmsgi(verrHuffStream, "Huffman path is out of stream");

            nodeid = bs.GBit() ? tree.right[nodeid] : tree.left[nodeid];
            if (nodeid >= tree.left.size())
                return verrmsgi(verrTcodeStream, "Huffman tree link is out of range");
        }

        verr vRetCodeKey = AppendKey(arrlocalidx[nodeid], 1, arrout);
        if (vRetCodeKey != vok)
            return vRetCodeKey;
    }

    if (bs.IsOverflow())
        return verrmsgi(verrHuffStream, "Huffman paths are out of stream");

    return vok;
}

/**
 * @brief Дописывает в `arrout` байты ключа `tblgkeys[keyidx]` `repscnt` раз.
 * @param keyidx Глобальный индекс ключа (из local idx).
 * @param repscnt Число повторов ключа.
 * @param arrout Приёмник восстановленных байтов (накапливается).
 * @return vok при успехе; verrLocalIdx — индекс вне `tblgkeys`.
 */
verr VHPack81Restore::AppendKey(uint8_t keyidx, uint16_t repscnt, std::vector<uint8_t> &arrout)
{
    if ((uint32_t)keyidx >= tblgkeys.size())
        return verrmsgi(verrLocalIdx,
                        "Key index " + std::to_string((int)keyidx) +
                        " is out of G-Keys list " + std::to_string(tblgkeys.size()));

    const sKey &key = tblgkeys[keyidx];
    for (uint16_t rep = 0; rep < repscnt; rep++)
        arrout.insert(arrout.end(), key.keybin, key.keybin + key.symlen);

    return vok;
}

/**
 * @brief Обратный фильтр Cells/rdrop: сборка массива из split-данных и RDROP-таблицы.
 *
 * @details Вызывает VHExtTool3RDrop в режиме merge. На распаковке split-данные
 *          лежат в треке dst1 оператора, RDROP-таблица — в треке dst2,
 *          восстановленный массив пишется в src-трек (зеркально
 *          `VHPushK2::AssignPipelineResults`). Параметры блока совпадают
 *          с pack-вызовом `VHPack81Operator::ApplyFilter_CellsRDrop`.
 *
 * @param arrbin Split-данные (трек dst1, уже распакованный Huffman-стадией).
 * @param arrtbl RDROP-таблица (трек dst2; `arrtbl[0]` — число слоёв ≤ 16).
 * @param arrdst Приёмник восстановленного массива.
 * @param offs Смещение в байтах; для merge допускается только 0.
 * @param count Число блоков (как на pack-стороне: `arrbin.size() / bsize`).
 * @param bsize Размер блока RDROP: 32/64/2048.
 * @param workingfolder Базовая папка стадии (файлы размещаются в подпапке rdrop).
 * @return vok при успехе; verrRDropStream — пустая папка/входы, неверные
 *         параметры блока, превышение лимита слоёв, ошибка утилиты или
 *         пустой результат merge.
 */
verr VHPack81Restore::RDropMerge(
    const std::vector<uint8_t> &arrbin,
    const std::vector<uint8_t> &arrtbl,
    std::vector<uint8_t> &arrdst,
    size_t offs,
    size_t count,
    size_t bsize,
    const std::string &workingfolder)
{
    arrdst.clear();

    if (workingfolder.empty())
        return verrmsgi(verrRDropStream, "Empty RDrop working folder");

    if (arrbin.empty() || arrtbl.empty())
        return verrmsgi(verrRDropStream, "Empty RDrop data or table track");

    if (!bsize || !count || offs)
        return verrmsgi(verrRDropStream, "Wrong RDrop block parameters");

    // Первый байт таблицы — число слоёв, предел утилиты 16
    if (arrtbl[0] > 16)
        return verrmsgi(verrRDropStream,
                        "RDrop table layers limit is exceeded: " + std::to_string((int)arrtbl[0]));

    dbg.I3("RDrop merge input : bsize %d, data %d bytes, table %d bytes",
           (int)bsize, (int)arrbin.size(), (int)arrtbl.size());

    VHExtTool3RDrop rdroptool;
    verr vRetCodeMerge = rdroptool.CallRDropToolMerge(arrbin, arrtbl, offs, count, bsize, workingfolder);
    if (vRetCodeMerge != vok)
        return verrmsgi(verrRDropStream,
                        "RDrop merge failed, tool code " + std::to_string(vRetCodeMerge));

    arrdst = rdroptool.merged();
    if (arrdst.empty())
        return verrmsgi(verrRDropStream, "RDrop merge returned empty result");

    dbg.I2("RDrop restored array : %d bytes, CRC32 %08X",
           (int)arrdst.size(),
           (int)VHPack81CRC32::CalcBlockCRC32(arrdst.data(), arrdst.size()));

    return vok;
}

/**
 * @brief Обратный фильтр Move: восстановление массива из moved-трека.
 *
 * @details Зеркально pack-стороне (`VHPack81Operator::ApplyFilter_VHCELLS256`
 *          для `CellsMove`, `ApplyFilter_ZxMove` для `ZxMove`): используется
 *          обратный пресет `*_br` (swap `src`/`dst` прямого пресета при том же
 *          `counter`) и смещение 0. На распаковке moved-данные лежат в треке
 *          dst1 оператора, восстановленный массив пишется в src-трек (это
 *          делает вызывающий код, зеркально `VHPushK2::AssignPipelineResults`).
 *
 * @param opid Идентификатор оператора конвейера (`CellsMove` / `ZxMove`).
 * @param arrmoved Moved-данные (трек dst1, уже распакованный Huffman-стадией).
 * @param arrdst Приёмник восстановленного массива.
 * @param workingfolder Базовая папка стадии (файлы размещаются в подпапке move).
 * @return vok при успехе; verrMoveStream — пустая папка/вход, неподдержанный
 *         оператор, ошибка утилиты (код в тексте), пустой результат или
 *         несовпадение размера результата с входом.
 */
verr VHPack81Restore::MoveUnfilter(
    OperatorID opid,
    const std::vector<uint8_t> &arrmoved,
    std::vector<uint8_t> &arrdst,
    const std::string &workingfolder)
{
    arrdst.clear();

    if (workingfolder.empty())
        return verrmsgi(verrMoveStream, "Empty Move working folder");

    if (arrmoved.empty())
        return verrmsgi(verrMoveStream, "Empty Move data track");

    // Обратный пресет: swap src/dst прямого пресета pack-стороны
    std::vector<uint8_t> arryml;
    switch (opid)
    {
        case OperatorID::CellsMove:
            arryml = VHExtTool1Move::GenerateMoveFilterYamlBytes(
                VHExtTool1Move::PresetClFilterBr());
            break;

        case OperatorID::ZxMove:
            arryml = VHExtTool1Move::GenerateMoveFilterYamlBytes(
                VHExtTool1Move::PresetZxFilterBr());
            break;

        default:
            return verrmsgi(verrMoveStream,
                            "Unsupported Move operator " + std::to_string((uint8_t)opid));
    }

    dbg.I2("Move inverse input : operator %d, data %d bytes",
           (int)opid, (int)arrmoved.size());

    VHExtTool1Move movetool;
    verr vRetCodeUnmove = movetool.CallMoveTool(arrmoved, 0, arryml, workingfolder);
    if (vRetCodeUnmove != vok)
        return verrmsgi(verrMoveStream,
                        "Move inverse failed, tool code " + std::to_string(vRetCodeUnmove));

    if (movetool.result().empty())
        return verrmsgi(verrMoveStream, "Move inverse returned empty result");

    // Утилита клонирует вход, поэтому размер результата обязан совпасть
    if (movetool.result().size() != arrmoved.size())
        return verrmsgi(verrMoveStream,
                        "Move inverse result size " + std::to_string(movetool.result().size()) +
                        " does not match input " + std::to_string(arrmoved.size()));

    arrdst = movetool.result();

    dbg.I2("Move restored array : %d bytes, CRC32 %08X",
           (int)arrdst.size(),
           (int)VHPack81CRC32::CalcBlockCRC32(arrdst.data(), arrdst.size()));

    return vok;
}

/**
 * @brief Обратный фильтр Bf16Split: восстановление BF16-массива из e8 и sm8.
 *
 * @details Зеркально pack-стороне (`VHPack81Operator::ApplyFilter_Bf16Split`),
 *          но без внешней утилиты: `pushk2pre4bf16` умеет только split, обратная
 *          сборка выполняется в проекте (см. `VHExtTool4BF16`). Экспоненты лежат
 *          в треке dst1 оператора, знак+мантисса — в треке dst2 (сырой блок
 *          контейнера); собранный массив пишется в src-трек (это делает
 *          вызывающий код, зеркально `VHPushK2::AssignPipelineResults`).
 *
 *          Раскладка BF16 (`uint16_t`, little-endian):
 *          `value = ((sm8 & 0x80) << 8) | (e8 << 7) | (sm8 & 0x7F)`,
 *          в поток — младший байт, затем старший.
 *
 * @param arre8 Экспоненты, 1 байт на значение (трек dst1).
 * @param arrsm8 Знак (бит 7) + мантисса (биты 6-0), 1 байт на значение (трек dst2).
 * @param arrdst Приёмник восстановленного массива (2 байта на значение).
 * @return vok при успехе; verrBf16Stream — пустой вход или несовпадение
 *         размеров `e8`/`sm8`.
 */
verr VHPack81Restore::Bf16Merge(
    const std::vector<uint8_t> &arre8,
    const std::vector<uint8_t> &arrsm8,
    std::vector<uint8_t> &arrdst)
{
    arrdst.clear();

    if (arre8.empty() || arrsm8.empty())
        return verrmsgi(verrBf16Stream, "Empty BF16 e8 or sm8 track");

    if (arre8.size() != arrsm8.size())
        return verrmsgi(verrBf16Stream,
                        "BF16 e8 size " + std::to_string(arre8.size()) +
                        " does not match sm8 size " + std::to_string(arrsm8.size()));

    const size_t values = arre8.size();
    arrdst.resize(values * 2);

    for (size_t idx = 0; idx < values; idx++)
    {
        const uint16_t e8 = arre8[idx];
        const uint16_t sm8 = arrsm8[idx];
        // Биты BF16: 15 — знак, 14..7 — экспонента, 6..0 — мантисса
        const uint16_t value = (uint16_t)(((sm8 & 0x80u) << 8) |
                                          (e8 << 7) |
                                          (sm8 & 0x7Fu));
        arrdst[2 * idx] = (uint8_t)(value & 0xFF);
        arrdst[2 * idx + 1] = (uint8_t)(value >> 8);
    }

    dbg.I2("Bf16 restored array : %d bytes, CRC32 %08X",
           (int)arrdst.size(),
           (int)VHPack81CRC32::CalcBlockCRC32(arrdst.data(), arrdst.size()));

    return vok;
}

/**
 * @brief Записывает восстановленный массив в файл результатов `-dstfile`.
 *
 * @details Финальная стадия `Unpack()`: содержимое корневого трека пресета
 *          (src-трек первого оператора) — восстановленный исходный файл.
 *          Размер сверяется с `hdr.fsize`; каталоги пути назначения создаются
 *          автоматически (`VHFSYS::WriteVectorToFile`).
 *
 * @param dstfile Путь файла результатов (`params.getDstFile()`).
 * @param arrrestored Восстановленный массив (корневой трек пресета).
 * @param origsize Ожидаемый размер исходного файла из заголовка (`hdr.fsize`).
 * @return vok при успехе; verrRestoredFile — пустой путь/массив, несовпадение
 *         размера с `hdr.fsize` или ошибка записи файла.
 */
verr VHPack81Restore::SaveRestoredFile(
    const std::string &dstfile,
    const std::vector<uint8_t> &arrrestored,
    size_t origsize)
{
    if (dstfile.empty())
        return verrmsgi(verrRestoredFile, "Empty destination file name");

    if (arrrestored.empty())
        return verrmsgi(verrRestoredFile, "Restored array is empty");

    if (arrrestored.size() != origsize)
        return verrmsgi(verrRestoredFile,
                        "Restored size " + std::to_string(arrrestored.size()) +
                        " does not match original " + std::to_string(origsize));

    dbg.txtnl("Saving restored file " + dstfile);
    dbg.I2("Restored file : %d bytes, CRC32 %08X",
           (int)arrrestored.size(),
           (int)VHPack81CRC32::CalcBlockCRC32(arrrestored.data(), arrrestored.size()));

    if (VHFSYS::WriteVectorToFile(dstfile, arrrestored) != vok)
        return verrmsgi(verrRestoredFile, "Can't write destination file " + dstfile);

    return vok;
}

/**
 * @brief Unpacks the source file according to parameters
 * @param params Input parameters (source file, working folder, hints, etc.)
 * @return vok on success, error code on failure
 */
verr VHPack81Restore::Unpack(sInParams & params)
{
    const std::string &srcfile = params.getSrcFile();
    dbg.txtnl("Unpacking file " + srcfile);

    VHFile file(srcfile);

    // Packed size - actual size of the compressed file
    uint64_t packedsize = 0;
    if (!file.filesize(&packedsize))
        return verrmsgi(verrWrongHeader, "Can't read file " + srcfile);

    // Check version first
    verr vRetCodeLoadHeader = LoadHeader(file);
    if(vRetCodeLoadHeader != vok)
        return verrmsgi(verrWrongHeader, "Not valid compressed PUSHK file");

    // Original size - from the file header
    size_t orig_size = hdr.fsize;
    dbg.I2("File size compressed / original: %d / %d", (int)packedsize, (int)orig_size);

    //
    dbg.I2("PUSHK file compressed version: %d.%d", hdr.mver, hdr.sver);
    if((hdr.mver !=0)||(hdr.sver != 1))
        return verrmsgi(verrUnsupportedVersion, "Unsupported version");

    // File Type
    uint8_t dType = hdr.opt2;
    dbg.I1( "Compressed data type: %d", dType);
    dbg.txt("Compressed data type: "); 
    dbg.txtnl(dataTypeAsText(dType));

    if(dType >= (uint8_t)DataArrType::Count )
        return verrmsgi(verrInvalidDataType, "Invalid Compressed Data Type");

    // read content, return verrmsgi on error
    const size_t hdrsize = sizeof(PushkFileHeaderR010);
    uint32_t contentsize = (uint32_t)(packedsize - hdrsize);
    dbg.I1("Container content size %d bytes", (int)contentsize);

    std::vector<uint8_t> arrcontent = ReadFileContent(contentsize, file);
    if (arrcontent.size() != contentsize)
        return verrmsgi(verrWrongHeader, "File I/O read issue (content)");

    // Check content CRC32, return verrmsgi on error
    verr vRetCodeCrc = CheckSourceFileCRC32(arrcontent, hdr.crc);
    if (vRetCodeCrc != vok)
        return vRetCodeCrc;

    // Restore serialized bytearray content into dedicated tracks, according to dType and pipeline
    verr vRetCodeReadTracks = ReadDataBlockAsTracks(dType, arrcontent);
    if (vRetCodeReadTracks != vok)
        return vRetCodeReadTracks;

    // Extract pipeline configuration
    const int pipecount = (int)VHPack81Pipeline::GetPipelineCount((DataArrType)dType);

    // Базовая папка стадий распаковки: рабочие файлы внешних утилит
    // размещаются в подпапке r_opid_<N> (не конфликтует с opid_<N> упаковки)
    const std::string &workingfolder = params.getWorkingFolder();

    // Обратная последовательность: последний оператор пресета разбирается первым
    for (int pipepos = pipecount - 1; pipepos >= 0; pipepos--)
    {
        // Pipeline iteration
        const VHPack81Pipeline::stPipelineChunk &pipe = VHPack81Pipeline::GetPipeline((DataArrType)dType, (uint8_t)pipepos);
        uint8_t blkid1 = pipe.dst1_track_id;
        uint8_t blkid2 = pipe.dst2_track_id;
        uint8_t blkdst = pipe.src_track_id;
        verr vRetCodeOperator = verror(1);

        switch(pipe.operator_id)
        {
            // Порядок case-веток соответствует enum OperatorID (0..12)
            case OperatorID::None:
                return verrmsgi(verrUndefined, "Invalid pipeline operator None");

            // Обратный фильтр Move: moved-данные — в dst1, восстановленный
            // массив — в src-трек (зеркально AssignPipelineResults)
            case OperatorID::CellsMove:
            {
                std::vector<uint8_t> arrrestored;
                vRetCodeOperator = MoveUnfilter(pipe.operator_id,
                                                arrTracks[blkid1].GetContent(),
                                                arrrestored,
                                                workingfolder + "/r_opid_" + std::to_string(pipepos));
                if (vRetCodeOperator == vok)
                {
                    arrTracks[blkdst].SetContent(arrrestored);
                    dbg.I2("Move restored track %d : %d bytes",
                           (int)blkdst, (int)arrrestored.size());
                }
            }
            break;

            // Обратный фильтр RDrop: split-данные — в dst1, RDROP-таблица — в dst2,
            // сборка восстанавливается в src-трек (зеркально AssignPipelineResults)
            case OperatorID::CellsRDrop32:
            case OperatorID::CellsRDrop64:
            case OperatorID::CellsRDrop2048:
            {
                const uint16_t bsize = RDropBlockSize(pipe.operator_id);
                if (!bsize)
                    return verrmsgi(verrUndefined, "Invalid RDrop block size");

                const std::vector<uint8_t> &arrbin = arrTracks[blkid1].GetContent();

                std::vector<uint8_t> arrmerged;
                vRetCodeOperator = RDropMerge(arrbin,
                                              arrTracks[blkid2].GetContent(),
                                              arrmerged,
                                              0,
                                              arrbin.size() / bsize,
                                              bsize,
                                              workingfolder + "/r_opid_" + std::to_string(pipepos));
                if (vRetCodeOperator == vok)
                {
                    arrTracks[blkdst].SetContent(arrmerged);
                    dbg.I2("RDrop restored track %d : %d bytes",
                           (int)blkdst, (int)arrmerged.size());
                }
            }
            break;

            // Обратный фильтр BF16: экспоненты — в dst1, знак+мантисса — в dst2
            // (сырой блок контейнера), сборка BF16-массива — в src-трек.
            // Внешняя утилита не вызывается: merge выполняется в проекте.
            case OperatorID::Bf16Split:
            {
                std::vector<uint8_t> arrrestored;
                vRetCodeOperator = Bf16Merge(arrTracks[blkid1].GetContent(),
                                             arrTracks[blkid2].GetContent(),
                                             arrrestored);
                if (vRetCodeOperator == vok)
                {
                    arrTracks[blkdst].SetContent(arrrestored);
                    dbg.I2("Bf16 restored track %d : %d bytes",
                           (int)blkdst, (int)arrrestored.size());
                }
            }
            break;

            // case OperatorID::ZxSplit:       break;
            // case OperatorID::ZxMove:        break;
            // case OperatorID::XsvfSplit:     break;
            // case OperatorID::XsvfRle:       break;

            case OperatorID::HuffPack256:
            case OperatorID::HuffPack512:
            case OperatorID::HuffPack1024:
                // На распаковке упакованные данные лежат в dst1-треке пресета,
                // результат восстанавливается в src-трек
                vRetCodeOperator = UnpackHuffman(blkid1, blkdst,
                                                 HuffmanBlockSize(pipe.operator_id));
            break;

            default:
                return verrmsgi(verrUndefined, "Unpack operator TODO, not implemented yet");
        }

        if(vRetCodeOperator != vok)
            return verrmsgi(verrPipelineStageFailed,
                            "Pipeline stage " + std::to_string(pipepos) +
                            " failed, operator code " + std::to_string(vRetCodeOperator));
    }

    // Корневой трек пресета (src-трек первого оператора) содержит
    // восстановленный исходный файл — записываем его в -dstfile
    const uint8_t roottrackid =
        VHPack81Pipeline::GetPipeline((DataArrType)dType, 0).src_track_id;

    return SaveRestoredFile(params.getDstFile(),
                            arrTracks[roottrackid].GetContent(),
                            orig_size);
}
