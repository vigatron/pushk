#include "pack81rangeslist.hpp"


// TODO: Range check before cut
// TODO: Range end check 65525,1

// -------------------------------------------------------------
//
// -------------------------------------------------------------
VHRangesList::VHRangesList () { }

// -------------------------------------------------------------
//
// -------------------------------------------------------------
VHRangesList::~VHRangesList() { }

// -------------------------------------------------------------
//
// -------------------------------------------------------------
void VHRangesList::setinitial(uint16_t wdth) {
    arr.clear();
    arr.reserve(wdth/2);
    insert(0, wdth);
}

// -------------------------------------------------------------
//
// -------------------------------------------------------------
const VHRange & VHRangesList::operator[] (int idx) const {
    return arr[idx];
}

// -------------------------------------------------------------
//
// -------------------------------------------------------------
bool VHRangesList::insert(uint16_t f, uint16_t l) {
    VHRange newrange(f, l);
    arr.push_back(newrange);
    return true;
}

// -------------------------------------------------------------
//
// -------------------------------------------------------------
void VHRangesList::clear() {
    arr.clear();
}

// -------------------------------------------------------------
//
// -------------------------------------------------------------
std::size_t VHRangesList::size() const {
    return arr.size();
}

// -------------------------------------------------------------
//
// -------------------------------------------------------------
bool VHRangesList::empty() const {
    return !arr.size();
}

// -------------------------------------------------------------
//
// -------------------------------------------------------------
bool VHRangesList::CutArea(uint16_t offs, uint16_t wdth, int idx) {

    // dbg::itxt(" [key @ %d ", (*reps)[i]->offs);
    // dbg::itxt(" @ chunk # %d ]", chunkidx);
    // DBGCut(offs, wdth);

    if(idx >= arr.size())
        return false;

    if(offs < arr[idx].pos())
        return false;

    if( (offs+wdth) > arr[idx].end())
        return false;

    // Left side?
    if(offs == arr[idx].pos()) {
        cutLeft(offs, wdth, idx);
        return true; }

    // Right side?
    if(offs == (arr[idx].end() - wdth)) {
        cutRight(offs, wdth, idx);
        return true; }

    // Middle, result in two chunks
    cutMid(offs, wdth, idx);

    return true;
}

// -------------------------------------------------------------
//
// -------------------------------------------------------------
int VHRangesList::FindByOffset(uint16_t offs) const {
    for(int i=0; i < arr.size();i++) {
        if((offs >= arr[i].pos()) && (offs < arr[i].end()))
            return i;
    }
    return -1;
}

// -------------------------------------------------------------
//
// -------------------------------------------------------------
int VHRangesList::FindByRange(uint16_t offs, uint8_t ll) const {

    int r = -1;

    for( int i = 0; i < arr.size(); i++ ) {

        if( offs < arr[i].pos()) {
            if( arr[i].w() >= ll )
                return i; }

        if( arr[i].cover(offs) ) {
            if( (offs + ll) <= arr[i].end() )
                return i; }
    }

    return r; }

// -------------------------------------------------------------
// 0 1 2 3 4 5 6 7  : Original
// - - - - 4 5 6 7  : Cut from left
//         ^
// -------------------------------------------------------------
void VHRangesList::cutLeft(uint16_t offs, uint16_t wdth, int idx) {

    // Full length match
    if(arr[idx].w() == wdth) {
        arr.erase(arr.begin() + idx);
    } else {
        arr[idx].move(wdth);
        arr[idx].shrink(wdth);
    }

}

// -------------------------------------------------------------
// 0 1 2 3 4 5 6 7  : Original
// 0 1 2 3 - - - -  : Cut from right
// ^
// -------------------------------------------------------------
void VHRangesList::cutRight(uint16_t offs, uint16_t wdth, int idx) {
    arr[idx].shrink(wdth);
}

// -------------------------------------------------------------
// 0 1 2 3 4 5 6 7  : Original
// 0 1 - - - - 6 7  : Cut in middle
// ^           ^
// -------------------------------------------------------------
void VHRangesList::cutMid(uint16_t offs, uint16_t wdth, int idx) {
    uint16_t oe = arr[idx].end();
    arr[idx].setw(offs - arr[idx].pos());
    VHRange newrange(offs + wdth, oe - (offs + wdth));
    arr.insert(arr.begin() + idx + 1, newrange);
}

// -------------------------------------------------------------
//
// -------------------------------------------------------------
// void VHRangesList::RemoveEmpty() {

//     bool flagloop = true;

//     DBGCutMsg("\nRemoving empty chunks.");

//     while(flagloop) {
//         int idx = FindEmpty();
//         if(idx == -1) { flagloop = false; }
//         else {
//             // dbgcut.itxt(" Empty @ %d", idx);
//             if(idx == cnt-1) { cnt--; } // last element ?
//             else {
//                 for(int i=idx+1; i < cnt; i++) { chks[i-1].set(chks[i]); }
//                 cnt--; } } }
// }

// -------------------------------------------------------------
//
// -------------------------------------------------------------
// void VHRangesList::SortChunks() {
//     bool sorta = true;
//     DBGCutMsg("\nReordering chunks ");
//     while(sorta) {
//         sorta = false;
//         for(int i=0;i<cnt-1;i++) {
//             bool swp = chks[i].pos() > chks[i+1].pos();
//             if(swp) {
//                 sorta = true;
//                 uint16_t opos = chks[i].pos(), olen = chks[i].w();
//                 chks[i]  .set( chks[i+1].pos(), chks[i+1].w() );
//                 chks[i+1].set( opos, olen);
//             }
//         }
//     }
//     DBGChunksDump(*this);
// }



// -------------------------------------------------------------
//
// -------------------------------------------------------------
// int VHRangesList::FindEmpty() const {
//     for(int i=0; i<cnt; i++) { if( ! chks[i].w()) return i; }
//     return -1; }

// bool CurArray(RepCounter * reps) {
//     dbg.txtnl(" CutFixedLength() :");
//     for(int i=0; i < reps->size() ; i++) { 
//         uint16_t    cutat = (*reps)[i]->offs;
//         uint16_t    wdth  = (*reps)[i]->keyidx; // But used as wdth ;)
//         int         chunkidx    = FindChunkIdxForOffs(cutat);
//         if(-1 == chunkidx) { dbg.txt("\nCurArray ERROR !\n"); return false; }
//         if(!cut(cutat, wdth, chunkidx)) return false;  }
//     dbg.txtnl(" CutFixedLength() Completed");
//     RemoveEmpty();
//     return true; }

// Chunk *     ChunksList::GetFirst    ()      { fidx = 0; return & chks[fidx]; }
// Chunk *     ChunksList::GetNext     ()      { return ++fidx >= cnt ? nullptr : &chks[fidx]; }

// -------------------------------------------------------------
//
// -------------------------------------------------------------
// bool VHRangesList::CutKey(uint8_t lvocab, RepCounter * reps ) {

//     DBGCutMsg("\nActive chunks list before cutkey :");
//     DBGChunksDump(*this);
//     DBGCutMsg("\nCutKey according to reps :");

//     for(int i=0; i < reps->size() ; i++) {
//         uint16_t    cutat       = (*reps)[i].offs;
//         int         chunkidx    = FindChunkIdxForOffs(cutat);

//         if(-1 == chunkidx) {
//             DBGCutMsg("\nCuts ERROR !\n");
//             return false;
//         }

//         if(!Cut(cutat, lvocab, chunkidx)) return false;
//     }

//     RemoveEmpty();
//     SortChunks();
//     return true;
// }
