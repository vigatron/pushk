#pragma once

#include <cstdint>

class RepPoint {
  public:
    RepPoint(uint16_t offset, uint16_t keyindex) : offs(offset), keyidx(keyindex) {}

  // private:
    uint16_t offs;      // позиция ключа
    uint16_t keyidx;    // индекс ключа
};
