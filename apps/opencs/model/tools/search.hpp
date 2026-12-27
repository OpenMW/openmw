#ifndef CSM_TOOLS_SEARCH_H
#define CSM_TOOLS_SEARCH_H

#include "../world/columnbase.hpp"

#include <optional>
#include <set>
#include <string>

#include <QMetaType>
#include <QRegularExpression>

class QModelIndex;
class QUndoStack;

namespace CSMDoc
{
    class Messages;
}

namespace CSMWorld
{
    class CommandMacro;
    class IdTableBase;
    class UniversalId;
}

namespace CSMTools
{
    class Search
    {
    public:
        enum Type
        {
            Type_Text = 0,
            Type_TextRegEx = 1,
            Type_Id = 2,
            Type_IdRegEx = 3,
            Type_RecordState = 4,
            Type_None
        };

    private:
        Type mType;
        std::string mText;
        QRegularExpression mRegExp;
        int mValue;
        bool mCase;
        std::set<int> mColumns;
        int mIdColumn;
        int mTypeColumn;
        int mPaddingBefore;
        int mPaddingAfter;

        bool isSearchable(CSMWorld::ColumnBase::Display display) const;

        void searchCell(const CSMWorld::IdTableBase* model, const QModelIndex& index, const CSMWorld::UniversalId& id,
            CSMDoc::Messages& messages) const;

        void searchTextCell(const CSMWorld::IdTableBase* model, const QModelIndex& index,
            const CSMWorld::UniversalId& id, bool writable, CSMDoc::Messages& messages) const;

        void searchRegExCell(const CSMWorld::IdTableBase* model, const QModelIndex& index,
            const CSMWorld::UniversalId& id, bool writable, CSMDoc::Messages& messages) const;

        void searchRecordStateCell(const CSMWorld::IdTableBase* model, const QModelIndex& index,
            const CSMWorld::UniversalId& id, bool writable, CSMDoc::Messages& messages) const;

        // Location of a search match, serialized into CSMDoc::Message::mHint.
        struct Hint
        {
            bool mWritable = false;
            int mColumnId = 0;
            int mPos = 0;
            int mLength = 0;
            int mParentColumnId = -1; // -1 for a cell outside a nested table
            int mRow = -1; // -1 for a cell outside a nested table
            int mParentColumnIndex = -1; // distinguishes parents with the same column ID

            std::string toString() const;

            static std::optional<Hint> tryParse(const std::string& hint);
        };

        static Hint makeHint(
            const CSMWorld::IdTableBase* model, const QModelIndex& index, bool writable, int pos, int length);

        QString formatDescription(const QString& description, int pos, int length) const;

        QString flatten(const QString& text) const;

        // Check if the model still matches the search result.
        bool isHintValid(
            const CSMWorld::IdTableBase* model, const CSMWorld::UniversalId& id, const std::string& messageHint) const;

    public:
        Search();

        Search(Type type, bool caseSensitive, const std::string& value);

        Search(Type type, bool caseSensitive, const QRegularExpression& value);

        Search(Type type, bool caseSensitive, int value);

        // Configure search for the specified model.
        void configure(const CSMWorld::IdTableBase* model);

        // Search row in \a model and store results in \a messages.
        //
        // \attention *this needs to be configured for \a model.
        void searchRow(const CSMWorld::IdTableBase* model, int row, CSMDoc::Messages& messages) const;

        void setPadding(int before, int after);

        // Return true if a replacement command was added to the undo stack.
        //
        // Call configure() for the model before replacing.
        bool replace(QUndoStack& undoStack, CSMWorld::IdTableBase* model, const CSMWorld::UniversalId& id,
            const std::string& messageHint, const std::string& replaceText) const;
       
        // Return true if a replacement command was added to the command macro
        //
        // Call configure() for the model before replacing.
        bool replace(CSMWorld::CommandMacro& commands, CSMWorld::IdTableBase* model, const CSMWorld::UniversalId& id,
            const std::string& messageHint, const std::string& replaceText) const;
    };
}

Q_DECLARE_METATYPE(CSMTools::Search)

#endif
