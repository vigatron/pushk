#include "exttoolspath.hpp"

#include <cstdlib>
#include <filesystem>

const std::string VHExternalToolsPath::toolsfolder = "bin/pushk2";

namespace {

/**
 * @brief Хранилище пути, заданного через SetToolsPath().
 * @details Объект создаётся при первом обращении, поэтому не зависит от порядка
 *          инициализации статических объектов в других единицах трансляции.
 * @return Ссылка на хранилище; пустая строка означает "путь не задан".
 */
std::string & ToolsPathOverride() {
    static std::string path;
    return path;
}

/**
 * @brief Возвращает домашнюю директорию пользователя.
 * @return Значение переменной окружения HOME или пустая строка, если она не задана.
 */
std::string HomeDir() {
    const char *home = std::getenv("HOME");

    if (!home || !*home)
        return std::string();

    return std::string(home);
}

/**
 * @brief Удаляет хвостовые разделители пути, чтобы избежать двойных слешей.
 * @param path Путь к папке.
 * @return Путь без завершающих символов '/'.
 */
std::string StripTrailingSlashes(const std::string & path) {
    std::string trimmed = path;

    while (!trimmed.empty() && trimmed.back() == '/')
        trimmed.pop_back();

    return trimmed;
}

} // namespace

/**
 * @brief Задаёт папку с внешними утилитами.
 * @details Абсолютный путь используется как есть, относительный — от `$HOME`.
 *          Пустая строка сбрасывает путь к значению по умолчанию (`$HOME/<toolsfolder>`).
 * @note Вызывать один раз при старте, до первого GetToolsFolder() и до создания потоков.
 * @param toolsfolder Полный или относительный (от `$HOME`) путь к папке утилит;
 *                    пустая строка — сброс к пути по умолчанию.
 */
void VHExternalToolsPath::SetToolsPath(const std::string & toolsfolder) {
    const std::string trimmed = StripTrailingSlashes(toolsfolder);
    std::string & slot = ToolsPathOverride();

    if (trimmed.empty()) {
        slot.clear();
        return;
    }

    if (std::filesystem::path(trimmed).is_absolute()) {
        slot = trimmed;
        return;
    }

    const std::string home = HomeDir();
    slot = home.empty() ? std::string() : home + "/" + trimmed;
}

/**
 * @brief Возвращает полный путь к папке с внешними утилитами.
 * @return Путь, заданный через SetToolsPath(), иначе `$HOME/<toolsfolder>`;
 *         пустая строка, если `HOME` не задан.
 */
const std::string & VHExternalToolsPath::GetToolsFolder() {
    if (!ToolsPathOverride().empty())
        return ToolsPathOverride();

    static const std::string toolsFolder = []() {
        const std::string home = HomeDir();

        if (home.empty())
            return std::string();

        return home + "/" + VHExternalToolsPath::toolsfolder;
    }();

    return toolsFolder;
}
