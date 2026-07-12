#ifndef OPENMW_MWESSIMPORT_CONVERTINVENTORY_H
#define OPENMW_MWESSIMPORT_CONVERTINVENTORY_H

#include "importinventory.hpp"

#include <components/esm3/inventorystate.hpp>

namespace MWESSImport
{

    void convertInventory(const Inventory& inventory, ESM::InventoryState& state);

}

#endif
