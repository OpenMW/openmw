#include "search.hpp"

#include <QModelIndex>
#include <QRegularExpression>
#include <QString>
#include <QUndoStack>

#include <memory>
#include <sstream>
#include <stdexcept>
#include <utility>
#include <vector>

#include <apps/opencs/model/world/columns.hpp>

#include "../doc/messages.hpp"

#include "../world/columnbase.hpp"
#include "../world/commandmacro.hpp"
#include "../world/commands.hpp"
#include "../world/idtablebase.hpp"
#include "../world/universalid.hpp"
#include "../world/variantconversion.hpp"

void CSMTools::Search::searchTextCell(const CSMWorld::IdTableBase* model, const QModelIndex& index,
    const CSMWorld::UniversalId& id, bool writable, CSMDoc::Messages& messages) const
{
    // using QString here for easier handling of case folding.

    QString search = QString::fromUtf8(mText.c_str());
    QString text = model->data(index).toString();

    int pos = 0;

    Qt::CaseSensitivity caseSensitivity = mCase ? Qt::CaseSensitive : Qt::CaseInsensitive;
    while ((pos = text.indexOf(search, pos, caseSensitivity)) != -1)
    {
        std::string hint = makeHint(model, index, writable, pos, search.length()).toString();

        messages.add(id, formatDescription(text, pos, search.length()).toUtf8().data(), hint);

        pos += search.length();
    }
}

void CSMTools::Search::searchRegExCell(const CSMWorld::IdTableBase* model, const QModelIndex& index,
    const CSMWorld::UniversalId& id, bool writable, CSMDoc::Messages& messages) const
{
    // TODO: verify regular expression before starting a search
    if (!mRegExp.isValid())
        return;

    QString text = model->data(index).toString();

    QRegularExpressionMatchIterator i = mRegExp.globalMatch(text);
    while (i.hasNext())
    {
        QRegularExpressionMatch match = i.next();

        int pos = match.capturedStart();
        int length = match.capturedLength();

        std::string hint = makeHint(model, index, writable, pos, length).toString();

        messages.add(id, formatDescription(text, pos, length).toUtf8().data(), hint);
    }
}

void CSMTools::Search::searchRecordStateCell(const CSMWorld::IdTableBase* model, const QModelIndex& index,
    const CSMWorld::UniversalId& id, bool writable, CSMDoc::Messages& messages) const
{
    if (writable)
        throw std::logic_error("Record state can not be modified by search and replace");

    int data = model->data(index).toInt();

    if (data == mValue)
    {
        std::vector<std::pair<int, std::string>> states
            = CSMWorld::Columns::getEnums(CSMWorld::Columns::ColumnId_Modification);

        const std::string hint = "r: " + std::to_string(model->getColumnId(index.column()));
        messages.add(id, states.at(data).second, hint);
    }
}

std::string CSMTools::Search::Hint::toString() const
{
    std::ostringstream hint;
    hint << (mWritable ? 'R' : 'r') << ": " << mColumnId << " " << mPos << " " << mLength;

    if (mParentColumnId >= 0)
        hint << " " << mParentColumnId << " " << mRow << " " << mParentColumnIndex;

    return hint.str();
}

std::optional<CSMTools::Search::Hint> CSMTools::Search::Hint::tryParse(const std::string& hint)
{
    // Expected format: "R: <columnId> <pos> <length>", with "<parentColumnId> <row> <parentColumnIndex>"
    // appended for a match in a nested table. Older hints omit the parent column index.
    std::istringstream stream(hint);

    char marker = 0;
    char separator = 0;
    Hint result;

    stream >> marker >> separator >> result.mColumnId >> result.mPos >> result.mLength;
    if (stream.fail())
        return std::nullopt;

    if (separator != ':')
        return std::nullopt;

    // 'R' marks a writable cell, 'r' a read-only one.
    if (marker != 'R' && marker != 'r')
        return std::nullopt;

    result.mWritable = marker == 'R';

    stream >> std::ws;
    if (!stream.eof())
    {
        stream >> result.mParentColumnId >> result.mRow;
        if (stream.fail())
            return std::nullopt;

        stream >> std::ws;
        if (!stream.eof())
        {
            stream >> result.mParentColumnIndex;
            if (stream.fail())
                return std::nullopt;
        }
    }

    return result;
}

CSMTools::Search::Hint CSMTools::Search::makeHint(
    const CSMWorld::IdTableBase* model, const QModelIndex& index, bool writable, int pos, int length)
{
    Hint hint;
    hint.mWritable = writable;
    hint.mPos = pos;
    hint.mLength = length;

    if (index.parent().isValid())
    {
        hint.mColumnId = index.data(CSMWorld::ColumnBase::Role_ColumnId).toInt();
        hint.mParentColumnId = model->getColumnId(index.parent().column());
        hint.mParentColumnIndex = index.parent().column();
        hint.mRow = index.row();
    }
    else
        hint.mColumnId = model->getColumnId(index.column());

    return hint;
}

QString CSMTools::Search::formatDescription(const QString& description, int pos, int length) const
{
    QString text(description);

    // split
    QString highlight = flatten(text.mid(pos, length));
    QString before = flatten(mPaddingBefore >= pos ? text.mid(0, pos) : text.mid(pos - mPaddingBefore, mPaddingBefore));
    QString after = flatten(text.mid(pos + length, mPaddingAfter));

    // join
    text = before + "<b>" + highlight + "</b>" + after;

    // compensate for Windows nonsense
    text.remove('\r');

    // improve layout for single line display
    text.replace("\n", "&lt;CR>");
    text.replace('\t', ' ');

    return text;
}

QString CSMTools::Search::flatten(const QString& text) const
{
    QString flat(text);

    flat.replace("&", "&amp;");
    flat.replace("<", "&lt;");

    return flat;
}

CSMTools::Search::Search()
    : mType(Type_None)
    , mValue(0)
    , mCase(false)
    , mIdColumn(0)
    , mTypeColumn(0)
    , mPaddingBefore(10)
    , mPaddingAfter(10)
{
}

CSMTools::Search::Search(Type type, bool caseSensitive, const std::string& value)
    : mType(type)
    , mText(value)
    , mValue(0)
    , mCase(caseSensitive)
    , mIdColumn(0)
    , mTypeColumn(0)
    , mPaddingBefore(10)
    , mPaddingAfter(10)
{
    if (type != Type_Text && type != Type_Id)
        throw std::logic_error("Invalid search parameter (string)");
}

CSMTools::Search::Search(Type type, bool caseSensitive, const QRegularExpression& value)
    : mType(type)
    , mRegExp(value)
    , mValue(0)
    , mCase(caseSensitive)
    , mIdColumn(0)
    , mTypeColumn(0)
    , mPaddingBefore(10)
    , mPaddingAfter(10)
{
    mRegExp.setPatternOptions(mCase ? QRegularExpression::NoPatternOption : QRegularExpression::CaseInsensitiveOption);
    if (type != Type_TextRegEx && type != Type_IdRegEx)
        throw std::logic_error("Invalid search parameter (RegExp)");
}

CSMTools::Search::Search(Type type, bool caseSensitive, int value)
    : mType(type)
    , mValue(value)
    , mCase(caseSensitive)
    , mIdColumn(0)
    , mTypeColumn(0)
    , mPaddingBefore(10)
    , mPaddingAfter(10)
{
    if (type != Type_RecordState)
        throw std::logic_error("invalid search parameter (int)");
}

bool CSMTools::Search::isSearchable(CSMWorld::ColumnBase::Display display) const
{
    switch (mType)
    {
        case Type_Text:
        case Type_TextRegEx:
            return CSMWorld::ColumnBase::isText(display) || CSMWorld::ColumnBase::isScript(display)
                || display == CSMWorld::ColumnBase::Display_Var;

        case Type_Id:
        case Type_IdRegEx:
            return CSMWorld::ColumnBase::isId(display) || CSMWorld::ColumnBase::isScript(display);

        case Type_RecordState:
            return display == CSMWorld::ColumnBase::Display_RecordState;

        case Type_None:
            return false;
    }
    return false;
}

void CSMTools::Search::configure(const CSMWorld::IdTableBase* model)
{
    mColumns.clear();

    int columns = model->columnCount();

    for (int i = 0; i < columns; ++i)
    {
        CSMWorld::ColumnBase::Display display = model->getColumnDisplay(i);

        if (isSearchable(display)
            || (display == CSMWorld::ColumnBase::Display_NestedHeader && mType != Type_RecordState
                && mType != Type_None))
            mColumns.insert(i);
    }

    mIdColumn = model->findColumnIndex(CSMWorld::Columns::ColumnId_Id);
    mTypeColumn = model->findColumnIndex(CSMWorld::Columns::ColumnId_RecordType);
}

void CSMTools::Search::searchCell(const CSMWorld::IdTableBase* model, const QModelIndex& index,
    const CSMWorld::UniversalId& id, CSMDoc::Messages& messages) const
{
    // Skip cells of varying type, which do not contain a text value
    if (index.data(CSMWorld::ColumnBase::Role_Display).toInt() == CSMWorld::ColumnBase::Display_Var
        && model->data(index).typeId() != QMetaType::QString)
        return;

    bool writable = model->flags(index) & Qt::ItemIsEditable;
    if (index.parent().isValid())
        writable = writable && (model->flags(index.parent()) & Qt::ItemIsEditable);
    if (mType == Type_Id || mType == Type_IdRegEx)
        writable = false;

    switch (mType)
    {
        case Type_Text:
        case Type_Id:

            searchTextCell(model, index, id, writable, messages);
            break;

        case Type_TextRegEx:
        case Type_IdRegEx:

            searchRegExCell(model, index, id, writable, messages);
            break;

        case Type_RecordState:

            searchRecordStateCell(model, index, id, writable, messages);
            break;

        case Type_None:

            break;
    }
}

void CSMTools::Search::searchRow(const CSMWorld::IdTableBase* model, int row, CSMDoc::Messages& messages) const
{
    CSMWorld::UniversalId::Type type
        = static_cast<CSMWorld::UniversalId::Type>(model->getData(row, mTypeColumn).toInt());

    CSMWorld::UniversalId id(type, CSMWorld::getString(model->getData(row, mIdColumn)));

    for (std::set<int>::const_iterator iter(mColumns.begin()); iter != mColumns.end(); ++iter)
    {
        QModelIndex index = model->index(row, *iter);

        // If the cell does not nest other cells, search only in its content
        if (model->getColumnDisplay(*iter) != CSMWorld::ColumnBase::Display_NestedHeader)
        {
            searchCell(model, index, id, messages);
            continue;
        }

        if (!model->hasChildren(index))
            continue;

        // If it does, search over all child cells.
        // Do not search over parent cell itself - it does not contain its own data.
        const int rows = model->rowCount(index);
        const int columns = model->columnCount(index);
        for (int column = 0; rows > 0 && column < columns; ++column)
        {
            const auto display = static_cast<CSMWorld::ColumnBase::Display>(
                model->index(0, column, index).data(CSMWorld::ColumnBase::Role_Display).toInt());
            if (!isSearchable(display))
                continue;

            for (int nestedRow = 0; nestedRow < rows; ++nestedRow)
                searchCell(model, model->index(nestedRow, column, index), id, messages);
        }
    }
}

void CSMTools::Search::setPadding(int before, int after)
{
    mPaddingBefore = before;
    mPaddingAfter = after;
}

bool CSMTools::Search::replace(QUndoStack& undoStack, CSMWorld::IdTableBase* model, const CSMWorld::UniversalId& id,
    const std::string& messageHint, const std::string& replaceText) const
{
    CSMWorld::CommandMacro commands(undoStack);
    return replace(commands, model, id, messageHint, replaceText);
}

bool CSMTools::Search::replace(CSMWorld::CommandMacro& commands, CSMWorld::IdTableBase* model,
    const CSMWorld::UniversalId& id, const std::string& messageHint, const std::string& replaceText) const
{
    const std::optional<Hint> hint = Hint::tryParse(messageHint);

    // Only current, writable search matches can be replaced.
    if (!hint || !hint->mWritable || !isHintValid(model, id, messageHint))
        return false;

    QModelIndex index;
    if (hint->mParentColumnId < 0)
    {
        // For matches in root cells, find cell directly in the model by column ID.
        int column = model->findColumnIndex(static_cast<CSMWorld::Columns::ColumnId>(hint->mColumnId));
        index = model->getModelIndex(id.getId(), column);
    }
    else
    {
        // For matches in nested cells, find parent cell in the model first.
        // Then find a child cell by row ID and child column ID inside this cell.
        int parentColumn = hint->mParentColumnIndex;
        if (parentColumn < 0)
            parentColumn = model->findColumnIndex(static_cast<CSMWorld::Columns::ColumnId>(hint->mParentColumnId));
        else if (parentColumn >= model->columnCount() || model->getColumnId(parentColumn) != hint->mParentColumnId)
            return false;

        const QModelIndex parent = model->getModelIndex(id.getId(), parentColumn);
        if (!model->hasChildren(parent) || hint->mRow < 0 || hint->mRow >= model->rowCount(parent))
            return false;

        for (int column = 0; column < model->columnCount(parent); ++column)
        {
            const QModelIndex child = model->index(hint->mRow, column, parent);
            if (child.data(CSMWorld::ColumnBase::Role_ColumnId).toInt() == hint->mColumnId)
            {
                index = child;
                break;
            }
        }
    }

    if (!index.isValid())
        return false;

    // Replace text in found cell's data
    QString text = model->data(index).toString();
    text.replace(hint->mPos, hint->mLength, QString::fromUtf8(replaceText.c_str()));
    commands.push(new CSMWorld::ModifyCommand(*model, index, text));
    return true;
}

bool CSMTools::Search::isHintValid(
    const CSMWorld::IdTableBase* model, const CSMWorld::UniversalId& id, const std::string& messageHint) const
{
    const QModelIndex index = model->getModelIndex(id.getId(), mIdColumn);
    if (!index.isValid())
        return false;

    CSMDoc::Messages messages(CSMDoc::Message::Severity_Info);
    searchRow(model, index.row(), messages);

    for (CSMDoc::Messages::Iterator iter(messages.begin()); iter != messages.end(); ++iter)
        if (iter->mHint == messageHint)
            return true;

    return false;
}
