#pragma once

#include <stdint.h>

#define MAX_KEY_DEPTH 64

// ----------------------------------
// #define MAX_KEY_DEPTH        1
// #define MAX_KEY_DEPTH        2
// #define MAX_KEY_DEPTH        3
// #define MAX_KEY_DEPTH        4
// #define MAX_KEY_DEPTH        5
// #define MAX_KEY_DEPTH        6
// #define MAX_KEY_DEPTH        8
// #define MAX_KEY_DEPTH       16
// #define MAX_KEY_DEPTH       32
// #define MAX_KEY_DEPTH       64

// тип ключа
// 	0 - Single byte
// 	1 - Mono key
//	2 - Multi key
//	3 - Upstairs

enum enKeyType { 
	eKeyTypeSingle = 0,
	eKeyTypeMono,
	eKeyTypeMulti,
	eKeyTypeUp };

struct sKey {
	uint8_t			keybin[MAX_KEY_DEPTH];	// Состав ключа
	uint16_t		symcnt;					// Общее количество
	uint16_t		offset;					// Позиция ключа
	uint8_t			symlen;					// Длинна в байтах
	uint8_t			sortidx;                // ?
	uint8_t			maxreso;				// Максимальное значение разрядности
	uint8_t			keytype;				// тип ключа
	uint8_t 		upsfrom;				// Upstairs start byte
	uint8_t			upsstep;				// Upstairs step
	float			tmprate;
};
