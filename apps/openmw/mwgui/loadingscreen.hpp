#ifndef MWGUI_LOADINGSCREEN_H
#define MWGUI_LOADINGSCREEN_H

#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include <osg/Timer>
#include <osg/ref_ptr>

#include "windowbase.hpp"

#include <components/loadinglistener/loadinglistener.hpp>

namespace osgViewer
{
    class Viewer;
}

namespace Resource
{
    class ResourceSystem;
}

namespace MWGui
{
    class BackgroundImage;
    class CopyFramebufferToTextureCallback;

    class LoadingScreen : public WindowBase, public Loading::Listener
    {
    public:
        LoadingScreen(Resource::ResourceSystem* resourceSystem, osgViewer::Viewer* viewer);
        virtual ~LoadingScreen();

        /// Overridden from Loading::Listener, see the Loading::Listener documentation for usage details
        void setLabel(const std::string& label, bool important) override;
        void loadingOn() override;
        void loadingOff() override;
        void setStages(const std::vector<Loading::Stage>& stages) override;
        void startStage() override;
        void setItems(std::size_t count, Loading::ItemBar bar) override;
        void startItem(const std::string& name, std::size_t range) override;
        void setProgressRange(size_t range) override;
        void setProgress(size_t value) override;
        void increaseProgress(size_t increase = 1) override;

        void setVisible(bool visible) override;

        double getTargetFrameRate() const;

        void copyNextFrame();

    private:
        enum class TextPart
        {
            Stage,
            Label,
            Counter,
            Item,
        };

        struct TextBoxParts
        {
            MyGUI::TextBox* mTextBox;
            std::vector<TextPart> mParts;
        };

        void findSplashScreens();
        bool needToDrawLoadingScreen();

        void addFrameCopyCallbacks();
        void showFrameCopy();

        Resource::ResourceSystem* mResourceSystem;
        osg::ref_ptr<osgViewer::Viewer> mViewer;

        double mTargetFrameRate;

        double mLastWallpaperChangeTime;
        double mLastRenderTime;
        osg::Timer mTimer;
        double mLoadingOnTime;

        bool mImportantLabel;

        int mNestedLoadingCount;

        size_t mProgress;
        std::size_t mProgressRange = 0;

        std::vector<Loading::Stage> mStages;
        std::size_t mStartedStages = 0;

        std::string mLabel;

        std::string mItemName;
        std::size_t mStartedItems = 0;
        std::size_t mItemCount = 0;
        Loading::ItemBar mItemBar = Loading::ItemBar::PerItem;

        std::vector<TextBoxParts> mTextBoxParts;

        bool mShowWallpaper;
        double mOldIcoMin = 0.0;
        unsigned int mOldIcoMax = 0;

        MyGUI::Widget* mLoadingBox;

        MyGUI::TextBox* mLoadingText;
        MyGUI::ScrollBar* mProgressBar;
        BackgroundImage* mSplashImage;
        BackgroundImage* mSceneImage;

        std::vector<std::string> mSplashScreens;

        osg::ref_ptr<CopyFramebufferToTextureCallback> mCopyBeforeGui;
        osg::ref_ptr<CopyFramebufferToTextureCallback> mCopyAfterGui;
        std::optional<unsigned int> mCopiedFrame;
        std::unique_ptr<MyGUI::ITexture> mGuiTexture;

        void changeWallpaper();

        void findTextBoxParts(MyGUI::Widget* widget);
        static std::optional<TextPart> parseTextPart(std::string_view name);
        std::string getText(const std::vector<TextPart>& parts) const;
        void updateText();
        void clearItems();

        float getBarFill() const;
        void updateProgressBar();

        void draw();
    };

}

#endif
