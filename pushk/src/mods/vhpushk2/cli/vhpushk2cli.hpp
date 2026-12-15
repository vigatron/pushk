#pragma once

#include <vector>

#include "vhplatform.hpp"

#include "argsparser.hpp"

/**
 * @brief Класс разбора параметров командной строки для pushk2.
 *
 * Инкапсулирует парсер `VHArgsParser::VHCmdLineParser` и формирование
 * списка допустимых ключей. Класс нестатический: хранит собственный
 * экземпляр парсера в поле `cliparser`.
 */
class VHPushk2CLI
{
    public:
        /**
         * @brief Коды ошибок разбора командной строки.
         */
        enum enErrPushk2CLI
        {
            eErrCliParse = 1    ///< Ошибка разбора/синтаксиса командной строки
        };

        /**
         * @brief Разбирает параметры командной строки.
         * @param argc Количество аргументов.
         * @param argv Массив аргументов.
         * @return vok при успешном разборе, иначе код ошибки.
         */
        verr CheckArgs(int argc, char **argv);

        /**
         * @brief Возвращает внутренний парсер командной строки.
         * @return Ссылка на `VHArgsParser::VHCmdLineParser`.
         */
        VHArgsParser::VHCmdLineParser & parser();

        /**
         * @brief Возвращает внутренний парсер командной строки (только чтение).
         * @return Константная ссылка на `VHArgsParser::VHCmdLineParser`.
         */
        const VHArgsParser::VHCmdLineParser & parser() const;

        /**
         * @brief Выводит справку по параметрам командной строки.
         */
        void ShowUsage();

    private:
        /**
         * @brief Формирует допустимый список параметров, команд и прочего.
         * @return Вектор описаний аргументов.
         */
        std::vector<VHArgsParser::VHArgTypeBase> KeysList();

        /**
         * @brief Задаёт имя и описание приложения для вывода справки.
         */
        void SetupAppInfo();

        // Внутренний парсер командной строки
        VHArgsParser::VHCmdLineParser cliparser;
};