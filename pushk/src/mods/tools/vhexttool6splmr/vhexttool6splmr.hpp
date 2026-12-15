#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "vhplatform.hpp"
#include "tools/exttools/exttools.hpp"

/**
 * @brief Обёртка вызова внешней утилиты pushk2pre6splmr (PreFilter 6).
 *
 * Класс выполняет split-разделение массива на части заданных размеров и
 * merge-сборку исходного массива обратно. Рабочие файлы операции размещаются
 * в подпапке `<workingfolder>/splmr`. Проверка наличия утилиты и вызов
 * выполняются через VHExternalTools.
 */
class VHExtTool6Splmr
{
    public:

        /**
         * @brief Конструктор.
         */
        VHExtTool6Splmr();

        /**
         * @brief Делит массив на части заданных размеров через pushk2pre6splmr.
         * @param arrsrc Исходный массив байт.
         * @param partsizes Размеры частей в байтах (сумма должна равняться размеру источника).
         * @param workingfolder Базовая папка операции (файлы размещаются в подпапке splmr).
         * @return vok при успехе, иначе код ошибки.
         */
        verr CallSplitTool(const std::vector<uint8_t> & arrsrc,
                           const std::vector<size_t> & partsizes,
                           const std::string & workingfolder);

        /**
         * @brief Собирает исходный массив из частей через pushk2pre6splmr.
         * @param parts Части в порядке следования.
         * @param workingfolder Базовая папка операции (файлы размещаются в подпапке splmr).
         * @return vok при успехе, иначе код ошибки.
         */
        verr CallMergeTool(const std::vector<std::vector<uint8_t>> & parts,
                           const std::string & workingfolder);

        /**
         * @brief Возвращает части последнего успешного CallSplitTool().
         * @return Ссылка на массив частей.
         */
        const std::vector<std::vector<uint8_t>> & parts() const;

        /**
         * @brief Возвращает результат последнего успешного CallMergeTool().
         * @return Ссылка на собранный массив.
         */
        const std::vector<uint8_t> & merged() const;

    private:

        /// @brief Части последнего split-вызова.
        std::vector<std::vector<uint8_t>> partarr;

        /// @brief Результат последнего merge-вызова.
        std::vector<uint8_t> mergedarr;

        /**
         * @brief Проверяет размеры частей и их сумму.
         * @param arrsrc Исходный массив.
         * @param partsizes Размеры частей.
         * @return vok или errToolBadParams.
         */
        static verr ValidateParts(const std::vector<uint8_t> & arrsrc,
                                  const std::vector<size_t> & partsizes);

        /**
         * @brief Формирует строку размеров частей для -splitarr.
         * @param partsizes Размеры частей.
         * @return Строка вида "6144.768".
         */
        static std::string BuildSplitArr(const std::vector<size_t> & partsizes);

        /**
         * @brief Пересоздаёт рабочую подпапку операции splmr.
         * @param workingfolder Базовая папка операции.
         * @param outfolder Полный путь к созданной подпапке.
         * @return vok при успехе, иначе код ошибки.
         */
        static verr PrepareFolder(const std::string & workingfolder,
                                  std::string & outfolder);

        /**
         * @brief Записывает исходный массив в файл рабочей папки.
         * @param folder Рабочая папка операции.
         * @param arrsrc Исходный массив.
         * @param outsrcfile Путь к созданному файлу.
         * @return vok при успехе, иначе код ошибки.
         */
        static verr WriteSource(const std::string & folder,
                                const std::vector<uint8_t> & arrsrc,
                                std::string & outsrcfile);

        /**
         * @brief Записывает части для merge в рабочую папку.
         * @param folder Рабочая папка операции.
         * @param parts Части в порядке следования.
         * @param outmergefile Путь к файлу, который создаст утилита.
         * @return vok при успехе, иначе код ошибки.
         */
        static verr WriteParts(const std::string & folder,
                               const std::vector<std::vector<uint8_t>> & parts,
                               std::string & outmergefile);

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
