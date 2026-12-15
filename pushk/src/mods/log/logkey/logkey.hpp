#pragma once

#include "keys/pack81skey.hpp"
#include "keys/pack81keysdb.hpp"

void LOGKey(uint8_t *ptr, uint8_t lvocab);
void LOGKey(const sKey *pkey);
void LOGKey(uint16_t grps, const sKey &k, int idx, float rate);
void LOGKeyRate(sRate *r);
void MULTILOGKey(const sKey &key);
