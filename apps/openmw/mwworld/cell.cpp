#include "cell.hpp"

#include "esmstore.hpp"

#include "../mwbase/environment.hpp"

#include <components/esm3/loadcell.hpp>
#include <components/esm4/loadaspc.hpp>
#include <components/esm4/loadcell.hpp>
#include <components/esm4/loadregn.hpp>
#include <components/esm4/loadwrld.hpp>
#include <components/misc/algorithm.hpp>

#include <stdexcept>
#include <string>

namespace MWWorld
{
    namespace
    {
        std::string getDescription(const ESM4::World& value)
        {
            if (!value.mEditorId.empty())
                return value.mEditorId;

            return ESM::RefId(value.mId).serializeText();
        }

        std::string getCellDescription(const ESM4::Cell& cell, const ESM4::World* world)
        {
            std::string result;

            if (!cell.mEditorId.empty())
                result = cell.mEditorId;
            else if (world != nullptr && cell.isExterior())
                result = getDescription(*world);
            else
                result = cell.mId.serializeText();

            if (cell.isExterior())
                result += " (" + std::to_string(cell.mX) + ", " + std::to_string(cell.mY) + ")";

            return result;
        }
    }

    Cell::Cell(const ESM4::Cell& cell)
        : ESM::CellVariant(cell)
        , mIsExterior(!(cell.mCellFlags & ESM4::CELL_Interior))
        , mIsQuasiExterior(cell.mCellFlags & ESM4::CELL_QuasiExt)
        , mHasWater(cell.mCellFlags & ESM4::CELL_HasWater)
        , mNoSleep(false) // No such notion in ESM4
        , mGridPos(cell.mX, cell.mY)
        , mDisplayname(cell.mFullName)
        , mNameID(cell.mEditorId)
        , mId(cell.mId)
        , mParent(cell.mParent)
        , mWaterHeight(cell.mWaterHeight)
        , mMood{
            .mAmbiantColor = cell.mLighting.ambient,
            .mDirectionalColor = cell.mLighting.directional,
            .mFogColor = cell.mLighting.fogColor,
            // TODO: use ESM4::Lighting fog parameters
            .mFogDensity = 1.f,
        }
    {
        const MWWorld::ESMStore& store = *MWBase::Environment::get().getESMStore();
        const ESM4::World* world = store.get<ESM4::World>().search(mParent);
        if (isExterior())
        {
            if (world == nullptr)
                throw std::runtime_error(
                    "Cell " + cell.mId.toDebugString() + " parent world " + mParent.toDebugString() + " is not found");
            mWaterHeight = world->mWaterLevel;
        }
        if (!cell.mAcousticSpace.isZeroOrUnset())
            mAcousticSpace = store.get<ESM4::AcousticSpace>().search(cell.mAcousticSpace);
        for (const ESM::FormId& regionId : cell.mRegions)
            if (store.get<ESM4::Region>().search(regionId) != nullptr)
                mRegions.push_back(regionId);
        mDescription = getCellDescription(cell, world);
    }

    Cell::Cell(const ESM::Cell& cell)
        : ESM::CellVariant(cell)
        , mIsExterior(!(cell.mData.mFlags & ESM::Cell::Interior))
        , mIsQuasiExterior(cell.mData.mFlags & ESM::Cell::QuasiEx)
        , mHasWater(cell.mData.mFlags & ESM::Cell::HasWater)
        , mNoSleep(cell.mData.mFlags & ESM::Cell::NoSleep)
        , mGridPos(cell.getGridX(), cell.getGridY())
        , mDisplayname(cell.mName)
        , mNameID(cell.mName)
        , mId(cell.mId)
        , mParent(ESM::Cell::sDefaultWorldspaceId)
        , mWaterHeight(cell.mWater)
        , mDescription(cell.getDescription())
        , mMood{
            .mAmbiantColor = cell.mAmbi.mAmbient,
            .mDirectionalColor = cell.mAmbi.mSunlight,
            .mFogColor = cell.mAmbi.mFog,
            .mFogDensity = cell.mAmbi.mFogDensity,
        }
    {
        if (!cell.mRegion.empty())
            mRegions.push_back(cell.mRegion);
        if (isExterior())
        {
            mWaterHeight = -1.f;
            mHasWater = true;
        }
        else
            mGridPos = {};
    }

    ESM::RefId Cell::getRegion(ESM::RegionDataType type) const
    {
        if (!isEsm4())
            return mRegions.empty() ? ESM::RefId() : mRegions.front();
        if (type == ESM::RegionDataType::None)
            return ESM::RefId();

        // Search for the active ESM4 region of the given type
        const Store<ESM4::Region>& store = MWBase::Environment::get().getESMStore()->get<ESM4::Region>();
        ESM::RefId result;
        int maxPriority = -1;
        for (const ESM::RefId& id : mRegions)
        {
            const ESM4::Region* region = store.search(id);
            if (region == nullptr)
                continue;
            const ESM4::Region::RegionData* data = region->getData(type);
            if (data == nullptr)
                continue;
            const int priority = (data->mFlag == ESM4::Region::RDAT_Override ? 256 : 0) + data->mPriority;
            if (priority > maxPriority)
            {
                result = id;
                maxPriority = priority;
            }
        }
        return result;
    }
}
