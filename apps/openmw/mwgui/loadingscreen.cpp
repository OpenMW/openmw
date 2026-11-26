#include "loadingscreen.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <format>
#include <limits>
#include <string_view>

#include <osgViewer/Viewer>

#include <osg/Texture2D>

#include <MyGUI_Gui.h>
#include <MyGUI_ScrollBar.h>
#include <MyGUI_TextBox.h>
#include <MyGUI_TextIterator.h>
#include <MyGUI_UString.h>

#include <components/debug/debuglog.hpp>
#include <components/misc/pathhelpers.hpp>
#include <components/misc/rng.hpp>
#include <components/misc/strings/algorithm.hpp>
#include <components/myguiplatform/myguirendermanager.hpp>
#include <components/myguiplatform/myguitexture.hpp>
#include <components/resource/resourcesystem.hpp>
#include <components/settings/values.hpp>
#include <components/vfs/manager.hpp>
#include <components/vfs/recursivedirectoryiterator.hpp>

#include "../mwbase/environment.hpp"
#include "../mwbase/inputmanager.hpp"
#include "../mwbase/statemanager.hpp"
#include "../mwbase/windowmanager.hpp"

#include "backgroundimage.hpp"

namespace MWGui
{

    LoadingScreen::LoadingScreen(Resource::ResourceSystem* resourceSystem, osgViewer::Viewer* viewer)
        : WindowBase("openmw_loading_screen.layout")
        , mResourceSystem(resourceSystem)
        , mViewer(viewer)
        , mTargetFrameRate(120.0)
        , mLastWallpaperChangeTime(0.0)
        , mLastRenderTime(0.0)
        , mLoadingOnTime(0.0)
        , mImportantLabel(false)
        , mNestedLoadingCount(0)
        , mProgress(0)
        , mShowWallpaper(true)
    {
        getWidget(mLoadingText, "LoadingText");
        getWidget(mProgressBar, "ProgressBar");
        getWidget(mLoadingBox, "LoadingBox");
        getWidget(mSceneImage, "Scene");
        getWidget(mSplashImage, "Splash");

        mProgressBar->setScrollViewPage(1);
        // The track size is set by hand; a range below 2 would hide the track
        mProgressBar->setScrollRange(2);

        findSplashScreens();
        addFrameCopyCallbacks();

        findTextBoxParts(mMainWidget);
        // LoadingText shows everything but the counter unless the layout chooses its parts
        if (!mLoadingText->isUserString("LoadingParts"))
            mTextBoxParts.push_back({ mLoadingText, { TextPart::Stage, TextPart::Label, TextPart::Item } });
    }

    LoadingScreen::~LoadingScreen() {}

    void LoadingScreen::findSplashScreens()
    {
        auto isSupportedExtension = [](const std::string_view& ext) {
            static const std::array<std::string, 7> supportedExtensions{ { "tga", "dds", "ktx", "png", "bmp", "jpeg",
                "jpg" } };
            return !ext.empty()
                && std::find(supportedExtensions.begin(), supportedExtensions.end(), ext) != supportedExtensions.end();
        };

        constexpr VFS::Path::NormalizedView splash("splash/");
        for (const auto& name : mResourceSystem->getVFS()->getRecursiveDirectoryIterator(splash))
        {
            if (isSupportedExtension(Misc::getFileExtension(name)))
                mSplashScreens.push_back(name);
        }
        if (mSplashScreens.empty())
            Log(Debug::Warning) << "Warning: no splash screens found!";
    }

    void LoadingScreen::findTextBoxParts(MyGUI::Widget* widget)
    {
        MyGUI::EnumeratorWidgetPtr widgets = widget->getEnumerator();
        while (widgets.next())
        {
            MyGUI::Widget* current = widgets.current();
            findTextBoxParts(current);

            MyGUI::TextBox* textBox = current->castType<MyGUI::TextBox>(false);
            if (textBox == nullptr || !textBox->isUserString("LoadingParts"))
                continue;

            std::vector<std::string_view> names;
            Misc::StringUtils::split(textBox->getUserString("LoadingParts"), names);

            TextBoxParts& textBoxParts = mTextBoxParts.emplace_back(TextBoxParts{ textBox, {} });
            for (std::string_view name : names)
            {
                if (name == "Stage")
                    textBoxParts.mParts.push_back(TextPart::Stage);
                else if (name == "Label")
                    textBoxParts.mParts.push_back(TextPart::Label);
                else if (name == "Counter")
                    textBoxParts.mParts.push_back(TextPart::Counter);
                else if (name == "Item")
                    textBoxParts.mParts.push_back(TextPart::Item);
                else if (!name.empty())
                    Log(Debug::Warning) << "Unknown part '" << name << "' of the loading text";
            }
        }
    }

    void LoadingScreen::setLabel(const std::string& label, bool important)
    {
        mImportantLabel = important;
        mLabel = label;
        mItemName.clear();
        mItemCount = 0;

        mRangeBegin = mStageBegin;
        mRangeEnd = mStageEnd;

        updateText();
    }

    std::string LoadingScreen::getText(const std::vector<TextPart>& parts) const
    {
        std::string text;
        const auto append = [&](std::string_view partText) {
            if (partText.empty())
                return;
            if (!text.empty())
                text += ' ';
            text += partText;
        };

        for (TextPart part : parts)
        {
            switch (part)
            {
                case TextPart::Stage:
                    if (mStartedStages > 0)
                        append(mStages[mStartedStages - 1].mLabel);
                    break;
                case TextPart::Label:
                    append(mLabel);
                    break;
                case TextPart::Counter:
                    if (mItemCount > 0)
                        append(std::format("{}/{}", mItemIndex + 1, mItemCount));
                    break;
                case TextPart::Item:
                    append(MyGUI::TextIterator::toTagsString(mItemName).asUTF8());
                    break;
            }
        }
        return text;
    }

    void LoadingScreen::updateText()
    {
        for (const TextBoxParts& textBoxParts : mTextBoxParts)
            textBoxParts.mTextBox->setCaptionWithReplacing(getText(textBoxParts.mParts));

        int padding = mLoadingBox->getWidth() - mLoadingText->getWidth();
        MyGUI::IntSize size(mLoadingText->getTextSize().width + padding, mLoadingBox->getHeight());
        size.width = std::max(300, size.width);
        mLoadingBox->setSize(size);

        if (MWBase::Environment::get().getWindowManager()->getMessagesCount() > 0)
            mLoadingBox->setPosition(mMainWidget->getWidth() / 2 - mLoadingBox->getWidth() / 2,
                mMainWidget->getHeight() / 2 - mLoadingBox->getHeight() / 2);
        else
            mLoadingBox->setPosition(mMainWidget->getWidth() / 2 - mLoadingBox->getWidth() / 2,
                mMainWidget->getHeight() - mLoadingBox->getHeight() - 8);
    }

    void LoadingScreen::setVisible(bool visible)
    {
        WindowBase::setVisible(visible);
        mSplashImage->setVisible(visible);
        mSceneImage->setVisible(visible);
    }

    double LoadingScreen::getTargetFrameRate() const
    {
        double frameRateLimit = MWBase::Environment::get().getFrameRateLimit();
        if (frameRateLimit > 0)
            return std::min(frameRateLimit, mTargetFrameRate);
        else
            return mTargetFrameRate;
    }

    // The draw thread may still be drawing an older frame when a copy is requested, so the request is a frame number
    class CopyFramebufferToTextureCallback : public osg::Camera::DrawCallback
    {
    public:
        CopyFramebufferToTextureCallback(osg::Texture2D* texture)
            : mTexture(texture)
        {
        }

        void operator()(osg::RenderInfo& renderInfo) const override
        {
            if (renderInfo.getState()->getFrameStamp()->getFrameNumber() != mFrame)
                return;

            const osg::Viewport* viewPort = renderInfo.getCurrentCamera()->getViewport();
            int w = static_cast<int>(viewPort->width());
            int h = static_cast<int>(viewPort->height());
            mTexture->copyTexImage2D(*renderInfo.getState(), 0, 0, w, h);
        }

        void request(unsigned int frame) { mFrame = frame; }

    private:
        std::atomic<unsigned int> mFrame = std::numeric_limits<unsigned int>::max();
        osg::ref_ptr<osg::Texture2D> mTexture;
    };

    void LoadingScreen::addFrameCopyCallbacks()
    {
        osg::ref_ptr<osg::Texture2D> texture = new osg::Texture2D;
        texture->setWrap(osg::Texture::WRAP_S, osg::Texture::CLAMP_TO_EDGE);
        texture->setWrap(osg::Texture::WRAP_T, osg::Texture::CLAMP_TO_EDGE);
        texture->setInternalFormat(GL_RGB);
        texture->setResizeNonPowerOfTwoHint(false);
        mGuiTexture = std::make_unique<MyGUIPlatform::OSGTexture>(texture);

        osg::Camera* guiCamera = MyGUIPlatform::RenderManager::getInstance().getCamera();
        mCopyBeforeGui = new CopyFramebufferToTextureCallback(texture);
        guiCamera->addPreDrawCallback(mCopyBeforeGui);
        mCopyAfterGui = new CopyFramebufferToTextureCallback(texture);
        guiCamera->addPostDrawCallback(mCopyAfterGui);
    }

    class DontComputeBoundCallback : public osg::Node::ComputeBoundingSphereCallback
    {
    public:
        osg::BoundingSphere computeBound(const osg::Node&) const override { return osg::BoundingSphere(); }
    };

    void LoadingScreen::loadingOn()
    {
        // Early-out if already on
        if (mNestedLoadingCount++ > 0 && mMainWidget->getVisible())
            return;

        mLoadingOnTime = mTimer.time_m();

        // Assign dummy bounding sphere callback to avoid the bounding sphere of the entire scene being recomputed after
        // each frame of loading We are already using node masks to avoid the scene from being updated/rendered, but
        // node masks don't work for computeBound()
        mViewer->getSceneData()->setComputeBoundingSphereCallback(new DontComputeBoundCallback);

        if (const osgUtil::IncrementalCompileOperation* ico = mViewer->getIncrementalCompileOperation())
        {
            mOldIcoMin = ico->getMinimumTimeAvailableForGLCompileAndDeletePerFrame();
            mOldIcoMax = ico->getMaximumNumOfObjectsToCompilePerFrame();
        }

        setVisible(true);

        mShowWallpaper = MWBase::Environment::get().getStateManager()->getState() == MWBase::StateManager::State_NoGame;

        if (mShowWallpaper)
        {
            changeWallpaper();
        }

        MWBase::Environment::get().getWindowManager()->pushGuiMode(mShowWallpaper ? GM_LoadingWallpaper : GM_Loading);
    }

    void LoadingScreen::loadingOff()
    {
        if (--mNestedLoadingCount > 0)
            return;

        if (mLastRenderTime < mLoadingOnTime)
        {
            // the loading was so fast that we didn't show loading screen at all
            // we may still want to show the label if the caller requested it
            if (mImportantLabel)
            {
                MWBase::Environment::get().getWindowManager()->messageBox(mLoadingText->getCaption());
                mImportantLabel = false;
            }
        }
        else
            mImportantLabel = false; // label was already shown on loading screen

        mViewer->getSceneData()->setComputeBoundingSphereCallback(nullptr);
        mViewer->getSceneData()->dirtyBound();

        setVisible(false);

        if (osgUtil::IncrementalCompileOperation* ico = mViewer->getIncrementalCompileOperation())
        {
            ico->setMinimumTimeAvailableForGLCompileAndDeletePerFrame(mOldIcoMin);
            ico->setMaximumNumOfObjectsToCompilePerFrame(mOldIcoMax);
        }

        MWBase::Environment::get().getWindowManager()->removeGuiMode(GM_Loading);
        MWBase::Environment::get().getWindowManager()->removeGuiMode(GM_LoadingWallpaper);

        setStages({});
    }

    void LoadingScreen::changeWallpaper()
    {
        if (!mSplashScreens.empty())
        {
            std::string const& randomSplash = mSplashScreens.at(Misc::Rng::rollDice(mSplashScreens.size()));

            // TODO: add option (filename pattern?) to use image aspect ratio instead of 4:3
            // we can't do this by default, because the Morrowind splash screens are 1024x1024, but should be displayed
            // as 4:3
            mSplashImage->setVisible(true);
            mSplashImage->setBackgroundImage(randomSplash, true, Settings::gui().mStretchMenuBackground);
        }
        mSceneImage->setBackgroundImage({});
        mSceneImage->setVisible(false);
    }

    void LoadingScreen::setProgressRange(size_t range)
    {
        mProgressRange = range;
        mProgress = 0;
        updateProgressBar();
    }

    void LoadingScreen::setProgress(size_t value)
    {
        // skip expensive update if there isn't enough visible progress
        if (mProgressBar->getWidth() <= 0 || value - mProgress < (mProgressRange + 1) / mProgressBar->getWidth())
            return;
        value = std::min(value, mProgressRange);
        mProgress = value;
        updateProgressBar();
        draw();
    }

    void LoadingScreen::increaseProgress(size_t increase)
    {
        size_t value = mProgress + increase;
        value = std::min(value, mProgressRange);
        mProgress = value;
        updateProgressBar();
        draw();
    }

    float LoadingScreen::getBarFill() const
    {
        const float progress = mProgress / static_cast<float>(mProgressRange + 1);
        return mRangeBegin + (mRangeEnd - mRangeBegin) * progress;
    }

    void LoadingScreen::updateProgressBar()
    {
        const int lineSize = mProgressBar->getLineSize();
        mProgressBar->setScrollPosition(0);
        // The scroll bar hides its track once it fills the whole line
        mProgressBar->setTrackSize(std::min(static_cast<int>(getBarFill() * lineSize), lineSize - 1));
    }

    void LoadingScreen::setStages(const std::vector<Loading::Stage>& stages)
    {
        if (mNestedLoadingCount > 1)
            return;

        mStages = stages;
        mStartedStages = 0;
        mStageBegin = 0.f;
        mStageEnd = 1.f;

        mItemName.clear();
        mItemCount = 0;

        mRangeBegin = 0.f;
        mRangeEnd = 1.f;
    }

    void LoadingScreen::startStage()
    {
        if (mNestedLoadingCount > 1 || mStartedStages == mStages.size())
            return;

        float finishedWeight = 0.f;
        float totalWeight = 0.f;
        for (std::size_t i = 0; i < mStages.size(); ++i)
        {
            if (i < mStartedStages)
                finishedWeight += mStages[i].mWeight;
            totalWeight += mStages[i].mWeight;
        }

        if (totalWeight > 0.f)
        {
            mStageBegin = finishedWeight / totalWeight;
            mStageEnd = (finishedWeight + mStages[mStartedStages].mWeight) / totalWeight;
        }

        ++mStartedStages;
        setLabel({}, false);
        setProgressRange(0);
    }

    void LoadingScreen::startItem(const Loading::Item& item)
    {
        mItemName = item.mName;
        mItemIndex = item.mIndex;
        mItemCount = item.mCount;

        if (item.mBar == Loading::ItemBar::Shared && item.mCount > 0)
        {
            const std::size_t index = std::min(item.mIndex, item.mCount - 1);
            const float stageSize = mStageEnd - mStageBegin;
            mRangeBegin = mStageBegin + stageSize * index / item.mCount;
            mRangeEnd = mStageBegin + stageSize * (index + 1) / item.mCount;
        }
        else
        {
            mRangeBegin = mStageBegin;
            mRangeEnd = mStageEnd;
        }

        updateText();
        setProgressRange(item.mRange);

        // The item reports no progress, so nothing else would draw it
        if (item.mRange == 0)
            draw();
    }

    bool LoadingScreen::needToDrawLoadingScreen()
    {
        if (mTimer.time_m() <= mLastRenderTime + (1.0 / getTargetFrameRate()) * 1000.0)
            return false;

        // the minimal delay before a loading screen shows
        constexpr float initialDelay = 0.05f;

        bool alreadyShown = (mLastRenderTime > mLoadingOnTime);
        double diff = (mTimer.time_m() - mLoadingOnTime);

        if (!alreadyShown)
        {
            // bump the delay by the current progress - i.e. if during the initial delay the loading
            // has almost finished, no point showing the loading screen now
            diff -= getBarFill() * 100.f;
        }

        if (!mShowWallpaper && diff < initialDelay * 1000)
            return false;
        return true;
    }

    void LoadingScreen::showFrameCopy()
    {
        // Copy the current framebuffer onto a texture and display that texture as the background image
        // Note, we could also set the camera to disable clearing and have the background image transparent,
        // but then we get shaking effects on buffer swaps.

        // The window may hold any of the previous frames, so a copy of the frame drawn right before this one is kept
        const unsigned int frame = mViewer->getFrameStamp()->getFrameNumber();
        if (mCopiedFrame != frame - 1)
            mCopyBeforeGui->request(frame);

        mSplashImage->setBackgroundImage({});
        mSplashImage->setVisible(false);

        mSceneImage->setRenderItemTexture(mGuiTexture.get());
        // The widget is Y-down, the RTT image is Y-up, so this UV is inverted
        mSceneImage->getSubWidgetMain()->_setUVSet(MyGUI::FloatRect(0.f, 1.f, 1.f, 0.f));
        mSceneImage->setVisible(true);
    }

    void LoadingScreen::copyNextFrame()
    {
        mCopiedFrame = mViewer->getFrameStamp()->getFrameNumber();
        mCopyAfterGui->request(*mCopiedFrame);
    }

    void LoadingScreen::draw()
    {
        if (!needToDrawLoadingScreen())
            return;

        if (mShowWallpaper && mTimer.time_m() > mLastWallpaperChangeTime + 5000 * 1)
        {
            mLastWallpaperChangeTime = mTimer.time_m();
            changeWallpaper();
        }

        if (!mShowWallpaper && mLastRenderTime < mLoadingOnTime)
        {
            showFrameCopy();
        }

        MWBase::Environment::get().getInputManager()->update(0, true, true);

        osg::Stats* const stats = mViewer->getViewerStats();
        const unsigned frameNumber = mViewer->getFrameStamp()->getFrameNumber();

        stats->setAttribute(frameNumber, "Loading", 1);

        mResourceSystem->reportStats(frameNumber, stats);
        if (osgUtil::IncrementalCompileOperation* ico = mViewer->getIncrementalCompileOperation())
        {
            ico->setMinimumTimeAvailableForGLCompileAndDeletePerFrame(1.f / getTargetFrameRate());
            ico->setMaximumNumOfObjectsToCompilePerFrame(1000);
        }

        // at the time this function is called we are in the middle of a frame,
        // so out of order calls are necessary to get a correct frameNumber for the next frame.
        // refer to the advance() and frame() order in Engine::go()
        mViewer->eventTraversal();
        mViewer->updateTraversal();
        mViewer->renderingTraversals();
        mViewer->advance(mViewer->getFrameStamp()->getSimulationTime());

        mLastRenderTime = mTimer.time_m();
    }

}
