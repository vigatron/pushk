#include "logblock.hpp"
#include "dbg/globaldbg.hpp"

/**
 * @brief Показать активные участки
 */
void LOGShowAvailBlockMap(const std::vector<uint8_t> & arrsrc, const VHRangesList & chunkslist) {

    // Подготавливаем отрицательные значение по умолчанию
    std::vector<uint8_t> memblkx(arrsrc.size() * 2);
    int16_t * ptr = (int16_t *)memblkx.data();
    for(int i = 0; i < arrsrc.size(); i++) { ptr[i] = -1; }

    // Заполняем данные активных участков поверх отрицательных значений
    for(int rangen = 0; rangen < chunkslist.size(); rangen++ ) {
        const VHRange & range = chunkslist[rangen];

        // Копируем участок
        for(int i = 0; i < range.w(); i++) {
            int offs = range.pos() + i;
            ptr[offs] = *(arrsrc.data() + offs); }
    }

    // Вывод результата
    int wdt = 32;  //  params->algocell ? 8 : 32;
    dbgsrc.nl();
    dbgsrc.memblk16spc(ptr, arrsrc.size(), wdt);
    dbgsrc.nl();
    dbgsrc.flush();

}
