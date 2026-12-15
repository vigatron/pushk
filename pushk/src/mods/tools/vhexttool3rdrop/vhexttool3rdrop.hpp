#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "tools/exttools/exttools.hpp"
#include "vhplatform.hpp"

/**
 * @brief Обёртка вызова внешней утилиты pushk2pre3rdrop (PreFilter 3).
 *
 * @details Класс выполняет split-преобразование (режим `s`) — разбиение блоков
 *          по RDROP-таблице — и обратную merge-сборку (режим `m`) из
 *          преобразованных данных и той же таблицы. Рабочие файлы операции
 *          размещаются в подпапке `<workingfolder>/rdrop`; базовый путь
 *          формирует вызывающий код (`opid_*` при упаковке, `r_opid_*` при
 *          распаковке). Проверка наличия утилиты и вызов выполняются через
 *          VHExternalTools.
 */
class VHExtTool3RDrop
{
    public:

        /**
         * @brief Конструктор.
         */
        VHExtTool3RDrop();

        /**
         * @brief Выполняет split-преобразование через pushk2pre3rdrop.
         * @param arrsrc Исходный массив байт.
         * @param offset Смещение в байтах (утилита использует только для проверки границ).
         * @param count Число блоков (не более 256).
         * @param bsize Размер блока в байтах.
         * @param workingfolder Базовая папка операции (файлы размещаются в подпапке rdrop).
         * @return vok при успехе, иначе код ошибки.
         */
        verr CallRDropToolSplit(
            const std::vector<uint8_t> & arrsrc,
            size_t offset,
            size_t count,
            size_t bsize,
            const std::string & workingfolder);

        /**
         * @brief Выполняет merge-сборку исходного массива через pushk2pre3rdrop.
         * @details Параметры блоков должны совпадать с теми, что передавались в
         *          CallRDropToolSplit(): утилита восстанавливает `count` блоков по
         *          `bsize` байт от начала файла, смещение в merge не поддерживается.
         * @param arrsrc Преобразованный массив байт (результат split).
         * @param arrtbl RDROP-таблица (результат split).
         * @param offset Смещение в байтах; допускается только 0.
         * @param count Число блоков (не более 256).
         * @param bsize Размер блока в байтах.
         * @param workingfolder Базовая папка операции (файлы размещаются в подпапке rdrop).
         * @return vok при успехе, иначе код ошибки.
         */
        verr CallRDropToolMerge(
            const std::vector<uint8_t> & arrsrc,
            const std::vector<uint8_t> & arrtbl,
            size_t offset,
            size_t count,
            size_t bsize,
            const std::string & workingfolder);

        /**
         * @brief Возвращает результат последнего CallRDropToolSplit().
         * @return Ссылка на преобразованный массив (пустой при ошибке).
         */
        const std::vector<uint8_t> & resultarr() const;

        /**
         * @brief Возвращает RDROP-таблицу последнего CallRDropToolSplit().
         * @return Ссылка на таблицу (пустая при ошибке).
         */
        const std::vector<uint8_t> & resulttbl() const;

        /**
         * @brief Возвращает результат последнего CallRDropToolMerge().
         * @return Ссылка на восстановленный массив (пустой при ошибке).
         */
        const std::vector<uint8_t> & merged() const;

    private:

        /// @brief Предельное число ячеек: таблица слоя утилиты имеет 256 байт.
        static constexpr size_t maxCells = 256;

        /// @brief Предельное число слоёв RDROP-таблицы.
        static constexpr uint8_t maxLayers = 16;

        /// @brief Результат последнего split-вызова.
        std::vector<uint8_t> dstarr;

        /// @brief RDROP-таблица последнего split-вызова.
        std::vector<uint8_t> dsttbl;

        /// @brief Результат последнего merge-вызова.
        std::vector<uint8_t> mergedarr;

        /**
         * @brief Проверяет параметры блочной операции (split и merge).
         * @param arrsrc Массив байт, который обрабатывает утилита.
         * @param offset Смещение в байтах.
         * @param count Число блоков.
         * @param bsize Размер блока в байтах.
         * @return vok или errToolBadParams.
         */
        static verr ValidateBlocks(const std::vector<uint8_t> & arrsrc,
                                   size_t offset,
                                   size_t count,
                                   size_t bsize);

        /**
         * @brief Проверяет RDROP-таблицу и смещение merge-вызова.
         * @param arrtbl RDROP-таблица.
         * @param offset Смещение в байтах (в merge допускается только 0).
         * @return vok или errToolBadParams.
         */
        static verr ValidateMerge(const std::vector<uint8_t> & arrtbl,
                                  size_t offset);

        /**
         * @brief Пересоздаёт рабочую подпапку операции rdrop.
         * @param workingfolder Базовая папка операции.
         * @param outfolder Полный путь к созданной подпапке.
         * @return vok при успехе, иначе код ошибки.
         */
        static verr PrepareFolder(const std::string & workingfolder,
                                  std::string & outfolder);

        /**
         * @brief Записывает массив в файл рабочей папки.
         * @param filename Путь к файлу.
         * @param data Данные для записи.
         * @param what Назначение файла для текста ошибки.
         * @return vok при успехе, иначе errToolFileError.
         */
        static verr WriteFile(const std::string & filename,
                              const std::vector<uint8_t> & data,
                              const std::string & what);

        /**
         * @brief Записывает входные файлы merge-вызова: данные и RDROP-таблицу.
         * @param folder Рабочая подпапка операции.
         * @param arrsrc Преобразованный массив байт.
         * @param arrtbl RDROP-таблица.
         * @return vok при успехе, иначе errToolFileError.
         */
        static verr WriteMergeInputs(const std::string & folder,
                                     const std::vector<uint8_t> & arrsrc,
                                     const std::vector<uint8_t> & arrtbl);

        /**
         * @brief Вызывает утилиту в режиме split и читает результаты.
         * @param folder Рабочая подпапка операции.
         * @param offset Смещение в байтах.
         * @param count Число блоков.
         * @param bsize Размер блока в байтах.
         * @return vok при успехе, иначе код ошибки.
         */
        verr SplitRun(const std::string & folder,
                      size_t offset,
                      size_t count,
                      size_t bsize);

        /**
         * @brief Вызывает утилиту в режиме merge и читает результат.
         * @param folder Рабочая подпапка операции.
         * @param offset Смещение в байтах (всегда 0).
         * @param count Число блоков.
         * @param bsize Размер блока в байтах.
         * @param srcsize Ожидаемый размер восстановленного массива.
         * @return vok при успехе, иначе код ошибки.
         */
        verr MergeRun(const std::string & folder,
                      size_t offset,
                      size_t count,
                      size_t bsize,
                      size_t srcsize);

        /**
         * @brief Проверяет наличие утилиты и вызывает её с аргументами.
         * @param args Аргументы командной строки утилиты.
         * @return Результат CheckToolRDrop()/CallTool() без подмены кодов.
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
