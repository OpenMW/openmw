#include <algorithm>

#include <MyGUI_ScrollBar.h>

#include <components/misc/rng.hpp>

#include "../mwbase/environment.hpp"
#include "../mwbase/luamanager.hpp"
#include "../mwbase/mechanicsmanager.hpp"
#include "../mwbase/windowmanager.hpp"
#include "../mwbase/world.hpp"

#include "../mwmechanics/actorutil.hpp"
#include "../mwmechanics/npcstats.hpp"

#include "../mwworld/class.hpp"
#include "../mwworld/esmstore.hpp"
#include "../mwworld/store.hpp"

#include "jailscreen.hpp"

namespace MWGui
{
    JailScreen::JailScreen()
        : WindowBase("openmw_jail_screen.layout")
        , mDays(1)
        , mDaysServed(0)
        , mBarProgress(0)
        , mFadeTimeRemaining(0)
    {
        getWidget(mProgressBar, "ProgressBar");

        mTimeAdvancer.eventProgressChanged += MyGUI::newDelegate(this, &JailScreen::onJailProgressChanged);

        center();
    }

    void JailScreen::goToJail(int days)
    {
        mDays = days;
        mDaysServed = 0;
        mBarProgress = 0;

        MWBase::Environment::get().getWindowManager()->fadeScreenOut(0.5);
        mFadeTimeRemaining = 0.5;

        setVisible(false);
        mProgressBar->setScrollRange(100 + 1);
        mProgressBar->setScrollPosition(0);
        mProgressBar->setTrackSize(0);
    }

    void JailScreen::onFrame(float dt)
    {
        if (mFadeTimeRemaining > 0)
        {
            updateFadeOut(dt);
            return;
        }

        mTimeAdvancer.onFrame(dt);

        // Serve a day per frame so that scripts see every day pass
        if (mDaysServed < mDays)
            serveDay();

        updateProgressBar();

        if (mDaysServed == mDays && !mTimeAdvancer.isRunning())
            onJailFinished();
    }

    void JailScreen::updateFadeOut(float dt)
    {
        mFadeTimeRemaining -= dt;

        if (mFadeTimeRemaining <= 0)
        {
            MWWorld::Ptr player = MWMechanics::getPlayer();
            MWBase::Environment::get().getWorld()->teleportToClosestMarker(
                player, ESM::RefId::stringRefId("prisonmarker"));
            MWBase::Environment::get().getWindowManager()->fadeScreenOut(
                0.f); // override fade-in caused by cell transition

            setVisible(true);
            mTimeAdvancer.run(100);
        }
    }

    void JailScreen::onJailProgressChanged(int cur, int total)
    {
        mBarProgress = static_cast<float>(cur) / total;
    }

    void JailScreen::updateProgressBar()
    {
        // At a day per frame, a long sentence can take longer than the bar (over 100 days at 60 FPS, fewer at lower
        // FPS). The bar then follows the days served instead of its timer.
        const float progress = std::min(mBarProgress, static_cast<float>(mDaysServed) / mDays);

        mProgressBar->setScrollPosition(0);
        mProgressBar->setTrackSize(
            static_cast<int>(progress * 100 / mProgressBar->getScrollRange() * mProgressBar->getLineSize()));
    }

    void JailScreen::serveDay()
    {
        MWWorld::Ptr player = MWMechanics::getPlayer();

        MWBase::Environment::get().getMechanicsManager()->rest(24, true);
        MWBase::Environment::get().getWorld()->advanceTime(24);

        // We should not worsen corprus when in prison
        player.getClass().getCreatureStats(player).getActiveSpells().skipWorsenings(24);

        ++mDaysServed;
    }

    void JailScreen::onJailFinished()
    {
        MWBase::Environment::get().getWindowManager()->removeGuiMode(MWGui::GM_Jail);
        MWBase::Environment::get().getWindowManager()->fadeScreenIn(0.5);

        MWWorld::Ptr player = MWMechanics::getPlayer();
        MWBase::Environment::get().getLuaManager()->jailTimeServed(player, mDays);
    }
}
