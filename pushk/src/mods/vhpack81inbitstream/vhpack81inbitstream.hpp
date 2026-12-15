#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

/**
 * @brief Читатель битового потока PUSHK v81 (MSB-first).
 *
 * @details
 * Симметричен записи `VHBitPtr` / `VHPck81OutBitStream`: биты читаются
 * от старшего к младшему внутри каждого байта. В отличие от `VHBitPtr`,
 * позиция потока хранится в `size_t`, а чтение за границей массива не
 * приводит к неопределённому поведению — выставляется флаг `IsOverflow()`,
 * результат чтения становится нулевым, дальнейшие чтения не выполняются.
 *
 * Методы `GReso()` и `G6Bits()` используются разбором глобальных ключей,
 * остальные — последующими стадиями распаковки (TCode, локальные индексы,
 * Huffman-поток).
 */
class VHPack81InBitStream
{
  public:

    /** @brief Создаёт читатель в пустом состоянии (`ptr == nullptr`). */
    VHPack81InBitStream() = default;

    /**
     * @brief Привязывает читатель к массиву байт и сбрасывает позицию.
     * @param arrsrc Массив, из которого читается поток; должен жить
     *               дольше объекта-читателя.
     */
    void Setup(const std::vector<uint8_t> & arrsrc);

    /** @brief Отвязывает читатель от массива и сбрасывает состояние. */
    void Reset();

    /** @brief Признак выхода за границы потока при каком-либо чтении. */
    bool IsOverflow() const { return overflow; }

    /** @brief Количество фактически потреблённых бит. */
    size_t BitsCount() const { return bitpos; }

    /** @brief Полный размер привязанного потока в битах. */
    size_t BitsTotal() const { return sizebits; }

    /** @brief Количество потреблённых байт с округлением вверх. */
    size_t BytesCount() const;

    /**
     * @brief Округляет позицию вверх до границы байта.
     * @return `true` при успехе, `false` если выравнивание выходит за поток.
     */
    bool AlignByte();

    /** @brief Читает 1 бит. */
    uint8_t GBit();

    /** @brief Читает 2 бита (тип глобального ключа). */
    uint8_t G2Bits();

    /** @brief Читает 3 бита (разрядность multi-ключа: `maxreso - 1`). */
    uint8_t G3Bits();

    /** @brief Читает 4 бита (half). */
    uint8_t GHalf();

    /** @brief Читает 6 бит (длина ключа: `symlen - 1`). */
    uint8_t G6Bits();

    /** @brief Читает 7 бит. */
    uint8_t G7Bits();

    /** @brief Читает 8 бит (байт). */
    uint8_t GByte();

    /** @brief Читает 16 бит (word, MSB-first). */
    uint16_t GWord();

    /**
     * @brief Читает байт с заданной разрядностью.
     * @param reso Разрядность в битах, допустимо 1..8.
     * @return Значение из @p reso бит; `0` при недопустимой разрядности
     *         или при выходе за границы потока (см. `IsOverflow()`).
     */
    uint8_t GReso(uint8_t reso);

  private:

    /** @brief Указатель на начало привязанного массива. */
    const uint8_t * ptr = nullptr;

    /** @brief Размер привязанного потока в битах. */
    size_t sizebits = 0;

    /** @brief Текущая позиция чтения в битах. */
    size_t bitpos = 0;

    /** @brief Флаг выхода за границы потока. */
    bool overflow = false;

    /**
     * @brief Читает @p bitscount бит MSB-first в @p out.
     * @param bitscount Число бит, 1..16.
     * @param out Приёмник значения; при ошибке обнуляется.
     */
    void ReadBits(uint8_t bitscount, uint16_t & out);
};
