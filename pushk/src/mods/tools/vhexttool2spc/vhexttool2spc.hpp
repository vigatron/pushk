#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "vhplatform.hpp"
#include "tools/exttools/exttools.hpp"

/**
 * @brief Обёртка вызова внешней утилиты pushk2pre2spc (PreFilter 2).
 *
 * Утилита выполняет representation analysis: карта присутствия байтов и спектр
 * частот. Данные не преобразуются — результат является диагностическим и
 * сохраняется в бинарный stat-файл из 1024 байт (uint32_t spectrum[256]).
 *
 * Рабочие файлы операции размещаются в подпапке <workingfolder>/spc.
 * Пути к утилитам вычисляются через VHExternalToolsPath, проверка наличия —
 * через VHExternalTools::CheckToolSpc(), вызов — через VHExternalTools::CallTool().
 */
class VHExtTool2Spc
{
    public:

        /**
         * @brief Результат анализа спектра символов.
         */
        struct SpectrumResult {
            std::array<uint32_t, 256> spectrum{};  ///< Счётчики вхождений по значениям 0..255
            std::array<uint8_t, 256> presence{};   ///< 0/1: значение встречается в блоке
            size_t distinct = 0;                   ///< Количество различных значений
        };

        /// @brief Ошибка параметров: пустой источник/папка, offset > 65535, выход за границы.
        static constexpr uint16_t errorSpcBadParams = VHExternalTools::errToolBadParams;

        /// @brief Ошибка stat-файла: отсутствует или размер не равен 1024 Б.
        static constexpr uint16_t errorSpcBadStatFile = VHExternalTools::errToolBadResult;

        /**
         * @brief Конструктор.
         */
        VHExtTool2Spc();

        /**
         * @brief Выполняет анализ массива байт через pushk2pre2spc.
         * @param arrsrc Исходный массив байт (записывается в рабочую папку).
         * @param offset Смещение в массиве (0..65535).
         * @param length Число анализируемых байт, 0 — до конца массива.
         * @param workingfolder Базовая папка операции (файлы размещаются в подпапке spc).
         * @return vok при успехе, иначе код ошибки.
         */
        verr CallSpcTool(
            const std::vector<uint8_t> & arrsrc,
            size_t offset,
            size_t length,
            const std::string & workingfolder);

        /**
         * @brief Выполняет анализ существующего файла через pushk2pre2spc.
         * @param srcfile Путь к исходному файлу.
         * @param offset Смещение в файле (0..65535).
         * @param length Число анализируемых байт, 0 — до конца файла.
         * @param workingfolder Базовая папка операции (файлы размещаются в подпапке spc).
         * @return vok при успехе, иначе код ошибки.
         */
        verr CallSpcToolFile(
            const std::string & srcfile,
            size_t offset,
            size_t length,
            const std::string & workingfolder);

        /**
         * @brief Возвращает результат последнего успешного вызова.
         * @return Ссылка на структуру спектра.
         */
        const SpectrumResult & result() const;

    private:

        /// @brief Максимальное значение смещения, поддерживаемое CLI утилиты.
        static constexpr size_t maxOffset = 65535;

        /// @brief Размер stat-файла: 256 значений uint32_t.
        static constexpr size_t statFileBytes = 256 * sizeof(uint32_t);

        SpectrumResult res;

        /**
         * @brief Проверяет размер источника, лимит offset и границы блока.
         * @param srcsize Размер источника в байтах.
         * @param offset Смещение в источнике.
         * @param length Число байт, 0 — до конца источника.
         * @return vok или errorSpcBadParams.
         */
        static verr ValidateBounds(size_t srcsize, size_t offset, size_t length);

        /**
         * @brief Пересоздаёт рабочую подпапку операции.
         * @param workingfolder Базовая папка операции.
         * @param outfolder Полный путь к созданной подпапке spc.
         * @return vok при успехе, иначе код ошибки.
         */
        static verr PrepareFolder(const std::string & workingfolder, std::string & outfolder);

        /**
         * @brief Записывает исходный массив в файл рабочей папки.
         * @param folder Рабочая папка операции.
         * @param arrsrc Исходный массив байт.
         * @param outsrcfile Путь к созданному файлу.
         * @return vok при успехе, иначе код ошибки.
         */
        static verr WriteSource(const std::string & folder,
                                const std::vector<uint8_t> & arrsrc,
                                std::string & outsrcfile);

        /**
         * @brief Проверяет утилиту и вызывает её с параметрами анализа.
         * @param srcfile Исходный файл.
         * @param offset Смещение.
         * @param length Число байт (0 — до конца файла).
         * @param statfile Путь к выходному stat-файлу.
         * @return Результат CheckToolSpc()/CallTool() без подмены кодов.
         */
        static verr RunTool(const std::string & srcfile,
                            size_t offset,
                            size_t length,
                            const std::string & statfile);

        /**
         * @brief Читает stat-файл в spectrum результата.
         * @param statfile Путь к stat-файлу.
         * @return vok или errorSpcBadStatFile.
         */
        verr ReadStatFile(const std::string & statfile);

        /**
         * @brief Заполняет presence и distinct по прочитанному спектру.
         */
        void BuildPresence();
};
