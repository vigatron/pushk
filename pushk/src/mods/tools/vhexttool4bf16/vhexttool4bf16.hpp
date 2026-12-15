#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "vhplatform.hpp"
#include "tools/exttools/exttools.hpp"

/**
 * @brief Обёртка вызова внешней утилиты pushk2pre4bf16 (PreFilter 4).
 *
 * Класс разделяет массив BF16-значений (uint16_t, little-endian) на поля:
 * знак (s1/s8), экспоненту (e8), мантиссу (m8) и объединённый sign+mantissa
 * (sm8). Рабочие файлы операции размещаются в подпапке `<workingfolder>/bf16`.
 * Проверка наличия утилиты и вызов выполняются через VHExternalTools.
 *
 * Утилита выполняет только split; обратная сборка BF16 — на стороне проекта.
 */
class VHExtTool4BF16
{
    public:

        /**
         * @brief Результат разделения BF16-массива.
         */
        struct SplitResult {
            std::vector<uint8_t> s1;   ///< Знак: 1 бит на значение, MSB-first.
            std::vector<uint8_t> s8;   ///< Знак: 1 байт на значение (0/1).
            std::vector<uint8_t> e8;   ///< Экспонента: 1 байт на значение.
            std::vector<uint8_t> m8;   ///< Мантисса: 1 байт на значение (0..127).
            std::vector<uint8_t> sm8;  ///< Знак (bit 7) + мантисса (bits 6-0).
        };

        /**
         * @brief Конструктор.
         */
        VHExtTool4BF16();

        /**
         * @brief Разделяет массив BF16 на пять выходных массивов.
         * @param arrsrc Исходный массив (непустой, размер кратен 2).
         * @param workingfolder Базовая папка операции (файлы размещаются в подпапке bf16).
         * @return vok при успехе, иначе код ошибки.
         */
        verr CallSplitTool(const std::vector<uint8_t> & arrsrc,
                           const std::string & workingfolder);

        /**
         * @brief Возвращает результат последнего успешного вызова.
         * @return Ссылка на структуру с пятью массивами.
         */
        const SplitResult & result() const;

        /**
         * @brief Возвращает число BF16-значений для размера входа.
         * @param srcbytes Размер входного массива в байтах.
         * @return srcbytes / 2.
         */
        static size_t ValueCount(size_t srcbytes);

    private:

        /// @brief Результат последнего вызова.
        SplitResult res;

        /**
         * @brief Пересоздаёт рабочую подпапку операции bf16.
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

        /**
         * @brief Проверяет размеры пяти выходных массивов.
         * @param value Результат разделения.
         * @param srcbytes Размер исходного массива в байтах.
         * @return vok или errToolBadResult.
         */
        static verr ValidateSizes(const SplitResult & value, size_t srcbytes);
};
