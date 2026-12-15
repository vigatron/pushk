#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "vhplatform.hpp"
#include "tools/exttools/exttools.hpp"

/**
 * @brief Обёртка вызова внешней утилиты pushk2pre7rle (PreFilter 7).
 *
 * Класс упаковывает и распаковывает данные 7-битным RLE в буферном (b-mode)
 * и дуальном (d-mode: ctl + dat) режимах. Рабочие файлы операции размещаются
 * в подпапке `<workingfolder>/rle`. Проверка наличия утилиты и вызов
 * выполняются через VHExternalTools.
 */
class VHExtTool7RLE
{
    public:

        /**
         * @brief Пороги RLE для режима pack.
         */
        struct PackOptions {
            uint8_t minrle = 4;    ///< Минимальная длина RLE-серии (4..64).
            uint8_t maxrle = 127;  ///< Максимальная длина серии (4..127).
        };

        /**
         * @brief Конструктор.
         */
        VHExtTool7RLE();

        /**
         * @brief Упаковывает массив в b-mode (буферный режим).
         * @param arrsrc Исходный массив байт (непустой).
         * @param workingfolder Базовая папка операции (файлы размещаются в подпапке rle).
         * @param opt Пороги RLE.
         * @return vok при успехе, иначе код ошибки.
         */
        verr CallPackTool(const std::vector<uint8_t> & arrsrc,
                          const std::string & workingfolder);

        /**
         * @brief Упаковывает массив в b-mode с заданными порогами RLE.
         * @param arrsrc Исходный массив байт (непустой).
         * @param workingfolder Базовая папка операции.
         * @param opt Пороги RLE.
         * @return vok при успехе, иначе код ошибки.
         */
        verr CallPackTool(const std::vector<uint8_t> & arrsrc,
                          const std::string & workingfolder,
                          const PackOptions & opt);

        /**
         * @brief Распаковывает поток b/s-mode.
         * @param packed Упакованный поток (непустой).
         * @param workingfolder Базовая папка операции.
         * @return vok при успехе, иначе код ошибки.
         */
        verr CallUnpackTool(const std::vector<uint8_t> & packed,
                            const std::string & workingfolder);

        /**
         * @brief Упаковывает массив в d-mode (дуальный режим ctl + dat).
         * @param arrsrc Исходный массив байт (непустой).
         * @param workingfolder Базовая папка операции.
         * @param opt Пороги RLE.
         * @return vok при успехе, иначе код ошибки.
         */
        verr CallPackDualTool(const std::vector<uint8_t> & arrsrc,
                              const std::string & workingfolder);

        /**
         * @brief Упаковывает массив в d-mode с заданными порогами RLE.
         * @param arrsrc Исходный массив байт (непустой).
         * @param workingfolder Базовая папка операции.
         * @param opt Пороги RLE.
         * @return vok при успехе, иначе код ошибки.
         */
        verr CallPackDualTool(const std::vector<uint8_t> & arrsrc,
                              const std::string & workingfolder,
                              const PackOptions & opt);

        /**
         * @brief Распаковывает пару потоков ctl + dat (d-mode).
         * @param ctl Управляющий поток (непустой).
         * @param dat Поток данных (непустой).
         * @param workingfolder Базовая папка операции.
         * @return vok при успехе, иначе код ошибки.
         */
        verr CallUnpackDualTool(const std::vector<uint8_t> & ctl,
                                const std::vector<uint8_t> & dat,
                                const std::string & workingfolder);

        /**
         * @brief Возвращает результат последнего CallPackTool().
         * @return Ссылка на упакованный массив.
         */
        const std::vector<uint8_t> & packed() const;

        /**
         * @brief Возвращает результат последнего unpack-вызова.
         * @return Ссылка на распакованный массив.
         */
        const std::vector<uint8_t> & unpacked() const;

        /**
         * @brief Возвращает ctl-поток последнего CallPackDualTool().
         * @return Ссылка на управляющий поток.
         */
        const std::vector<uint8_t> & ctl() const;

        /**
         * @brief Возвращает dat-поток последнего CallPackDualTool().
         * @return Ссылка на поток данных.
         */
        const std::vector<uint8_t> & dat() const;

    private:

        /// @brief Результат b-mode pack.
        std::vector<uint8_t> packedarr;

        /// @brief Результат unpack.
        std::vector<uint8_t> unpackedarr;

        /// @brief ctl-поток d-mode pack.
        std::vector<uint8_t> ctlarr;

        /// @brief dat-поток d-mode pack.
        std::vector<uint8_t> datarr;

        /**
         * @brief Очищает результаты предыдущих вызовов.
         */
        void Clear();

        /**
         * @brief Проверяет пороги RLE.
         * @param opt Пороги RLE.
         * @return vok или errToolBadConfig.
         */
        static verr ValidateOptions(const PackOptions & opt);

        /**
         * @brief Пересоздаёт рабочую подпапку операции rle.
         * @param workingfolder Базовая папка операции.
         * @param outfolder Полный путь к созданной подпапке.
         * @return vok при успехе, иначе код ошибки.
         */
        static verr PrepareFolder(const std::string & workingfolder,
                                  std::string & outfolder);

        /**
         * @brief Записывает входной файл операции.
         * @param filename Путь к файлу.
         * @param data Данные.
         * @param what Описание файла для сообщения об ошибке.
         * @return vok при успехе, иначе errToolFileError.
         */
        static verr WriteSource(const std::string & filename,
                                const std::vector<uint8_t> & data,
                                const std::string & what);

        /**
         * @brief Проверяет наличие утилиты и вызывает её с аргументами.
         * @param args Аргументы командной строки утилиты.
         * @return Результат CheckTool()/CallTool() без подмены кодов.
         */
        static verr RunTool(const std::vector<std::string> & args);

        /**
         * @brief Читает файл результата и проверяет его на пустоту.
         * @param filename Путь к файлу.
         * @param out Прочитанные данные.
         * @return vok или errToolBadResult.
         */
        static verr ReadResult(const std::string & filename,
                               std::vector<uint8_t> & out);
};
