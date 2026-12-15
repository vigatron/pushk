/**
 * @file test_vhexttoolspath.cpp
 * @brief Тест класса VHExternalToolsPath: путь по умолчанию, переопределение и сброс.
 */

#include <cstdlib>
#include <iostream>
#include <string>

#include "exttoolspath.hpp"

/**
 * @brief Проверяет условие и завершает тест с кодом 1 при провале.
 * @param msg Описание проверки.
 * @param expr Проверяемое условие.
 */
static void safeassert(const std::string & msg, bool expr) {

    if (!expr) {
        std::cout << "safeassert() FAILED on " << msg << std::endl;
        exit(1);
    }
}

/**
 * @brief Возвращает домашнюю директорию из окружения теста.
 * @return Значение HOME или пустая строка.
 */
static std::string homeDir() {

    const char *home = std::getenv("HOME");
    return (home && *home) ? std::string(home) : std::string();
}

int main() {

    const std::string home = homeDir();

    if (home.empty()) {
        std::cout << "HOME is not set: test cannot run" << std::endl;
        return 1;
    }

    // 1. Тест ожидает, что HOME не менялся другими тестами процесса.
    // Значение по умолчанию: $HOME/<toolsfolder>
    safeassert("Default tools folder",
               VHExternalToolsPath::GetToolsFolder() == home + "/" + VHExternalToolsPath::toolsfolder);

    // 2. Абсолютный путь используется как есть
    VHExternalToolsPath::SetToolsPath("/opt/pushk2/tools");
    safeassert("Absolute tools folder", VHExternalToolsPath::GetToolsFolder() == "/opt/pushk2/tools");

    // 3. Относительный путь трактуется от $HOME
    VHExternalToolsPath::SetToolsPath("bin/pushk2dev");
    safeassert("Relative tools folder", VHExternalToolsPath::GetToolsFolder() == home + "/bin/pushk2dev");

    // 4. Хвостовые разделители отбрасываются
    VHExternalToolsPath::SetToolsPath("bin/pushk2dev/");
    safeassert("Trailing slash", VHExternalToolsPath::GetToolsFolder() == home + "/bin/pushk2dev");

    VHExternalToolsPath::SetToolsPath("/opt/pushk2/tools//");
    safeassert("Trailing slashes (absolute)", VHExternalToolsPath::GetToolsFolder() == "/opt/pushk2/tools");

    // 5. Сброс пустой строкой возвращает путь по умолчанию
    VHExternalToolsPath::SetToolsPath("");
    safeassert("Reset to default",
               VHExternalToolsPath::GetToolsFolder() == home + "/" + VHExternalToolsPath::toolsfolder);

    // 6. Повторная установка после сброса снова работает
    VHExternalToolsPath::SetToolsPath("/srv/tools");
    safeassert("Set after reset", VHExternalToolsPath::GetToolsFolder() == "/srv/tools");

    std::cout << "TestVHExtToolSpath: all checks passed" << std::endl;
    return 0;
}
