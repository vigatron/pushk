#pragma once

#include <cstdint>

/**
 * @brief Счетчик состояния паковки: номер текущего блока и число итераций.
 *
 * @details
 * Объект используется VHPCK81Mgr для отслеживания позиции паковщика
 * в потоковой обработке данных (по блокам и по итерациям внутри блока).
 * Не хранит данных блоков, только целочисленные счетчики.
 *
 * @note Поля не инициализируются конструктором: перед первым чтением
 *       вызывайте ResetBlockNumber() / ResetIterationCouter().
 */
class RuntimeStatus {

  public:

    /**
     * @brief Сбрасывает номер блока в 0.
     */
    void ResetBlockNumber() { blockn = 0; }

    /**
     * @brief Увеличивает номер блока на 1.
     */
    void IncBlockNumber() { blockn++; }

    /**
     * @brief Текущий номер блока.
     * @return номер блока, начиная с 0
     */
    int GetBlockNumber() const { return blockn; }

    /**
     * @brief Сбрасывает счетчик итераций в 0.
     */
    void ResetIterationCouter() { finiteration = 0; }

    /**
     * @brief Увеличивает счетчик итераций на 1.
     */
    void IncrementIteration() { finiteration++; }

    /**
     * @brief Текущий счетчик итераций внутри блока.
     * @return число пройденных итераций
     */
    int GetIterationCounter() const { return finiteration; }

  private:

    // Runtime : номер блока
    uint16_t blockn;

    // Счетчик проходов по блоку
    int finiteration;
};
