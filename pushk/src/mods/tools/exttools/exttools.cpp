#include "exttools.hpp"

#include <cstdio>
#include <cstdlib>
#include <sys/wait.h>
#include <utility>

// PUSHK2 External Filters Tools
const std::string VHExternalTools::toolNameMove   = "pushk2pre1move";
const std::string VHExternalTools::toolNameSpct   = "pushk2pre2spc";
const std::string VHExternalTools::toolNameRDrp   = "pushk2pre3rdrop";
const std::string VHExternalTools::toolNameBF16   = "pushk2pre4bf16";
const std::string VHExternalTools::toolNameXSVF   = "pushk2pre5xsvf";
const std::string VHExternalTools::toolNameSplMr  = "pushk2pre6splmr";
const std::string VHExternalTools::toolNameRLE    = "pushk2pre7rle";

// Inspector Tools
const std::string VHExternalTools::toolNameScan = "pushk2scn1svg";

// Huffman compressor Tools
const std::string VHExternalTools::toolNameTree = "vhpack81treesvg";

/**
 * @brief Возвращает полный путь к внешней утилите по её имени.
 * @param toolname Имя бинарного файла утилиты.
 * @return Полный путь к утилите или пустая строка, если папка с утилитами не найдена.
 */
std::string VHExternalTools::GetFullToolPath(const std::string & toolname) {
    const std::string & toolsFolder = VHExternalToolsPath::GetToolsFolder();

    if (toolsFolder.empty())
        return {};

    return toolsFolder + "/" + toolname;
}

/**
 * @brief Экранирует строку для безопасной передачи в системную оболочку.
 * @param value Исходная строка.
 * @return Строка, заключённая в одинарные кавычки.
 */
std::string VHExternalTools::ShellQuote(const std::string & value) {
    std::string quoted = "'";

    for (const char ch : value) {
        if (ch == '\'')
            quoted += "'\\''";
        else
            quoted += ch;
    }

    quoted += "'";
    return quoted;
}

/**
 * @brief Проверяет наличие утилиты pushk2pre1move.
 * @return vok, если утилита запускается с параметром --version и завершается успешно.
 */
verr VHExternalTools::CheckToolMove() {
    const std::string toolPath = GetFullToolPath(toolNameMove);

    if (toolPath.empty())
        return verror(errToolNotFound);

    const std::string cmdcheck = ShellQuote(toolPath) + " --version";

    const int r = std::system(cmdcheck.c_str());

    if (r == -1)
        return verror(errToolNotFound);

    if (!WIFEXITED(r))
        return verror(errToolExecError);

    const int retcode = WEXITSTATUS(r);

    if (retcode == 127)
        return verror(errToolNotFound);

    if (retcode != 0)
        return verror(errToolNACK);

    return vok;
}

/**
 * @brief Проверяет наличие утилиты pushk2pre2spc.
 * @return vok, если утилита запускается с параметром --version и завершается успешно.
 */
verr VHExternalTools::CheckToolSpc() {
    const std::string toolPath = GetFullToolPath(toolNameSpct);

    if (toolPath.empty())
        return verror(errToolNotFound);

    const std::string cmdcheck = ShellQuote(toolPath) + " --version > /dev/null 2>&1";

    const int r = std::system(cmdcheck.c_str());

    if (r == -1)
        return verror(errToolNotFound);

    if (!WIFEXITED(r))
        return verror(errToolExecError);

    const int retcode = WEXITSTATUS(r);

    if (retcode == 127)
        return verror(errToolNotFound);

    if (retcode != 0)
        return verror(errToolNACK);

    return vok;
}

/**
 * @brief Проверяет наличие утилиты pushk2pre3rdrop.
 * @return vok, если утилита запускается с параметром --version и завершается успешно.
 */
verr VHExternalTools::CheckToolRDrop() {

    const std::string toolPath = GetFullToolPath(toolNameRDrp);

    if (toolPath.empty())
        return verror(errToolNotFound);

    const std::string cmdcheck = ShellQuote(toolPath) + " --version > /dev/null 2>&1";

    const int r = std::system(cmdcheck.c_str());

    if (r == -1)
        return verror(errToolNotFound);

    if (!WIFEXITED(r))
        return verror(errToolExecError);

    const int retcode = WEXITSTATUS(r);

    if (retcode == 127)
        return verror(errToolNotFound);

    if (retcode != 0)
        return verror(errToolNACK);

    return vok;
}

/**
 * @brief Проверяет наличие утилиты pushk2scn1svg.
 * @return vok, если утилита запускается с параметром --version и завершается успешно.
 */
verr VHExternalTools::CheckToolSVGScan() {
    const std::string toolPath = GetFullToolPath(toolNameScan);

    if (toolPath.empty())
        return verror(errToolNotFound);

    const std::string cmdcheck = ShellQuote(toolPath) + " --version > /dev/null 2>&1";

    const int r = std::system(cmdcheck.c_str());

    if (r == -1)
        return verror(errToolNotFound);

    if (!WIFEXITED(r))
        return verror(errToolExecError);

    const int retcode = WEXITSTATUS(r);

    if (retcode == 127)
        return verror(errToolNotFound);

    if (retcode != 0)
        return verror(errToolNACK);

    return vok;
}

/**
 * @brief Проверяет наличие утилиты vhpack81treesvg.
 * @return vok, если утилита запускается с параметром --version и завершается успешно.
 */
verr VHExternalTools::CheckToolSVGTree() {
    const std::string toolPath = GetFullToolPath(toolNameTree);

    if (toolPath.empty())
        return verror(errToolNotFound);

    const std::string cmdcheck = ShellQuote(toolPath) + " --version > /dev/null 2>&1";

    const int r = std::system(cmdcheck.c_str());

    if (r == -1)
        return verror(errToolNotFound);

    if (!WIFEXITED(r))
        return verror(errToolExecError);

    const int retcode = WEXITSTATUS(r);

    if (retcode == 127)
        return verror(errToolNotFound);

    if (retcode != 0)
        return verror(errToolNACK);

    return vok;
}

/**
 * @brief Вызывает внешний бинарный инструмент с параметрами и перехватывает его вывод.
 * @param toolname Полный путь к бинарному файлу для запуска.
 * @param arrparams Список параметров, передаваемых утилите.
 * @return std::pair<verr, std::vector<std::string>>, где first — код результата (vok или код ошибки), second — массив строк вывода stdio (stdout и stderr).
 */
std::pair<verr, std::vector<std::string>> VHExternalTools::CallTool(
    const std::string & toolname,
    const std::vector<std::string> & arrparams) {

    std::string cmd = ShellQuote(toolname);

    for (const std::string & param : arrparams)
        cmd += " " + ShellQuote(param);

    cmd += " 2>&1";

    FILE *pipe = popen(cmd.c_str(), "r");

    if (!pipe)
        return { verror(errToolNotFound), {} };

    std::vector<std::string> lines;
    char buffer[F1K];

    while (std::fgets(buffer, sizeof(buffer), pipe)) {
        std::string line(buffer);

        while (!line.empty() && (line.back() == '\n' || line.back() == '\r'))
            line.pop_back();

        lines.push_back(std::move(line));
    }

    const int r = pclose(pipe);

    if (r == -1)
        return { verror(errToolNotFound), std::move(lines) };

    if (!WIFEXITED(r))
        return { verror(errToolExecError), std::move(lines) };

    const int retcode = WEXITSTATUS(r);

    if (retcode == 127)
        return { verror(errToolNotFound), std::move(lines) };

    if (retcode != 0)
        return { verror(errToolNACK), std::move(lines) };

    return { vok, std::move(lines) };
}

/**
 * @brief Возвращает имя бинарного файла утилиты по её типу.
 * @param type Тип утилиты из enum ToolType.
 * @return Имя бинарного файла или пустая строка при неизвестном типе.
 */
std::string VHExternalTools::GetToolName(ToolType type) {
    switch (type) {
        case ToolType::PreMove:   return toolNameMove;
        case ToolType::PreSpc:    return toolNameSpct;
        case ToolType::PreRDrop:  return toolNameRDrp;
        case ToolType::PreBF16:   return toolNameBF16;
        case ToolType::PreXSVF:   return toolNameXSVF;
        case ToolType::PreSplMr:  return toolNameSplMr;
        case ToolType::PreRLE:    return toolNameRLE;
        default:                  return {};
    }
}

/**
 * @brief Возвращает полный путь к внешней утилите по её типу.
 * @param type Тип утилиты из enum ToolType.
 * @return Полный путь к утилите или пустая строка, если папка с утилитами не найдена.
 */
std::string VHExternalTools::GetToolPath(ToolType type) {
    const std::string name = GetToolName(type);
    if (name.empty())
        return {};
    return GetFullToolPath(name);
}

/**
 * @brief Проверяет наличие утилиты по её типу через запуск с параметром --version.
 * @param type Тип утилиты из enum ToolType.
 * @return vok, если утилита найдена и запускается успешно; код ошибки в противном случае.
 */
verr VHExternalTools::CheckTool(ToolType type) {
    switch (type) {
        case ToolType::PreMove:   return CheckToolMove();
        case ToolType::PreSpc:    return CheckToolSpc();
        case ToolType::PreRDrop:  return CheckToolRDrop();
        case ToolType::PreBF16:   return CheckToolBF16();
        case ToolType::PreXSVF:   return CheckToolXSVF();
        case ToolType::PreSplMr:  return CheckToolSplMr();
        case ToolType::PreRLE:    return CheckToolRLE();
        default:                  return verror(errToolNotFound);
    }
}

/**
 * @brief Проверяет наличие утилиты pushk2pre4bf16.
 * @return vok, если утилита запускается с параметром --version и завершается успешно.
 */
verr VHExternalTools::CheckToolBF16() {
    const std::string toolPath = GetFullToolPath(toolNameBF16);

    if (toolPath.empty())
        return verror(errToolNotFound);

    const std::string cmdcheck = ShellQuote(toolPath) + " --version > /dev/null 2>&1";

    const int r = std::system(cmdcheck.c_str());

    if (r == -1)
        return verror(errToolNotFound);

    if (!WIFEXITED(r))
        return verror(errToolExecError);

    const int retcode = WEXITSTATUS(r);

    if (retcode == 127)
        return verror(errToolNotFound);

    if (retcode != 0)
        return verror(errToolNACK);

    return vok;
}

/**
 * @brief Проверяет наличие утилиты pushk2pre5xsvf.
 * @return vok, если утилита запускается с параметром --version и завершается успешно.
 */
verr VHExternalTools::CheckToolXSVF() {
    const std::string toolPath = GetFullToolPath(toolNameXSVF);

    if (toolPath.empty())
        return verror(errToolNotFound);

    const std::string cmdcheck = ShellQuote(toolPath) + " --version > /dev/null 2>&1";

    const int r = std::system(cmdcheck.c_str());

    if (r == -1)
        return verror(errToolNotFound);

    if (!WIFEXITED(r))
        return verror(errToolExecError);

    const int retcode = WEXITSTATUS(r);

    if (retcode == 127)
        return verror(errToolNotFound);

    if (retcode != 0)
        return verror(errToolNACK);

    return vok;
}

/**
 * @brief Проверяет наличие утилиты pushk2pre6splmr.
 * @return vok, если утилита запускается с параметром --version и завершается успешно.
 */
verr VHExternalTools::CheckToolSplMr() {
    const std::string toolPath = GetFullToolPath(toolNameSplMr);

    if (toolPath.empty())
        return verror(errToolNotFound);

    const std::string cmdcheck = ShellQuote(toolPath) + " --version > /dev/null 2>&1";

    const int r = std::system(cmdcheck.c_str());

    if (r == -1)
        return verror(errToolNotFound);

    if (!WIFEXITED(r))
        return verror(errToolExecError);

    const int retcode = WEXITSTATUS(r);

    if (retcode == 127)
        return verror(errToolNotFound);

    if (retcode != 0)
        return verror(errToolNACK);

    return vok;
}

/**
 * @brief Проверяет наличие утилиты pushk2pre7rle.
 * @return vok, если утилита запускается с параметром --version и завершается успешно.
 */
verr VHExternalTools::CheckToolRLE() {
    const std::string toolPath = GetFullToolPath(toolNameRLE);

    if (toolPath.empty())
        return verror(errToolNotFound);

    const std::string cmdcheck = ShellQuote(toolPath) + " --version > /dev/null 2>&1";

    const int r = std::system(cmdcheck.c_str());

    if (r == -1)
        return verror(errToolNotFound);

    if (!WIFEXITED(r))
        return verror(errToolExecError);

    const int retcode = WEXITSTATUS(r);

    if (retcode == 127)
        return verror(errToolNotFound);

    if (retcode != 0)
        return verror(errToolNACK);

    return vok;
}
