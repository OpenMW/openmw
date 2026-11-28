#ifndef COMPONENTS_LOADINGLISTENER_ASYNCLISTENER_H
#define COMPONENTS_LOADINGLISTENER_ASYNCLISTENER_H

#include <functional>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

#include "loadinglistener.hpp"

namespace Loading
{
    class AsyncListener : public Listener
    {
    public:
        AsyncListener(Listener& baseListener)
            : mBaseListener(baseListener)
        {
        }

        void setLabel(const std::string& label, bool important) override;
        void setStages(const std::vector<Stage>& stages) override;
        void startStage() override;
        void setItems(std::size_t count, ItemBar bar) override;
        void startItem(const std::string& name, std::size_t range) override;
        void setProgressRange(size_t range) override;
        void setProgress(size_t value) override;

        void increaseProgress(size_t increase) override
        { /* not implemented */
        }

        void update();

    private:
        void addCall(std::function<void(Listener&)>&& call, bool startsRange = false);

        Listener& mBaseListener;
        std::mutex mMutex;
        // The calls made since the last update, apart from the progress: only its last value is of use
        std::vector<std::function<void(Listener&)>> mCalls;
        std::optional<size_t> mProgressUpdate;
    };
}

#endif // COMPONENTS_LOADINGLISTENER_ASYNCLISTENER_H
