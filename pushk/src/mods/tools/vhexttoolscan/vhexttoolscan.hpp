#pragma once

#include "vhplatform.hpp"
#include "tools/exttoolspath/exttoolspath.hpp"
#include "tools/exttools/exttools.hpp"

class VHExtToolScan
{
    public:

        static const std::string toolNameScan;

        /**
         * @brief Вызывает утилиту pushk2scn1svg для преобразования исходного файла.
         * @param srcfile Путь к исходному файлу.
         * @param outfolder Папка для результата работы утилиты.
         * @return vok при успешном завершении, иначе код ошибки запуска утилиты.
         */
        static verr CallToolSVGScan(const std::string & srcfile, const std::string & outfolder);

    private:

};