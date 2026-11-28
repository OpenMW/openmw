#include "asynclistener.hpp"

namespace Loading
{
    void AsyncListener::setLabel(const std::string& label, bool important)
    {
        addCall([=](Listener& listener) { listener.setLabel(label, important); });
    }

    void AsyncListener::setStages(const std::vector<Stage>& stages)
    {
        addCall([=](Listener& listener) { listener.setStages(stages); });
    }

    void AsyncListener::startStage()
    {
        addCall([](Listener& listener) { listener.startStage(); }, true);
    }

    void AsyncListener::setItems(std::size_t count, ItemBar bar)
    {
        addCall([=](Listener& listener) { listener.setItems(count, bar); });
    }

    void AsyncListener::startItem(const std::string& name, std::size_t range)
    {
        addCall([=](Listener& listener) { listener.startItem(name, range); }, true);
    }

    void AsyncListener::setProgressRange(size_t range)
    {
        addCall([=](Listener& listener) { listener.setProgressRange(range); }, true);
    }

    void AsyncListener::setProgress(size_t value)
    {
        std::lock_guard<std::mutex> guard(mMutex);
        mProgressUpdate = value;
    }

    void AsyncListener::update()
    {
        std::lock_guard<std::mutex> guard(mMutex);
        for (const std::function<void(Listener&)>& call : mCalls)
            call(mBaseListener);
        if (mProgressUpdate)
            mBaseListener.setProgress(*mProgressUpdate);
        mCalls.clear();
        mProgressUpdate = std::nullopt;
    }

    void AsyncListener::addCall(std::function<void(Listener&)>&& call, bool startsRange)
    {
        std::lock_guard<std::mutex> guard(mMutex);
        mCalls.push_back(std::move(call));
        // The progress belongs to the previous range
        if (startsRange)
            mProgressUpdate = std::nullopt;
    }
}
