#include "door4.hpp"

#include <MyGUI_TextIterator.h>

#include "../mwbase/environment.hpp"
#include "../mwbase/windowmanager.hpp"
#include "../mwbase/world.hpp"

#include "../mwgui/tooltips.hpp"

#include "../mwworld/ptr.hpp"
#include "../mwworld/worldmodel.hpp"

namespace MWClass
{
    ESM4Door::ESM4Door()
        : MWWorld::RegisteredClass<ESM4Door, ESM4Base<ESM4::Door>>(ESM4::Door::sRecordId)
    {
    }

    bool ESM4Door::isDoor() const
    {
        return true;
    }

    std::string_view ESM4Door::getName(const MWWorld::ConstPtr& ptr) const
    {
        return ptr.get<ESM4::Door>()->mBase->mFullName;
    }

    bool ESM4Door::hasToolTip(const MWWorld::ConstPtr& ptr) const
    {
        return !getName(ptr).empty();
    }

    MWGui::ToolTipInfo ESM4Door::getToolTipInfo(const MWWorld::ConstPtr& ptr, int count) const
    {
        const MWWorld::LiveCellRef<ESM4::Door>* ref = ptr.get<ESM4::Door>();

        MWGui::ToolTipInfo info;
        std::string_view name = getName(ptr);
        info.caption = MyGUI::TextIterator::toTagsString(MyGUI::UString(name));

        std::string text;

        if (ptr.getCellRef().getTeleport())
        {
            std::string destination = getDestination(*ref);
            if (!destination.empty())
            {
                text += "\n#{sTo}";
                text += "\n" + destination;
            }
        }
        // FIXME: Lock level is a uint8_t enum in ESM4 games.
        // FIXME: Lock state seems to be shared between both sides of a door in Skyrim, but not Oblivion?

        if (MWBase::Environment::get().getWindowManager()->getFullHelp())
        {
            info.extra += MWGui::ToolTips::getCellRefString(ptr.getCellRef());
        }
        info.text = std::move(text);

        return info;
    }

    std::string ESM4Door::getDestination(const MWWorld::LiveCellRef<ESM4::Door>& door)
    {
        const MWWorld::CellStore* cell = MWBase::Environment::get().getWorldModel()->findCell(door.mRef.getDestCell());
        if (cell == nullptr)
            return {};
        std::string_view dest = MWBase::Environment::get().getWorld()->getCellName(cell);
        return "#{sCell=" + std::string{ dest } + "}";
    }
}
