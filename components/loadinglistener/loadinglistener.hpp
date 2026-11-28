#ifndef COMPONENTS_LOADINGLISTENER_H
#define COMPONENTS_LOADINGLISTENER_H

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace Loading
{
    /// @brief A part of a loading sequence
    struct Stage
    {
        /// Label to show while the stage is in progress
        std::string mLabel;
        /// Share of the progress bar filled by the stage, relative to the weights of the other stages
        float mWeight = 1.f;
    };

    /// @brief How the items loaded one after another fill the progress bar, or the share of it taken by the
    /// current stage
    enum class ItemBar
    {
        /// Every item fills it from empty to full
        PerItem,
        /// The items fill it together, each one taking an equal share
        Shared,
    };

    /// The stages are set and started by the owner of the whole loading sequence. The code doing the work inside
    /// a stage only starts items and reports progress, and works the same without the stages.
    class Listener
    {
    public:
        /// Set a text label to show on the loading screen.
        /// @param label The label
        /// @param important Is the label considered important to show?
        /// @note "non-important" labels may not show on screen if the loading process went so fast
        /// that the implementation decided not to show a loading screen at all. "important" labels
        /// will show in a separate message-box if the loading screen was not shown.
        virtual void setLabel(const std::string& label, bool important = false) {}

        /// Start a loading sequence. Must call loadingOff() when done.
        /// @note To get the loading screen to actually update, you must call setProgress / increaseProgress
        /// periodically.
        /// @note It is best to use the ScopedLoad object instead of using loadingOn()/loadingOff() directly,
        ///  so that the loading is exception safe.
        virtual void loadingOn() {}
        virtual void loadingOff() {}

        /// Split the loading sequence into stages sharing the progress bar. Only the outermost sequence can set
        /// them, after its loadingOn(); they last until its loadingOff().
        virtual void setStages(const std::vector<Stage>& stages) {}
        /// Start the next stage. The following items and progress fill its share of the progress bar.
        virtual void startStage() {}
        /// Set the number of the items loaded one after another and how they fill the progress bar. It lasts until
        /// the next label or stage; the items started without it are not counted and fill the bar one by one.
        virtual void setItems(std::size_t count, ItemBar bar) {}
        /// Start the next one of the things loaded one after another, such as content files, and set the range of
        /// its progress. An item without a range is drawn right away, as often as the frame rate of the loading
        /// screen allows.
        virtual void startItem(const std::string& name, std::size_t range = 0) {}

        /// Set the total range of progress (e.g. the number of objects to load).
        virtual void setProgressRange(size_t range) {}
        /// Set current progress. Valid range is [0, progressRange)
        virtual void setProgress(size_t value) {}
        /// Increase current progress, default by 1.
        virtual void increaseProgress(size_t increase = 1) {}

        virtual ~Listener() = default;
    };

    struct LoadingOff
    {
        void operator()(Listener* listener) const
        {
            if (listener != nullptr)
                listener->loadingOff();
        }
    };

    /// @brief Used for stopping a loading sequence when the object goes out of scope
    struct ScopedLoad
    {
        std::unique_ptr<Listener, LoadingOff> mListener;

        explicit ScopedLoad(Listener* listener)
            : mListener(listener)
        {
            if (mListener != nullptr)
                mListener->loadingOn();
        }
    };
}

#endif
