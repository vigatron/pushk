#pragma once

#include "../cli/vhpushk2cli.hpp"
#include "vhfsys.hpp"

#include <string>

class sInParams;

class VHPushK2CLIConfig
{
public:
    /**
     * @brief Коды ошибок заполнения параметров.
     * @note Значения не пересекаются с `VHPushk2CLI::eErrCliParse` (1)
     *       и кодами `VHPushK2::enErrPushK2` (начиная с 10).
     */
    enum enErrCLIConfig
    {
        eErrNoCommand = 2,      ///< Не задана команда (`-pack` / `-unpack`)
        eErrNoSrcFile = 3,      ///< Не задан исходный файл
        eErrNoDstFile = 4,      ///< Не задан выходной файл
        eErrLogFolder = 5,      ///< Не удалось создать папку логов
        eErrToolsFolder = 6     ///< Не удалось определить папку утилит
    };

    explicit VHPushK2CLIConfig(const VHPushk2CLI &cli) : m_cli(cli) {}


    /**
     * @brief Определяет режим работы по команде CLI.
     * @param iparams Структура параметров, куда пишется режим.
     * @return vok при успехе, `eErrNoCommand` если команда не задана.
     */
    verr FillMode(sInParams &iparams);

private:

    /**
     * @brief Переносит разобранные параметры CLI в `sInParams`.
     * @param iparams Структура параметров, которую нужно заполнить.
     * @return vok при успехе, иначе код из `enErrCLIConfig`.
     */
    verr FillParametersPackMode(sInParams &iparams);

    /** */
    verr FillParametersUnpackMode(sInParams &iparams);

    verr FillInputFile(sInParams &iparams);

    verr FillOutputFile(sInParams &iparams);

    verr FillLogFolder(sInParams &iparams);
    verr FillToolsFolder();
    verr FillHints(sInParams &iparams);
    void FillBasicParams(sInParams &iparams);

    const VHPushk2CLI &m_cli;

    /**
     * @brief Срезает выходное расширение `.pushk` с имени файла.
     * @details Если `fname` заканчивается на `.pushk` и перед суффиксом
     *          стоит не разделитель пути (`/` или `\`), возвращает имя
     *          без суффикса. Во всех остальных случаях (нет суффикса,
     *          только `.pushk`, `dir/.pushk`, другое написание регистра)
     *          возвращает `fname` без изменений.
     * @param fname Имя (путь) файла, обычно исходный файл распаковки.
     * @return Имя без `.pushk` или исходное `fname`, если срезать нечего.
     */
    std::string replace_output_extension(const std::string & fname);
};
