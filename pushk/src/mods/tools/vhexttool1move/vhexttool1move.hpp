#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <sstream>

#include "vhplatform.hpp"
#include "tools/exttools/exttools.hpp"

class VHExtTool1Move
{
    public:
        /**
         * @brief Запись преобразования формата (format/scaler).
         */
        struct TransformEntry {
            int format;
            int scaler;
        };

        /**
         * @brief Конфигурация счетчика.
         */
        struct CounterConfig {
            int init = 0;
            int step = 1;
            int volume = 2048;
            int unitsz = 8;
        };

        /**
         * @brief Полная конфигурация Move-фильтра.
         */
        struct MoveFilterConfig {
            CounterConfig counter;
            std::vector<TransformEntry> src;
            std::vector<TransformEntry> dst;
        };

        VHExtTool1Move();

        // ===== Preset Configurations =====

        /**
         * @brief Пресет cl_filter_b (default, ранее vhcells256).
         * @return Конфигурация для cl_filter_b.
         */
        static MoveFilterConfig PresetClFilterB();

        /**
         * @brief Пресет zx_filter_b.
         * @return Конфигурация для zx_filter_b.
         */
        static MoveFilterConfig PresetZxFilterB();

        /**
         * @brief Обратный пресет cl_filter_br (swap src/dst пресета cl_filter_b).
         * @details Восстанавливает исходный массив после прямого фильтра
         *          cl_filter_b (обратная трансформация утилиты).
         * @return Конфигурация для cl_filter_br.
         */
        static MoveFilterConfig PresetClFilterBr();

        /**
         * @brief Обратный пресет zx_filter_br (swap src/dst пресета zx_filter_b).
         * @return Конфигурация для zx_filter_br.
         */
        static MoveFilterConfig PresetZxFilterBr();

        /**
         * @brief Строит обратную конфигурацию: swap `src` и `dst`, `counter` без изменений.
         * @details Корректно для симметричных пресетов `*_b` / `*_br`
         *          (утилита гарантирует обратимость трансформации).
         * @param cfg Прямая конфигурация фильтра.
         * @return Обратная конфигурация фильтра.
         */
        static MoveFilterConfig InverseMoveFilterConfig(const MoveFilterConfig &cfg);

        // ===== YAML Generation =====

        /**
         * @brief Генерирует YAML-строку из конфигурации MoveFilterConfig.
         * @param cfg Конфигурация фильтра.
         * @return YAML-строка.
         */
        static std::string GenerateMoveFilterYaml(const MoveFilterConfig& cfg);

        /**
         * @brief Генерирует YAML-конфигурацию как вектор байт из структуры.
         * @param cfg Конфигурация фильтра.
         * @return Вектор байт с YAML-конфигурацией.
         */
        static std::vector<uint8_t> GenerateMoveFilterYamlBytes(const MoveFilterConfig& cfg);

        // ===== Existing API =====

        /**
         * @brief Вызывает утилиту pushk2pre1move для преобразования данных.
         * @param arrsrc Исходный массив байт.
         * @param offset Смещение в исходном массиве.
         * @param arryml YAML конфигурация преобразования.
         * @param workingfolder Базовая рабочая папка (создаётся подпапка move/).
         * @return vok при успешном завершении, иначе код ошибки.
         */
        verr CallMoveTool(
            const std::vector<uint8_t> & arrsrc,
            const size_t offset,
            const std::vector<uint8_t> & arryml,
            const std::string & workingfolder);

        /**
         * @brief Возвращает результат последнего вызова CallMoveTool.
         * @return Ссылка на вектор с результатом.
         */
        const std::vector<uint8_t> & result();

    private:
        std::vector<uint8_t> dstarr;

        //
        verr WriteInputFiles(const std::string& folder,
                             const std::vector<uint8_t>& arrsrc,
                             const std::vector<uint8_t>& arryml,
                             std::string& outSrcFile,
                             std::string& outCfgFile,
                             std::string& outDstFile);

        //
        verr ExecuteTool(const std::string& toolPath,
                         const std::vector<std::string>& args);
        //
        verr ReadResultFile(const std::string& dstFile);
};