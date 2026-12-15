#pragma once

#include "vhplatform.hpp"
#include "tools/exttoolspath/exttoolspath.hpp"

#include <string>
#include <vector>
#include <utility>

class VHExternalTools
{
    public:

        /// @brief Типы внешних утилит-фильтров (препроцессоров сжатия)
        enum class ToolType : uint8_t {
            PreMove  = 1,  ///< pushk2pre1move  — Block Move / Transform
            PreSpc   = 2,  ///< pushk2pre2spc   — SPC Byte presence map
            PreRDrop = 3,  ///< pushk2pre3rdrop — RDrop Split/Merge
            PreBF16  = 4,  ///< pushk2pre4bf16  — BF16 weight splitter
            PreXSVF  = 5,  ///< pushk2pre5xsvf  — XSVF Split/Merge
            PreSplMr = 6,  ///< pushk2pre6splmr — Split/Merge binary
            PreRLE   = 7,  ///< pushk2pre7rle   — 7-bit RLE Packer
        };

        // Inspector related
        static const std::string toolNameScan;
        static const std::string toolNameTree;

        // Operator related (Pre-filters)
        static const std::string toolNameMove;
        static const std::string toolNameSpct;
        static const std::string toolNameRDrp;
        static const std::string toolNameBF16;
        static const std::string toolNameXSVF;
        static const std::string toolNameSplMr;
        static const std::string toolNameRLE;

        /**
         * @brief Возвращает имя бинарного файла утилиты по её типу.
         * @param type Тип утилиты из enum ToolType.
         * @return Имя бинарного файла (например, "pushk2pre1move") или пустая строка при неизвестном типе.
         */
        static std::string GetToolName(ToolType type);

        /**
         * @brief Возвращает полный путь к внешней утилите по её типу.
         * @param type Тип утилиты из enum ToolType.
         * @return Полный путь к утилите или пустая строка, если папка с утилитами не найдена.
         */
        static std::string GetToolPath(ToolType type);

        /**
         * @brief Проверяет наличие утилиты по её типу через запуск с параметром --version.
         * @param type Тип утилиты из enum ToolType.
         * @return vok, если утилита найдена и запускается успешно; код ошибки в противном случае.
         */
        static verr CheckTool(ToolType type);

        /**
         * @brief Возвращает полный путь к внешней утилите по её имени.
         * @param toolname Имя бинарного файла утилиты.
         * @return Полный путь к утилите или пустая строка, если папка с утилитами не найдена.
         */
        static std::string GetFullToolPath(const std::string & toolname);

        static verr CheckToolMove();
        static verr CheckToolSpc();
        static verr CheckToolRDrop();
        static verr CheckToolBF16();
        static verr CheckToolXSVF();
        static verr CheckToolSplMr();
        static verr CheckToolRLE();
        static verr CheckToolSVGScan();
        static verr CheckToolSVGTree();

        /// @brief Утилита не найдена или папка утилит не определена.
        static const uint16_t errToolNotFound = 3000;

        /// @brief Процесс утилиты завершился некорректно.
        static const uint16_t errToolExecError = 3001;

        /// @brief Утилита вернула ненулевой код.
        static const uint16_t errToolNACK = 3002;

        /// @brief Неверные параметры обёртки (пустой источник/папка, размеры, offset).
        static const uint16_t errToolBadParams = 3010;

        /// @brief Артефакт отсутствует, пуст или имеет неверный размер.
        static const uint16_t errToolBadResult = 3011;

        /// @brief Неверная конфигурация обёртки (например, minrle > maxrle).
        static const uint16_t errToolBadConfig = 3012;

        /// @brief Ошибка подготовки рабочей папки операции.
        static const uint16_t errToolFolderError = 3013;

        /// @brief Ошибка записи/чтения локального файла операции.
        static const uint16_t errToolFileError = 3014;

        /**
         * @brief Экранирует строку для безопасной передачи в системную оболочку.
         * @param value Исходная строка.
         * @return Строка, заключённая в одинарные кавычки.
         */
        static std::string ShellQuote(const std::string & value);

        /**
         * @brief Вызывает внешний бинарный инструмент с параметрами и перехватывает его вывод.
         * @param toolname Полный путь к бинарному файлу для запуска.
         * @param arrparams Список параметров, передаваемых утилите.
         * @return  std::pair<verr, std::vector<std::string>>, где
         *          first — код результата (vok или код ошибки),
         *          second — массив строк вывода stdio (stdout и stderr).
         */
        static std::pair<verr, std::vector<std::string>> CallTool(
            const std::string & toolname,
            const std::vector<std::string> & arrparams);

    private:

};
