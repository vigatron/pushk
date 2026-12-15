#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "cli/vhpushk2cli.hpp"

#include "vhpack81inspector/vhpack81inspector.hpp"
#include "vhpack81track/vhpack81track.hpp"

#include "components/vhpushk2_cliconfig.hpp"
#include "components/vhpushk2_statistics.hpp"

#include "vhpack81restore/vhpack81restore.hpp"


class sInParams;

class VHPushK2
{
  public:
    /**
     * @brief Коды ошибок уровня приложения.
     * @note Значения не пересекаются с `VHPushk2CLI::eErrCliParse` (1)
     *       и `VHPushK2CLIConfig::enErrCLIConfig` (2..6).
     */
    enum enErrPushK2
    {
        eErrUnpackNotImplemented = 10,  ///< Распаковка ещё не реализована
        eErrAssembleContent = 11,       ///< Пустой контент/header контейнера (GKeys + Huffman)
        eErrSaveFinalFailed = 12,       ///< Ошибка записи финального файла контейнера
        eErrRemoveTmpLogFolder = 13
    };

    verr run(int argc, char **argv);

    /**
     * @brief Returns the size of the final container written by the last
     *        AssembleAndSaveFinal() call.
     * @return Packed file size in bytes, or 0 if no container was written yet.
     */
    size_t GetLastPackedSize() const;

  private:
    //
    VHPushk2CLI m_cli;

    //
    VHPushK2CLIConfig m_cliConfig{m_cli};

    //
    VHPushK2Statistics m_stats;

    //
    sInParams params;

    //
    VHPack81Restore objcomposer;


    /**
     * @brief Runs the Inspector and compressor pipeline for the source file.
     * @param strWorkingFolder Working folder for intermediate operator output.
     * @param strWorkingFileName Source file to inspect and process.
     * @param strFinalFileName Destination file for the packed container.
     * @return vok on success, otherwise an error code.
     */
    verr EntryPoint(
        const std::string &strWorkingFolder,
        const std::string &strWorkingFileName,
        const std::string &strFinalFileName);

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
    std::vector<uint8_t> HuffmanAssembleHeader(
        const DataArrType &dFileType,
        size_t origsize,
        const std::vector<uint8_t> &content) const;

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
    verr AssembleAndSaveFinal(
        const std::vector<uint8_t> &header,
        const std::vector<uint8_t> &content,
        const std::string &outfile);

    /** @brief Size of the final container written by AssembleAndSaveFinal(). */
    size_t lastPackedSize = 0;

    //
    std::vector<VHPack81Track> arrTracks;

    //
    verr LoadArr(
        const std::string &filename,
        size_t partoffset,
        size_t partsize,
        std::vector<uint8_t> &arrdst);

    /** Allocate track objects */
    verr PrepareTracksObjects(size_t tracksCount, const std::vector<uint8_t> arrInitial);

    /**
     * @brief Распределяет результаты оператора по трекам конвейера.
     * @param op Оператор с готовыми артефактами (GetStdResult/GetExtResult).
     * @param pipe Текущий чанк конвейера (dst1_track_id/dst2_track_id).
     * @return vok при успехе; verror(1) — 0 артефактов;
     *         verrmsg(1007) — более 2 артефактов.
     */
    verr AssignPipelineResults(
        const VHPack81Operator &op,
        const VHPack81Pipeline::stPipelineChunk &pipe);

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
    std::vector<uint8_t> SerializeTracksInfoCountAndSizes(const std::vector<uint8_t> &arrSerializedTracks) const;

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
    std::vector<uint8_t> AssembleTracks(const std::vector<uint8_t> &arrSerializedTracks) const;
};
