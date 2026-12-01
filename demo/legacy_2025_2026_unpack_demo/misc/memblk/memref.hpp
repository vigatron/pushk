#pragma once

#include "cntcls.hpp"
#include "vhmemblk.hpp"

extern void EXCP_MBLK(uint8_t code);

class VHBlockRef {

  public:


	VHBlockRef() : pMemBlock(nullptr) { }


	VHBlockRef( const uint32_t uisize ) { 
		pMemBlock = (uisize > 0) ? ( ( VHMemBlock * ) malloc( uisize )) : nullptr;
		pMemBlock->inc(); }


	VHBlockRef( const VHBlockRef & blk ) : pMemBlock(nullptr) { *this = blk; }


	~VHBlockRef() { clear(); }


	void operator=( const VHBlockRef & blk ) {
		if( pMemBlock == blk.pMemBlock) return;
		clear();
		if( blk.pMemBlock == nullptr) { return; }
		pMemBlock = blk.pMemBlock;
		pMemBlock->inc(); }


	void clear() {
		if( pMemBlock != nullptr) {
			pMemBlock->dec();
			if( ! pMemBlock->cnt() ) delete pMemBlock;
			pMemBlock = nullptr; } }


	bool empty() const { 
		if( pMemBlock == nullptr ) return true;
		return pMemBlock->empty(); }

	bool 		valid() const 						{ return ! empty(); }
	uint32_t	size() const 						{ return empty() ? 0 : pMemBlock->sz(); }
	uint8_t		operator[]	( uint32_t pos ) const 	{ asrt( valid(), 1); return *(pMemBlock->ptr() + pos); }
	
	// not allowed, clone() first
	// uint8_t &	operator[]	( uint32_t pos ) 		{ asrt( valid(), 2); return *(pMemBlock->ptr() + pos); }

	// /** Get pointer to the data */
	// const void*	GetData() const { }

	// /** Byte write */
	// void SetDataAt( const uint8_t ucByte, const uint32_t uiPos ) { }

	// /** Array write */
	// bool WriteArea( 
	// 	const void *pSrc,
	// 	const uint32_t uiOffset,
	// 	const uint32_t uiCount,
	// 	uint32_t * puiResult = NULL ) { }

	// /** Create new object and assign reference to this object */
	// void Clone() { }

 private:

	void asrt( bool v, uint8_t code) const { if(!v) EXCP_MBLK(code); }


	// Constructor will use VBlock::AssignData()
	// VHBlockRef( const void *ptr, const uint32_t count ) { }

	// Constructor will use VBlock::Extract()
	// VHBlockRef( const VHBlockRef & m_block, const uint32_t from, const uint32_t to ) { }

	// Release current reference ( if present ) create new object and write new data to it
	// bool AssignData( const void *ptr, const uint32_t size ) { }

	// Return reference to newly created object.
	// VHBlockRef Extract( const uint32_t from, const uint32_t to ) const { }


	/** Roll up */
	// void ShiftAndInsertAtEnd( uint8_t ucByte ) { }

	// void operator +=	( const VHBlockRef& m_block ) { }
	// bool operator==		( const VHBlockRef & mBlockToCompare ) const { }
	// bool operator!=		( const VHBlockRef & mBlockToCompare ) const { }

 protected:

	VHMemBlock * pMemBlock;
};