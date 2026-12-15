#include "pck81mgr.hpp"

// ============================================================================
// Стадия 3 : Паковка блоков глобальными ключами (Huffman)
// ============================================================================

/**
 * @brief Стадия 3: паковка блоков части глобальными ключами.
 *
 * @details
 * Если контейнер активен - вызывает ContainerGroupByCountRepsSyms(); при
 * текущей заглушке это приводит к ошибке 102 (группировка не реализована).
 * Проходит по блокам bsize: собирает локальный RepCounter из глобальных репов,
 * при контейнере пересчитывает статистику одиночных символов
 * (ContainerRecalcSymsCount) и вызывает Pack81Huff::PackHuffm() для блока.
 *
 * @param pck     структура паковки части
 * @param iparams входные параметры (bsize и др.)
 * @param bitptr  выходной битовый поток
 * @return vok при успехе; 102 - контейнер включен (группировка не реализована);
 *         101 - ошибка ContainerRecalcSymsCount (сейчас недостижима);
 *         eErrKeys - индекс за границами reps_glb/keys_glb;
 *         eErrHuff - ошибка Huffman
 */
verr VHPCK81Mgr::PackLocalUsingGKeys(
    sPck *pck,
    const std::string & logfolder,
    sInParams &iparams,
    VHBitPtr &bitptr) {

    gRntStatus.ResetBlockNumber();

    pck->rnt_offs = 0;
    pck->rbits = 0;    // Result length ( for stat ? )
    int repidx = 0;    // Processing global Reps DB

    // Container used ?
    if (container.inuse()) {
        if (vok != ContainerGroupByCountRepsSyms()) {
            return verrmsg(102, "PackLowParts cancelled on UniteSingle");
        }
    }

    // All small chunks (parts)
    while (pck->rnt_offs < pck->orig_size) {

        // Prepare source data block
        int bleft = pck->orig_size - pck->rnt_offs;
        pck->rnt_src = pck->orig_src + pck->rnt_offs;
        pck->rnt_size = (iparams.bsize > bleft) ? bleft : iparams.bsize;

        dbghuff.sep();
        dbghuff.i2txt("Processing Part #%2d Block #%2d ", pck->rnt_part, gRntStatus.GetBlockNumber());
        dbghuff.i2txt("  @%6d:%d\n", pck->rnt_offs, pck->rnt_size);

        // If container mode:
        //   calculate syms count for stat/rate funcs
        if (container.inuse()) {
            if (vok != ContainerRecalcSymsCount(pck, repidx))
                return verrmsg(101, "PackLowParts cancelled");
        }

        // ----------------------------------------------------------
        // Collecting local reps of current block for predefined size
        // ----------------------------------------------------------

        RepCounter arrrepslocal;
        int offs_blk_end = pck->rnt_offs + pck->rnt_size;

        while (pck->rnt_offs < offs_blk_end) {

            // Guard: rep index in range
            if (repidx < 0 || repidx >= (int)reps_glb.size())
                return verrmsg(eErrKeys, "reps_glb index out of range: " + std::to_string(repidx));

            const RepPoint &rep = reps_glb[repidx++];
            arrrepslocal.insert(rep);

            // Guard: key index in range
            if (rep.keyidx < 0 || rep.keyidx >= keys_glb.size())
                return verrmsg(eErrKeys, "keyidx out of range: " + std::to_string(rep.keyidx));

            const sKey &k = keys_glb[rep.keyidx];
            bool single = k.symlen == 1;
            int slen = (single && container.inuse()) ? container.getcntval() : k.symlen;

            pck->rnt_offs += slen;
        }

        //
        verr errcode = pck81.PackHuffm(
            &iparams,
            pck,
            bitptr,
            keys_glb,
            arrrepslocal,
            logfolder,
            gRntStatus.GetBlockNumber());

        if (vok != errcode) {
            return verrmsg(eErrHuff, "Huffman packing error");
        }

        gRntStatus.IncBlockNumber();
    }

    return vok;
}
