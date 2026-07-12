#ifndef OPENMW_MWESSIMPORT_CONVERTPLAYER_H
#define OPENMW_MWESSIMPORT_CONVERTPLAYER_H

#include "importplayer.hpp"

#include <components/esm3/controlsstate.hpp>
#include <components/esm3/player.hpp>

namespace MWESSImport
{

    void convertPCDT(const PCDT& pcdt, ESM::Player& out, std::vector<ESM::RefId>& outDialogueTopics,
        bool& firstPersonCam, bool& teleportingEnabled, bool& levitationEnabled, ESM::ControlsState& controls);

}

#endif
