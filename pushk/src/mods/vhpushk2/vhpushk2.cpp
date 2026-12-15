#include <limits>

#include "vhpushk2.hpp"


#include "logmisc.hpp"
#include "dbg/globaldbg.hpp"
#include "vhfsys.hpp"
#include "outstream/outstream.hpp"

#include "vhpack81operator/vhpack81operator.hpp"
#include "vhpack81crc32/vhpack81crc32.hpp"

using namespace VHArgsParser;

/** */
verr VHPushK2::run(int argc, char **argv)
{
    // Info only
    if (argc == 1)
    {
        m_cli.ShowUsage();
        return vok;
    }

    // Wrong parameters ?
    if (vok != m_cli.CheckArgs(argc, argv))
        return verror(1);

    // Режим определяем до заполнения остальных параметров,
    // чтобы не создавать рабочие папки для неподдержанного режима
    verr cfgStatus = m_cliConfig.FillMode(params);
    if (vok != cfgStatus)
        return cfgStatus;

    //
    if (params.mode == sInParams::eModeUnpack)
    {
        verr vRetCodeUnpack = objcomposer.Unpack(params);
        return vRetCodeUnpack;
    }


    if (params.showSysInfo)
        m_stats.ShowSysInfo();

    // Run Inspector & compressor Pipeline
    const std::string &workingFolder = params.getWorkingFolder();
    const std::string &workingFile = params.getSrcFile();
    const std::string &finalFile = params.getDstFile();
    verr vRetCode = EntryPoint(workingFolder, workingFile, finalFile);

    return vRetCode;
}

/**
 * Source offset (0 - from start)
 * Source size (0 - full size)
 */
verr VHPushK2::LoadArr(
    const std::string &filename,
    size_t partoffset,
    size_t partsize,
    std::vector<uint8_t> &arrdst)
{
    // Check size
    uint64_t fsize;
    VHFile file(filename);
    if (!file.filesize(&fsize))
        return verrmsg(3, "Can't read file " + filename);

    // Full or partial ?
    if (!partsize)
        partsize = fsize;

    // 1Gb limit
    if (partsize >= (F1M * F1K))
        return verrmsg(4, "1Gb limit reached " + filename);

    // Check limit
    if ((partoffset + partsize) > fsize)
        return verrmsg(5, "Out of file bounds" + filename);

    // Seek attempt
    if (!file.seek(partoffset))
        return verrmsg(6, "File I/O seek issue");

    // Create array and read content from file
    arrdst.clear();
    arrdst.resize(partsize);

    if (!file.read(arrdst.data(), partsize, partoffset))
        return verrmsg(7, "File I/O read issue" + filename);

    return vok;
}

/** */
verr VHPushK2::EntryPoint(
    const std::string &strWorkingFolder,
    const std::string &strWorkingFileName,
    const std::string &strFinalFileName)
{

    dbg.txtnl("VHPushK2::EntryPoint() ");
    dbg.txtnl("Working file  : " + strWorkingFileName);
    dbg.txtnl("Working folder: " + strWorkingFolder);

    // Remove LOG folder first
    if(VHFSYS::DirExist(strWorkingFolder))
    {
        std::error_code ec;
        std::filesystem::remove_all(strWorkingFolder, ec);
        if (ec) {
            return verrmsg(eErrRemoveTmpLogFolder, "Cant remove temporary log folder");
        }
    }

    // Type of Data / File
    DataArrType dFileType;

    // Try to Inspect and recognize bytesarray type
    VHPack81Inspector inspector;

    verr rCodeInspect = inspector.Inspect(
        strWorkingFolder,
        strWorkingFileName,
        params.sUserHints,
        &dFileType);

    if (vok != rCodeInspect)
        return verrmsg(rCodeInspect, "Inspector issue!");

    // Load source file as bytearray
    size_t origFileSize = 0;
    {
        std::vector<uint8_t> arrStdBytesArray;
        verr rCodeLoad = LoadArr(strWorkingFileName, 0, 0, arrStdBytesArray);
        if (vok != rCodeLoad)
            return verrmsg(rCodeLoad, "Load source file issue");

        // Original (uncompressed) size for the header fsize field
        origFileSize = arrStdBytesArray.size();

        // Prepare tracks required by pipelane configuration
        size_t tracksCountMax = VHPack81Pipeline::CalcTracksCountTotal(dFileType);
        verr rCodePrepareTracks = PrepareTracksObjects(tracksCountMax, arrStdBytesArray);
        if (vok != rCodePrepareTracks)
            return verrmsg(rCodePrepareTracks, "PrepareTracksObjects failed");
    }

    // Process pipeline for specified file type
    for (size_t idx = 0; idx < VHPack81Pipeline::GetPipelineCount(dFileType); idx++)
    {
        // Pipeline iteration
        const VHPack81Pipeline::stPipelineChunk &pipe = VHPack81Pipeline::GetPipeline(dFileType, idx);

        if (pipe.operator_id == OperatorID::None)
            return verrmsg(1100, "Invalid pipeline");

        if (!pipe.dst1_track_id)
            return verror(1);

        //
        VHPack81Operator op;
        std::string opFolder = strWorkingFolder + "/opid_" + std::to_string(idx);
        op.SetOperatorBaseFolder(opFolder);
        std::vector<uint8_t> arrsrc = arrTracks[pipe.src_track_id].GetContent();
        verr vRetCodeOperator = op.ProcessOperator(arrsrc, pipe.operator_id, params);
        if (vok != vRetCodeOperator)
        {
            std::string errstr = std::to_string((uint8_t)pipe.operator_id);
            return verrmsg(1001, "Operator failed to process datablock: " + errstr);
        }

        //
        verr vRetCodeAssign = AssignPipelineResults(op, pipe);
        if(vRetCodeAssign != vok)
            return verrmsg(1002, "Eror processing pipeline results");

    }


    //
    std::vector<uint8_t> arrSerializedTracks = VHPack81Pipeline::GetPipelineSerializedBlocks(dFileType);
    std::vector<uint8_t> arrFinalContent = AssembleTracks(arrSerializedTracks);
    if (arrFinalContent.empty())
        return verrmsg(eErrAssembleContent, "EntryPoint: empty assembled tracks content");

    dbg.txtnl("Packed file: " + strFinalFileName);

    std::vector arrHeader = HuffmanAssembleHeader(dFileType, origFileSize, arrFinalContent);
    verr vRetCodeFinalWrite = AssembleAndSaveFinal(arrHeader,arrFinalContent, strFinalFileName);
    if(vRetCodeFinalWrite != vok)
        return verrmsg(1003, "Issue on final stage - write assembled parts as file");

    return vok;
}

/** */
verr VHPushK2::PrepareTracksObjects(size_t tracksCount, const std::vector<uint8_t> arrInitial)
{
    for (size_t i = 0; i < tracksCount; i++)
    {
        VHPack81Track track;
        if (!i)
            track.SetContent(arrInitial);
        arrTracks.push_back(track);
    }

    return vok;
}

/**
 * @brief Распределяет результаты оператора по трекам конвейера.
 * @param op Оператор с готовыми артефактами (GetStdResult/GetExtResult).
 * @param pipe Текущий чанк конвейера (dst1_track_id/dst2_track_id).
 * @return vok при успехе; verror(1) — 0 артефактов;
 *         verrmsg(1007) — более 2 артефактов.
 */
verr VHPushK2::AssignPipelineResults(
    const VHPack81Operator &op,
    const VHPack81Pipeline::stPipelineChunk &pipe)
{
    // Processing artefacts : Сохраняем результаты оператора

    if (op.ArtefactsCount() == 0)
    {
        return verror(1);
    }

    if (op.ArtefactsCount() >= 1 )
    {
        size_t dst1idx = pipe.dst1_track_id;
        arrTracks[dst1idx].SetContent(op.GetStdResult());
    }

    if (op.ArtefactsCount() >= 2)
    {
        size_t dst2idx = pipe.dst2_track_id;
        arrTracks[dst2idx].SetContent(op.GetExtResult());
    }

    if(op.ArtefactsCount() > 2)
    {
        return verrmsg(1007, "unsupported artefacts count");
    }

    return vok;
}

/**
 * @brief Сериализует количество треков и их размеры для контейнера.
 * @param arrSerializedTracks ID финальных треков в порядке контейнера
 *        (список из VHPack81Pipeline::GetPipelineSerializedBlocks()).
 * @return Формат: 1 байт — количество треков, далее по 2 байта
 *         (uint16_t, little-endian: младший байт первым) — размер
 *         содержимого каждого трека в порядке списка; всего
 *         1 + 2 * N байт. Пустой вектор при ошибке: пуст список,
 *         число треков > 255, id == 0 (трек 0 — исходные входные
 *         данные), id вне диапазона arrTracks, пустое содержимое
 *         трека или его размер > 65535 (не помещается в uint16_t).
 * @note При успехе выводит в лог через dbg.I2 размер содержимого
 *       каждого трека и через dbg.I1 суммарный размер содержимого
 *       всех треков (без префикса 1 + 2 * N); при ошибке вывод
 *       не производится.
 */
std::vector<uint8_t> VHPushK2::SerializeTracksInfoCountAndSizes(const std::vector<uint8_t> &arrSerializedTracks) const
{
    if (arrSerializedTracks.empty() || arrSerializedTracks.size() > std::numeric_limits<uint8_t>::max())
        return {};

    std::vector<uint8_t> arrResult;
    arrResult.reserve(1 + 2 * arrSerializedTracks.size());
    arrResult.push_back(static_cast<uint8_t>(arrSerializedTracks.size()));

    for (uint8_t trackId : arrSerializedTracks)
    {
        if (trackId == 0 || trackId >= arrTracks.size())
            return {};

        const size_t trackSize = arrTracks[trackId].GetContent().size();
        if (trackSize == 0 || trackSize > std::numeric_limits<uint16_t>::max())
            return {};

        const uint16_t sz16 = static_cast<uint16_t>(trackSize);
        arrResult.push_back(static_cast<uint8_t>(sz16 & 0xFF));
        arrResult.push_back(static_cast<uint8_t>((sz16 >> 8) & 0xFF));
    }

    // Список уже провалидирован циклом выше; выводим размеры и сумму
    // только содержимого треков (без префикса 1 + 2 * N)
    size_t totalContentSize = 0;
    for (uint8_t trackId : arrSerializedTracks)
    {
        const size_t trackSize = arrTracks[trackId].GetContent().size();
        totalContentSize += trackSize;
        dbg.I2("Track %d content size %d bytes", static_cast<int>(trackId), static_cast<int>(trackSize));
    }
    dbg.I1("Summ of tracks content size %d bytes", static_cast<int>(totalContentSize));

    return arrResult;
}

/**
 * @brief Собирает финальный контент контейнера из треков конвейера.
 * @param arrSerializedTracks ID финальных треков в порядке контейнера
 *        (список из VHPack81Pipeline::GetPipelineSerializedBlocks()).
 * @return Префикс SerializeTracksInfoCountAndSizes() (1 + 2 * N байт:
 *         количество треков и их размеры, uint16_t little-endian) в начале,
 *         далее конкатенация GetContent() треков arrTracks в порядке списка;
 *         пустой вектор при ошибке (условия — как у
 *         SerializeTracksInfoCountAndSizes): пуст список, число треков > 255,
 *         id == 0 (трек 0 — исходные входные данные), id вне диапазона
 *         arrTracks, пустое содержимое трека или его размер > 65535.
 */
std::vector<uint8_t> VHPushK2::AssembleTracks(const std::vector<uint8_t> &arrSerializedTracks) const
{
    std::vector<uint8_t> arrTracksInfo = SerializeTracksInfoCountAndSizes(arrSerializedTracks);
    if (arrTracksInfo.empty())
        return {};

    // SerializeTracksInfoCountAndSizes уже провалидировал список и все треки;
    // остался только подсчёт суммарного размера для reserve()
    size_t totalSize = arrTracksInfo.size();
    for (uint8_t trackId : arrSerializedTracks)
        totalSize += arrTracks[trackId].GetContent().size();

    // Префикс с информацией о треках, затем склейка данных в порядке списка ID
    std::vector<uint8_t> arrResult;
    arrResult.reserve(totalSize);
    arrResult.insert(arrResult.end(), arrTracksInfo.begin(), arrTracksInfo.end());

    for (uint8_t trackId : arrSerializedTracks)
    {
        const std::vector<uint8_t> &arrContent = arrTracks[trackId].GetContent();
        arrResult.insert(arrResult.end(), arrContent.begin(), arrContent.end());
    }

    return arrResult;
}

/**
 * @brief Builds the pushk file header for the given container content.
 * @param dFileType Source data type (1 byte, DataArrType), serialized
 *        into the header opt2 field.
 * @param origsize Original (uncompressed) source file size in bytes,
 *        serialized into the header fsize field.
 * @param content Assembled container content (GKeys + Huffman).
 * @return Serialized header bytes.
 * @note The header fsize field holds the ORIGINAL source file size;
 *       the payload length of the container is derived on unpack as
 *       packed file size minus sizeof(PushkFileHeaderR010). The header crc
 *       field is the CRC32 of @p content (not of the original input
 *       file), computed by VHPack81CRC32.
 */
std::vector<uint8_t> VHPushK2::HuffmanAssembleHeader(
    const DataArrType &dFileType,
    size_t origsize,
    const std::vector<uint8_t> &content) const
{

    std::vector<uint8_t> buffhdr(64);

    uint8_t ver1 = 0;
    uint8_t ver2 = 1;
    uint8_t opt1 = 0;
    uint8_t opt2 = (uint8_t)dFileType;
    uint32_t fsizeorig = static_cast<uint32_t>(origsize);
    uint32_t content_crc = VHPack81CRC32::CalcBlockCRC32(content.data(), content.size());

    VHPck81OutBitStream bstreamHeader;
    bstreamHeader.Setup(buffhdr.data());

    uint16_t bitscount;
    bstreamHeader.BitstreamWriteHeader(ver1, ver2, opt1, opt2, fsizeorig, content_crc, &bitscount);

    // Aligned
    size_t bcnt = bstreamHeader.GetBitPtrObj().bytescnt();
    buffhdr.resize(bcnt);

    return buffhdr;
}

/**
 * @brief Returns the size of the final container written by the last
 *        AssembleAndSaveFinal() call.
 * @return Packed file size in bytes, or 0 if no container was written yet.
 */
size_t VHPushK2::GetLastPackedSize() const
{
    return lastPackedSize;
}

/**
 * @brief Assembles the final container and writes it to a file.
 *
 * Prepends the pushk header to the already assembled content and stores
 * the result in `outfile`. On success updates lastPackedSize.
 *
 * @param header Serialized pushk file header.
 * @param content Assembled container content (GKeys + Huffman).
 * @param outfile Path of the final container file.
 * @return vok on success, otherwise an enErrPushK2 code.
 */
verr VHPushK2::AssembleAndSaveFinal(
    const std::vector<uint8_t> &header,
    const std::vector<uint8_t> &content,
    const std::string &outfile)
{
    if (content.empty())
        return verrmsg(eErrAssembleContent, "AssembleAndSaveFinal: empty content");

    if (header.empty())
        return verrmsg(eErrAssembleContent, "AssembleAndSaveFinal: empty header");


    std::vector<uint8_t> arrFinalFile;
    arrFinalFile.reserve(header.size() + content.size());
    arrFinalFile.insert(arrFinalFile.end(), header.begin(), header.end());
    arrFinalFile.insert(arrFinalFile.end(), content.begin(), content.end());

    if (VHFSYS::WriteVectorToFile(outfile, arrFinalFile) != vok)
        return verrmsg(eErrSaveFinalFailed, "AssembleAndSaveFinal: write failed: " + outfile);

    dbg.txtnl("PUSHK Compressed file " + outfile);
    dbg.txtnl("PUSHK file size " + std::to_string(arrFinalFile.size()));

    lastPackedSize = arrFinalFile.size();

    return vok;
}
