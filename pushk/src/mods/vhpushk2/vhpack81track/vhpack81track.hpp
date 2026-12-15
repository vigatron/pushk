#pragma once

#include <cstdint>
#include <vector>

/**
 * @brief Один поток (трек) конвейера PUSHK: хранит текущий блок данных.
 *
 * Фильтры и упаковку (GKeys + Huffman) выполняет VHPack81Operator;
 * трек отвечает только за хранение промежуточного блока.
 */
class VHPack81Track {
  public:

    /** @brief Конструктор по умолчанию. */
    VHPack81Track();

    /**
     * @brief Возвращает текущий блок данных трека.
     * @return Ссылка на arrContent.
     */
    const std::vector<uint8_t> &GetContent() const;

    /**
     * @brief Записывает текущий блок данных в трек.
     * @param arr Исходный массив данных.
     */
    void SetContent(const std::vector<uint8_t> & arr);

  private:

    /** @brief Текущий блок данных. */
    std::vector<uint8_t> arrContent;

};
