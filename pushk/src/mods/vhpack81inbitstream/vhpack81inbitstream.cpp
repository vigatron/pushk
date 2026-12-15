#include "vhpack81inbitstream.hpp"

/**
 * @brief Привязывает читатель к массиву байт и сбрасывает позицию.
 * @param arrsrc Массив, из которого читается поток.
 */
void VHPack81InBitStream::Setup(const std::vector<uint8_t> & arrsrc)
{
    ptr = arrsrc.empty() ? nullptr : arrsrc.data();
    sizebits = arrsrc.size() * 8;
    bitpos = 0;
    overflow = false;
}

/** @brief Отвязывает читатель от массива и сбрасывает состояние. */
void VHPack81InBitStream::Reset()
{
    ptr = nullptr;
    sizebits = 0;
    bitpos = 0;
    overflow = false;
}

/** @brief Количество потреблённых байт с округлением вверх. */
size_t VHPack81InBitStream::BytesCount() const
{
    return (bitpos >> 3) + (((bitpos & 7) != 0) ? 1 : 0);
}

/**
 * @brief Округляет позицию вверх до границы байта.
 * @return `true` при успехе, `false` если выравнивание выходит за поток.
 */
bool VHPack81InBitStream::AlignByte()
{
    if (overflow)
        return false;

    if ((bitpos & 7) == 0)
        return true;

    const size_t aligned = ((bitpos >> 3) + 1) * 8;
    if (aligned > sizebits)
    {
        overflow = true;
        return false;
    }

    bitpos = aligned;
    return true;
}

/**
 * @brief Читает набор бит MSB-first в приёмник.
 * @param bitscount Число бит, 1..16.
 * @param out Приёмник значения; при ошибке обнуляется.
 */
void VHPack81InBitStream::ReadBits(uint8_t bitscount, uint16_t & out)
{
    out = 0;

    if (bitscount == 0 || bitscount > 16)
    {
        overflow = true;
        return;
    }

    if ((ptr == nullptr) || overflow || (bitpos + bitscount > sizebits))
    {
        overflow = true;
        return;
    }

    for (uint8_t n = 0; n < bitscount; n++)
    {
        const size_t byteidx = bitpos >> 3;
        const uint8_t bitidx = (uint8_t)(7 - (bitpos & 7));
        const uint16_t bitval = (uint16_t)((ptr[byteidx] >> bitidx) & 1);

        out = (uint16_t)((out << 1) | bitval);
        bitpos++;
    }
}

/** @brief Читает 1 бит. */
uint8_t VHPack81InBitStream::GBit()
{
    uint16_t value = 0;
    ReadBits(1, value);
    return (uint8_t)value;
}

/** @brief Читает 2 бита. */
uint8_t VHPack81InBitStream::G2Bits()
{
    uint16_t value = 0;
    ReadBits(2, value);
    return (uint8_t)value;
}

/** @brief Читает 3 бита. */
uint8_t VHPack81InBitStream::G3Bits()
{
    uint16_t value = 0;
    ReadBits(3, value);
    return (uint8_t)value;
}

/** @brief Читает 4 бита. */
uint8_t VHPack81InBitStream::GHalf()
{
    uint16_t value = 0;
    ReadBits(4, value);
    return (uint8_t)value;
}

/** @brief Читает 6 бит. */
uint8_t VHPack81InBitStream::G6Bits()
{
    uint16_t value = 0;
    ReadBits(6, value);
    return (uint8_t)value;
}

/** @brief Читает 7 бит. */
uint8_t VHPack81InBitStream::G7Bits()
{
    uint16_t value = 0;
    ReadBits(7, value);
    return (uint8_t)value;
}

/** @brief Читает 8 бит. */
uint8_t VHPack81InBitStream::GByte()
{
    uint16_t value = 0;
    ReadBits(8, value);
    return (uint8_t)value;
}

/** @brief Читает 16 бит MSB-first. */
uint16_t VHPack81InBitStream::GWord()
{
    uint16_t high = 0;
    uint16_t low = 0;

    ReadBits(8, high);
    ReadBits(8, low);

    return (uint16_t)((high << 8) | low);
}

/**
 * @brief Читает байт с заданной разрядностью.
 * @param reso Разрядность в битах, допустимо 1..8.
 * @return Значение из @p reso бит; `0` при ошибке чтения.
 */
uint8_t VHPack81InBitStream::GReso(uint8_t reso)
{
    if (reso == 0 || reso > 8)
    {
        overflow = true;
        return 0;
    }

    uint16_t value = 0;
    ReadBits(reso, value);
    return (uint8_t)value;
}
