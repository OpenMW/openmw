#include "asynclistener.hpp"

namespace Loading
{
    void AsyncListener::setLabel(const std::string& label, bool important)
    {
        std::lock_guard<std::mutex> guard(mMutex);
        mLabelUpdate = label;
        mImportantLabel = important;
        mLabelBeforeItem = false;
    }

    void AsyncListener::setStages(const std::vector<Stage>& stages)
    {
        std::lock_guard<std::mutex> guard(mMutex);
        mStagesUpdate = stages;
        mStartedStages = 0;
        mItemUpdate = std::nullopt;
    }

    void AsyncListener::startStage()
    {
        std::lock_guard<std::mutex> guard(mMutex);
        ++mStartedStages;
        // The label, the item and the progress belong to the previous stage
        mLabelUpdate = std::nullopt;
        mItemUpdate = std::nullopt;
        mRangeUpdate = std::nullopt;
        mProgressUpdate = std::nullopt;
    }

    void AsyncListener::startItem(const Item& item)
    {
        std::lock_guard<std::mutex> guard(mMutex);
        mItemUpdate = item;
        mLabelBeforeItem = true;
        // The progress belongs to the previous item
        mRangeUpdate = std::nullopt;
        mProgressUpdate = std::nullopt;
    }

    void AsyncListener::setProgressRange(size_t range)
    {
        std::lock_guard<std::mutex> guard(mMutex);
        mRangeUpdate = range;
        // The progress belongs to the previous range
        mProgressUpdate = std::nullopt;
    }

    void AsyncListener::setProgress(size_t value)
    {
        std::lock_guard<std::mutex> guard(mMutex);
        mProgressUpdate = value;
    }

    void AsyncListener::update()
    {
        std::lock_guard<std::mutex> guard(mMutex);
        if (mStagesUpdate)
            mBaseListener.setStages(*mStagesUpdate);
        for (size_t i = 0; i < mStartedStages; ++i)
            mBaseListener.startStage();
        // The label set after the item clears its name, the one set before stays next to it
        if (mLabelUpdate && mLabelBeforeItem)
            mBaseListener.setLabel(*mLabelUpdate, mImportantLabel);
        if (mItemUpdate)
            mBaseListener.startItem(*mItemUpdate);
        if (mLabelUpdate && !mLabelBeforeItem)
            mBaseListener.setLabel(*mLabelUpdate, mImportantLabel);
        if (mRangeUpdate)
            mBaseListener.setProgressRange(*mRangeUpdate);
        if (mProgressUpdate)
            mBaseListener.setProgress(*mProgressUpdate);
        mStagesUpdate = std::nullopt;
        mStartedStages = 0;
        mLabelUpdate = std::nullopt;
        mItemUpdate = std::nullopt;
        mRangeUpdate = std::nullopt;
        mProgressUpdate = std::nullopt;
    }
}
