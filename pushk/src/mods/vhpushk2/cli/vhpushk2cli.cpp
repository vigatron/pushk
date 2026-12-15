#include "vhpushk2cli.hpp"

using namespace VHArgsParser;

/**
 * @brief Формирует допустимый список параметров, команд и прочего.
 */
std::vector<VHArgTypeBase> VHPushk2CLI::KeysList() {
    // Конфигурация ключей
    std::vector<VHArgTypeBase> keys = {

        // Command Select
        VHCLIArgCmd("-pack", "Command: Pack file"),
        VHCLIArgCmd("-unpack", "Command: Unpack file"),

        // Input + Output files
        VHCLIArgFile("-srcfile", "", "Source file"),
        VHCLIArgFile("-dstfile", "", "Destination file"),

        // PUSHK2 External Tools ( if not installed on system level)
        VHCLIArgStr("-toolsfolder", "", "External tools folder, default: empty, system environment used"),

        // Optional hints
        VHCLIArgInt("-B", 1024, 1, 16*F1K, "Pack block size, def 1024"),
        VHCLIArgInt("-S", 1024, 1, 16*F1K, "Scan block size, def 1024"),
        VHCLIArgInt("-cd", 0, 0, 4096, "R-Drop block size, 0 = disabled [ 0..4096 ]"),
        VHCLIArgOpt("-cntr", false, "Single-symbol container allowed / disabled (reserved)"),
        VHCLIArgOpt("-userhint-vhcells256", false, "Hint: .cells format 16k"),
        VHCLIArgOpt("-userhint-vhzxscr", false, "Hint: ZX Screen Dump"),
        VHCLIArgOpt("-userhint-xsvf", false, "Hint: FPGA Serial Vector Format xsvf"),
        VHCLIArgOpt("-userhint-bf16array", false, "Hint: BF16 array"),

        // Optional: Temporary working folder. If not set `/tmp/pushk2` assigned
        VHCLIArgStr("-logfolder", "", "Logs folder, default: system temp")
    };

    return keys;
}

/**
 * @brief Задаёт имя и описание приложения для вывода справки.
 */
void VHPushk2CLI::SetupAppInfo() {

    cliparser.setAppName("pushk2");
    cliparser.setAppDesc("PUSHK compression tool. V0.1.0");
}

/**
 * @brief Разбирает параметры командной строки.
 */
verr VHPushk2CLI::CheckArgs(int argc, char **argv) {

    SetupAppInfo();

    // Wrong args or syntax error ?
    std::vector<VHArgTypeBase> keys = KeysList();
    verr status = cliparser.ParseCommandLine(keys, argc, argv);

    if (vok != status) {
        cliparser.ShowUsage(keys);
        return verrmsg(eErrCliParse, "Error parsing command line");
    }

    return vok;
}

/**
 * @brief Возвращает внутренний парсер командной строки.
 */
VHArgsParser::VHCmdLineParser & VHPushk2CLI::parser() {
    return cliparser;
}

const VHArgsParser::VHCmdLineParser & VHPushk2CLI::parser() const {
    return cliparser;
}

/**
 * @brief Выводит справку по параметрам командной строки.
 */
void VHPushk2CLI::ShowUsage()
{
    SetupAppInfo();

    std::vector<VHArgTypeBase> keys = KeysList();
    cliparser.ShowUsage(keys);
}
