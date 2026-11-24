#include "asynclistener.hpp"

namespace Loading
{
    void AsyncListener::setLabel(const std::string& label, bool important)
    {
        std::lock_guard<std::mutex> guard(mMutex);
        mLabelUpdate = label;
        mImportantLabel = important;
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
        if (mLabelUpdate)
            mBaseListener.setLabel(*mLabelUpdate, mImportantLabel);
        if (mRangeUpdate)
            mBaseListener.setProgressRange(*mRangeUpdate);
        if (mProgressUpdate)
            mBaseListener.setProgress(*mProgressUpdate);
        mLabelUpdate = std::nullopt;
        mRangeUpdate = std::nullopt;
        mProgressUpdate = std::nullopt;
    }
}
