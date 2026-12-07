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
        addRangeStart([](Listener& listener) { listener.startStage(); });
    }

    void AsyncListener::setItems(std::size_t count, ItemBar bar)
    {
        addCall([=](Listener& listener) { listener.setItems(count, bar); });
    }

    void AsyncListener::startItem(const std::string& name, std::size_t range)
    {
        addRangeStart([=](Listener& listener) { listener.startItem(name, range); });
    }

    void AsyncListener::setProgressRange(size_t range)
    {
        addRangeStart([=](Listener& listener) { listener.setProgressRange(range); });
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

    void AsyncListener::addCall(std::function<void(Listener&)>&& call)
    {
        std::lock_guard<std::mutex> guard(mMutex);
        mCalls.push_back(std::move(call));
    }

    void AsyncListener::addRangeStart(std::function<void(Listener&)>&& call)
    {
        std::lock_guard<std::mutex> guard(mMutex);
        mCalls.push_back(std::move(call));
        mProgressUpdate = std::nullopt;
    }
}
