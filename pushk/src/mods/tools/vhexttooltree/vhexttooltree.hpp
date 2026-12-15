#pragma once

#include "vhplatform.hpp"
#include "tools/exttoolspath/exttoolspath.hpp"
#include "tools/exttools/exttools.hpp"

class VHExtToolTree
{
    public:

        static const std::string toolNameTree;

        /**
         * @brief Вызывает утилиту vhpack81treesvg для преобразования исходного файла.
         * @param srcfile Путь к исходному файлу.
         * @param outfolder Папка для результата работы утилиты.
         * @return vok при успешном завершении, иначе код ошибки запуска утилиты.
         */
        static verr CallToolSVGTree(
            const std::string & tcode,
            const std::string & scode,
            size_t blockn,
            const std::string & outfolder);

    private:

};