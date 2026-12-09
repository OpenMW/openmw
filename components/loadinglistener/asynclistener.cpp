#include "asynclistener.hpp"

#include <string>

namespace Loading
{
    void AsyncListener::setLabel(std::string_view label, bool important)
    {
        addCall([label = std::string(label), important](Listener& listener) { listener.setLabel(label, important); });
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

    void AsyncListener::startItem(std::string_view name, std::size_t range)
    {
        addRangeStart([name = std::string(name), range](Listener& listener) { listener.startItem(name, range); });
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
