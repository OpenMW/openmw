#ifndef COMPONENTS_LOADINGLISTENER_ASYNCLISTENER_H
#define COMPONENTS_LOADINGLISTENER_ASYNCLISTENER_H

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
        void startItem(const Item& item) override;
        void setProgressRange(size_t range) override;
        void setProgress(size_t value) override;

        void increaseProgress(size_t increase) override
        { /* not implemented */
        }

        void update();

    private:
        Listener& mBaseListener;
        std::mutex mMutex;
        std::optional<std::vector<Stage>> mStagesUpdate;
        // Number of the stages started since the last update
        size_t mStartedStages = 0;
        std::optional<std::string> mLabelUpdate;
        bool mImportantLabel = false;
        std::optional<Item> mItemUpdate;
        // Whether the label was set before the item was started
        bool mLabelBeforeItem = false;
        std::optional<size_t> mRangeUpdate;
        std::optional<size_t> mProgressUpdate;
    };
}

#endif // COMPONENTS_LOADINGLISTENER_ASYNCLISTENER_H
