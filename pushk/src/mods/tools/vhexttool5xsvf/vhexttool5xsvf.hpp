#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "vhplatform.hpp"
#include "tools/exttools/exttools.hpp"

/**
 * @brief Обёртка вызова внешней утилиты pushk2pre5xsvf (PreFilter 5).
 *
 * Класс обратимо делит XSVF-файл на поток команд (cmd) и поток данных (data),
 * а также собирает исходный файл обратно. Рабочие файлы операции размещаются
 * в подпапке `<workingfolder>/xsvf`. Проверка наличия утилиты и вызов
 * выполняются через VHExternalTools.
 */
class VHExtTool5XSVF
{
    public:

        /**
         * @brief Конструктор.
         */
        VHExtTool5XSVF();

        /**
         * @brief Делит XSVF-файл на потоки cmd и data.
         * @param arrsrc Исходный XSVF (непустой).
         * @param workingfolder Базовая папка операции (файлы размещаются в подпапке xsvf).
         * @return vok при успехе, иначе код ошибки.
         */
        verr CallSplitTool(const std::vector<uint8_t> & arrsrc,
                           const std::string & workingfolder);

        /**
         * @brief Собирает XSVF-файл из потоков cmd и data.
         * @param cmd Поток команд (непустой).
         * @param data Поток данных (непустой).
         * @param workingfolder Базовая папка операции.
         * @return vok при успехе, иначе код ошибки.
         */
        verr CallMergeTool(const std::vector<uint8_t> & cmd,
                           const std::vector<uint8_t> & data,
                           const std::string & workingfolder);

        /**
         * @brief Возвращает поток команд последнего CallSplitTool().
         * @return Ссылка на поток команд.
         */
        const std::vector<uint8_t> & cmd() const;

        /**
         * @brief Возвращает поток данных последнего CallSplitTool().
         * @return Ссылка на поток данных.
         */
        const std::vector<uint8_t> & data() const;

        /**
         * @brief Возвращает результат последнего CallMergeTool().
         * @return Ссылка на собранный XSVF.
         */
        const std::vector<uint8_t> & merged() const;

    private:

        /// @brief Поток команд.
        std::vector<uint8_t> cmdarr;

        /// @brief Поток данных.
        std::vector<uint8_t> dataarr;

        /// @brief Результат merge.
        std::vector<uint8_t> mergedarr;

        /**
         * @brief Очищает результаты предыдущих вызовов.
         */
        void Clear();

        /**
         * @brief Пересоздаёт рабочую подпапку операции xsvf.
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
