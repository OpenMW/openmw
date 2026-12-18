#ifndef MWGUI_JAILSCREEN_H
#define MWGUI_JAILSCREEN_H

#include "timeadvancer.hpp"
#include "windowbase.hpp"

namespace MWGui
{
    class JailScreen : public WindowBase
    {
    public:
        JailScreen();
        void goToJail(int days);

        void onFrame(float dt) override;

        bool exit() override { return false; }

        std::string_view getWindowIdForLua() const override { return "JailScreen"; }

    private:
        int mDays;
        int mDaysServed;

        float mBarProgress;
        float mFadeTimeRemaining;

        MyGUI::ScrollBar* mProgressBar;

        void updateFadeOut(float dt);
        void onJailProgressChanged(int cur, int total);
        void updateProgressBar();
        void serveDay();
        void onJailFinished();

        TimeAdvancer mTimeAdvancer;
    };
}

#endif
