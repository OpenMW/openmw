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

    /// @brief One of the things loaded one after another, such as content files
    struct Item
    {
        /// Name of the item
        std::string mName;
        /// Position of the item among the items loaded one after another, starting from 0
        std::size_t mIndex;
        /// Number of the items loaded one after another
        std::size_t mCount;
        ItemBar mBar;
        /// Range of progress inside the item, 0 if the item reports no progress
        std::size_t mRange = 0;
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

        /// Split the loading sequence into stages sharing the progress bar. Without the stages every range of
        /// progress fills the whole bar. The stages belong to the outermost loading sequence: a nested one keeps
        /// them and ignores its own setStages() and startStage(). Set them after loadingOn(), since a nested
        /// sequence only ignores the calls made after its own loadingOn(). They last until the outermost
        /// loadingOff().
        virtual void setStages(const std::vector<Stage>& stages) {}
        /// Start the next one of the stages set by setStages(). The following items and ranges of progress fill
        /// its share of the progress bar.
        virtual void startStage() {}
        /// Start an item and set the range of progress to the one of the item. The following progress fills the
        /// share of the progress bar taken by the item. An item without a range of progress is drawn by startItem()
        /// itself, as often as the frame rate of the loading screen allows; an item with a range is drawn by its
        /// progress.
        virtual void startItem(const Item& item) {}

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
