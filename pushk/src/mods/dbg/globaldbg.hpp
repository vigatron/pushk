#pragma once

#include "dbg/pack81dbg.hpp"

extern DBG dbg;         // Терминал

extern DBG dbgsrc;		// активные участки, дамп
extern DBG dbgcut;		// вырезка исходного окна
extern DBG dbggkeys;	// набор g-ключей
extern DBG dbglkeys;	// набор ключей
extern DBG dbgrle;		// последовательности пустот
extern DBG dbgrso;		// сброс разрядности
extern DBG dbgrps;		// Списки последовательностей данных
extern DBG dbgtcode;	// Список T-Кодов
extern DBG dbghuff;		// Лог упаковки хаффманом

verr SetupLogger( const sInParams & iparams , std::string outpath );
