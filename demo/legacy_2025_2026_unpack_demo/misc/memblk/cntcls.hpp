#pragma once

#include <stdint.h>

class VCounterClass {
	public:

		VCounterClass() : uiCounter(0)	{ }
		~VCounterClass()				{ }
		void 		inc()				{ uiCounter++; }
		void 		dec()				{ uiCounter--; }
		uint32_t 	cnt() const			{ return uiCounter; }

	private:
		uint32_t uiCounter; };