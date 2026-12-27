#include "widgets.hpp"

#include <MyGUI_FactoryManager.h>
#include <MyGUI_LayoutManager.h>

#include "box.hpp"
#include "imagebutton.hpp"
#include "list.hpp"
#include "numericeditbox.hpp"
#include "sharedstatebutton.hpp"
#include "windowcaption.hpp"

namespace Gui
{
    namespace
    {
        void onBoxCreated(MyGUI::Widget* widget, const MyGUI::WidgetInfo&)
        {
            if (auto* box = dynamic_cast<Box*>(widget))
                box->notifyChildrenSizeChanged();
        }
    }

    void registerAllWidgets()
    {
        MyGUI::FactoryManager::getInstance().registerFactory<Gui::MWList>("Widget");
        MyGUI::FactoryManager::getInstance().registerFactory<Gui::HBox>("Widget");
        MyGUI::FactoryManager::getInstance().registerFactory<Gui::Spacer>("Widget");
        MyGUI::FactoryManager::getInstance().registerFactory<Gui::VBox>("Widget");
        MyGUI::FactoryManager::getInstance().registerFactory<Gui::EditBox>("Widget");
        MyGUI::FactoryManager::getInstance().registerFactory<Gui::TextBox>("Widget");
        MyGUI::FactoryManager::getInstance().registerFactory<Gui::AutoSizedTextBox>("Widget");
        MyGUI::FactoryManager::getInstance().registerFactory<Gui::AutoSizedEditBox>("Widget");
        MyGUI::FactoryManager::getInstance().registerFactory<Gui::AutoSizedButton>("Widget");
        MyGUI::FactoryManager::getInstance().registerFactory<Gui::Button>("Widget");
        MyGUI::FactoryManager::getInstance().registerFactory<Gui::ImageButton>("Widget");
        MyGUI::FactoryManager::getInstance().registerFactory<Gui::NumericEditBox>("Widget");
        MyGUI::FactoryManager::getInstance().registerFactory<Gui::SharedStateButton>("Widget");
        MyGUI::FactoryManager::getInstance().registerFactory<Gui::WindowCaption>("Widget");
        MyGUI::LayoutManager::getInstance().eventCreateWidget += MyGUI::newDelegate(onBoxCreated);
    }

}
