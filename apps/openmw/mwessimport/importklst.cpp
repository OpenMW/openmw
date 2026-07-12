#include "importklst.hpp"

#include <components/esm3/esmreader.hpp>

namespace MWESSImport
{

    void KLST::load(ESM::ESMReader& esm)
    {
        while (esm.isNextSub("KNAM"))
        {
            ESM::RefId refId = esm.getRefId();
            int32_t count;
            esm.getHNT(count, "CNAM");
            mKillCounter[refId] = count;
        }

        mWerewolfKills = 0;
        esm.getHNOT(mWerewolfKills, "INTV");
        esm.getHNOT(mWerewolfKills, "VTNI"); // Not standard spec, but covers an MWSE bug
    }

}
