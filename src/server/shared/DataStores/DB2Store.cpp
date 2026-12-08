/*
 * This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

#include "DB2Store.h"
#include "ByteBuffer.h"
#include "DB2DatabaseLoader.h"
#include "DB2FileSystemSource.h"
#include "DB2Meta.h"
#include "Log.h"
#include "StringFormat.h"
#include <algorithm>
#include <cstring>

DB2StorageBase::DB2StorageBase(char const* fileName, DB2LoadInfo const* loadInfo)
    : _tableHash(0), _layoutHash(0), _fileName(fileName), _fieldCount(0), _loadInfo(loadInfo), _dataTable(nullptr), _dataTableEx(),
    _indexTable(nullptr), _indexTableSize(0), _minId(0), _fileLoadInfo(nullptr)
{
}

DB2StorageBase::~DB2StorageBase()
{
    delete[] _dataTable;
    delete[] _dataTableEx[0];
    delete[] _dataTableEx[1];
    for (char* strings : _stringPool)
        delete[] strings;
    delete[] _indexTable;
}

void DB2StorageBase::WriteRecord(uint32 id, LocaleConstant locale, ByteBuffer& buffer) const
{
    ASSERT(id < _indexTableSize);
    char const* entry = ASSERT_NOTNULL(_indexTable[id]);

    // retail: the client gets the record in upstream's layout, without the columns only the Classic data has
    std::vector<char> fileRecord;
    if (_fileLoadInfo)
    {
        fileRecord.resize(_fileLoadInfo->Meta->GetRecordSize());
        for (FileFieldMove const& move : _fileFieldMoves)
            memcpy(&fileRecord[move.FileOffset], entry + move.StructOffset, move.Size);
        entry = fileRecord.data();
    }

    DB2LoadInfo const* loadInfo = GetFileLoadInfo();

    if (!loadInfo->Meta->HasIndexFieldInData())
        entry += 4;

    for (uint32 i = 0; i < loadInfo->Meta->FieldCount; ++i)
    {
        for (uint8 arr = 0; arr < loadInfo->Meta->Fields[i].ArraySize; ++arr)
        {
            switch (loadInfo->Meta->Fields[i].Type)
            {
                case FT_INT:
                    buffer << *reinterpret_cast<uint32 const*>(entry);
                    entry += 4;
                    break;
                case FT_FLOAT:
                    buffer << *reinterpret_cast<float const*>(entry);
                    entry += 4;
                    break;
                case FT_BYTE:
                    buffer << *reinterpret_cast<uint8 const*>(entry);
                    entry += 1;
                    break;
                case FT_SHORT:
                    buffer << *reinterpret_cast<uint16 const*>(entry);
                    entry += 2;
                    break;
                case FT_LONG:
                    buffer << *reinterpret_cast<uint64 const*>(entry);
                    entry += 8;
                    break;
                case FT_STRING:
                {
                    // a text with nothing in the client's language (a record the client files do not have, or a hotfix row
                    // without a *_locale row) goes out in English rather than empty: a ruRU client listed auction items
                    // without a name, only the random suffix
                    LocalizedString const& str = *reinterpret_cast<LocalizedString const*>(entry);
                    char const* text = str[locale];
                    if ((!text || !*text) && locale != LOCALE_enUS && str[LOCALE_enUS])
                        text = str[LOCALE_enUS];
                    buffer << (text ? text : "");
                    entry += sizeof(LocalizedString);
                    break;
                }
                case FT_STRING_NOT_LOCALIZED:
                    buffer << *reinterpret_cast<char const* const*>(entry);
                    entry += sizeof(char const*);
                    break;
            }
        }
    }
}

void DB2StorageBase::Load(std::string const& path, LocaleConstant locale)
{
    DB2FileLoader db2;
    DB2FileSystemSource source(path + _fileName);
    // Check if load was successful, only then continue
    db2.Load(&source, GetFileLoadInfo());

    _fieldCount = db2.GetCols();
    _tableHash = db2.GetTableHash();
    _layoutHash = db2.GetLayoutHash();
    _minId = db2.GetMinId();

    // Sections locked by a TACT key the extractor did not have are skipped (DB2FileLoader IsKnownTactId): their records are
    // missing on the server while the client, which gets the key as a TactKey hotfix, reads them. Spell visuals were one case:
    // Holy Strike (679) had no SpellXSpellVisual row, so SMSG_SPELL_GO carried visual 0 and the client played no animation or
    // sound (Discord, dumpins, 10 Nov). The extractor decrypts a section when the key is known at extraction time (it loads
    // wowdev/TACTKeys). On 12 Nov the client 70888 data had 35 tables locked by keys 0DA4670DB36FB2A9, DA0E7785727A0A65 and
    // 3146BA4C4ECDBFAB, which neither that list nor the live TactKey hotfixes carry yet; once one is published, a dbc extraction
    // unlocks its records. This line says which tables are still locked, and by which keys.
    {
        uint32 lockedSections = 0, lockedRecords = 0;
        std::string keys;
        for (uint32 i = 0; i < db2.GetHeader().SectionCount; ++i)
        {
            DB2SectionHeader const& section = db2.GetSectionHeader(i);
            if (section.TactId == 0 || section.TactId == DUMMY_KNOWN_TACT_ID)
                continue;
            ++lockedSections;
            lockedRecords += section.RecordCount;
            if (keys.size() < 200)
                keys += Trinity::StringFormat("{}{:016X}", keys.empty() ? "" : " ", section.TactId);
        }
        if (lockedSections)
            TC_LOG_INFO("server.loading", "{}: {} records in {} sections are locked by TACT keys the extractor did not have ({}); the server "
                "cannot read them until the dbc folder is extracted with those keys known (wowdev/TACTKeys).", _fileName, lockedRecords, lockedSections, keys);
    }

    // load raw non-string data
    _dataTable = db2.AutoProduceData(_indexTableSize, _indexTable);

    // load strings from db2 data
    if (char* stringBlock = db2.AutoProduceStrings(_indexTable, _indexTableSize, locale))
        _stringPool.push_back(stringBlock);

    db2.AutoProduceRecordCopies(_indexTableSize, _indexTable, _dataTable);
}

void DB2StorageBase::LoadStringsFrom(std::string const& path, LocaleConstant locale)
{
    // DB2 must be already loaded using Load
    if (!_indexTable)
        throw DB2FileLoadException(Trinity::StringFormat("{} was not loaded properly, cannot load strings", path));

    DB2FileLoader db2;
    DB2FileSystemSource source(path + _fileName);
    // Check if load was successful, only then continue
    db2.Load(&source, GetFileLoadInfo());

    // load strings from another locale db2 data
    if (GetFileLoadInfo()->GetStringFieldCount(true))
        if (char* stringBlock = db2.AutoProduceStrings(_indexTable, _indexTableSize, locale))
            _stringPool.push_back(stringBlock);
}

bool DB2StorageBase::_keepFileRecords = false;

void DB2StorageBase::SetKeepFileRecords(bool keep)
{
    _keepFileRecords = keep;
}

void DB2StorageBase::LoadFromDB()
{
    DB2DatabaseLoader loader(_fileName, GetFileLoadInfo());

    std::function<void(uint32, char const*)> keepFileRecord;
    if (_keepFileRecords && !_fileLoadInfo)
    {
        uint32 recordSize = _loadInfo->Meta->GetRecordSize();
        keepFileRecord = [this, recordSize](uint32 id, char const* record)
        {
            auto [saved, inserted] = _fileRecords.try_emplace(id);
            if (inserted && record)
            {
                saved->second.Bytes = std::make_unique<char[]>(recordSize);
                memcpy(saved->second.Bytes.get(), record, recordSize);
            }
        };
    }

    _dataTableEx[0] = loader.Load(false, _indexTableSize, _indexTable, _stringPool, _minId, keepFileRecord);
    _dataTableEx[1] = loader.Load(true, _indexTableSize, _indexTable, _stringPool, _minId, keepFileRecord);
    _stringPool.shrink_to_fit();
}

void DB2StorageBase::SwapFileRecords()
{
    uint32 recordSize = _loadInfo->Meta->GetRecordSize();
    for (auto& [id, saved] : _fileRecords)
    {
        if (id >= _indexTableSize)
            continue;
        if (saved.Bytes)
        {
            if (char* record = _indexTable[id])
                std::swap_ranges(record, record + recordSize, saved.Bytes.get());
        }
        else
            std::swap(_indexTable[id], saved.Added);
    }
}

void DB2StorageBase::DiscardFileRecords()
{
    std::unordered_map<uint32, FileRecord>().swap(_fileRecords);
}

void DB2StorageBase::LoadStringsFromDB(LocaleConstant locale)
{
    if (!GetFileLoadInfo()->GetStringFieldCount(true))
        return;

    DB2DatabaseLoader loader(_fileName, GetFileLoadInfo());
    loader.LoadStrings(false, locale, _indexTableSize, _indexTable, _stringPool);
    loader.LoadStrings(true, locale, _indexTableSize, _indexTable, _stringPool);
    _stringPool.shrink_to_fit();
}

namespace
{
uint32 GetLoadedFieldSize(DBCFormer type)
{
    switch (type)
    {
        case FT_BYTE:
            return 1;
        case FT_SHORT:
            return 2;
        case FT_INT:
        case FT_FLOAT:
            return 4;
        case FT_LONG:
            return 8;
        case FT_STRING:
            return sizeof(LocalizedString);
        case FT_STRING_NOT_LOCALIZED:
            return sizeof(char const*);
        default:
            ABORT_MSG("Unsupported column type specified %c", type);
            return 0;
    }
}

// offset of every column (array elements one by one) in a loaded record: the load info lists them in record order
std::vector<uint32> GetLoadedFieldOffsets(DB2LoadInfo const* loadInfo)
{
    std::vector<uint32> offsets(loadInfo->FieldCount);
    uint32 offset = 0;
    for (std::size_t i = 0; i < loadInfo->FieldCount; ++i)
    {
        offsets[i] = offset;
        offset += GetLoadedFieldSize(loadInfo->Fields[i].Type);
    }
    ASSERT(offset == loadInfo->Meta->GetRecordSize());
    return offsets;
}

bool HasFieldNamed(DB2LoadInfo const* loadInfo, char const* name)
{
    for (std::size_t i = 0; i < loadInfo->FieldCount; ++i)
        if (!strcmp(loadInfo->Fields[i].Name, name))
            return true;
    return false;
}
}

void DB2StorageBase::SetFileLoadInfo(DB2LoadInfo const* fileLoadInfo)
{
    ASSERT(!_indexTable, "%s: the file layout must be set before loading", _fileName.c_str());
    _fileLoadInfo = fileLoadInfo;
    _fileFieldMoves.clear();
    if (!_fileLoadInfo)
        return;

    // every column of the file layout must exist in the structure, by name and with the same type
    std::vector<uint32> fileOffsets = GetLoadedFieldOffsets(_fileLoadInfo);
    std::vector<uint32> structOffsets = GetLoadedFieldOffsets(_loadInfo);
    for (std::size_t i = 0; i < _fileLoadInfo->FieldCount; ++i)
    {
        DB2FieldMeta const& fileField = _fileLoadInfo->Fields[i];
        std::size_t j = 0;
        while (j < _loadInfo->FieldCount && strcmp(_loadInfo->Fields[j].Name, fileField.Name) != 0)
            ++j;

        ASSERT(j < _loadInfo->FieldCount, "%s: column %s of the file layout is missing in the structure", _fileName.c_str(), fileField.Name);
        ASSERT(_loadInfo->Fields[j].Type == fileField.Type, "%s: column %s has type %c in the file layout but %c in the structure",
            _fileName.c_str(), fileField.Name, char(fileField.Type), char(_loadInfo->Fields[j].Type));

        _fileFieldMoves.push_back({ .FileOffset = fileOffsets[i], .StructOffset = structOffsets[j], .Size = GetLoadedFieldSize(fileField.Type) });
    }
}

void DB2StorageBase::ConvertToStructLayout()
{
    if (!_fileLoadInfo || !_indexTable)
        return;

    static char const* const emptyString = "";

    // the columns only the structure has stay 0; their texts get an empty string like a loaded text without value
    std::vector<uint32> structOffsets = GetLoadedFieldOffsets(_loadInfo);
    std::vector<std::pair<uint32, DBCFormer>> structOnlyStrings;
    for (std::size_t j = 0; j < _loadInfo->FieldCount; ++j)
    {
        DBCFormer type = _loadInfo->Fields[j].Type;
        if ((type == FT_STRING || type == FT_STRING_NOT_LOCALIZED) && !HasFieldNamed(_fileLoadInfo, _loadInfo->Fields[j].Name))
            structOnlyStrings.emplace_back(structOffsets[j], type);
    }

    uint32 const structRecordSize = _loadInfo->Meta->GetRecordSize();
    std::size_t recordCount = 0;
    for (uint32 i = 0; i < _indexTableSize; ++i)
        if (_indexTable[i])
            ++recordCount;

    char* dataTable = new char[recordCount * structRecordSize];
    memset(dataTable, 0, recordCount * structRecordSize);

    std::size_t record = 0;
    for (uint32 i = 0; i < _indexTableSize; ++i)
    {
        char const* fileRecord = _indexTable[i];
        if (!fileRecord)
            continue;

        char* structRecord = &dataTable[record++ * structRecordSize];
        for (FileFieldMove const& move : _fileFieldMoves)
            memcpy(structRecord + move.StructOffset, fileRecord + move.FileOffset, move.Size);

        for (auto const& [offset, type] : structOnlyStrings)
        {
            if (type == FT_STRING)
            {
                for (char const*& str : reinterpret_cast<LocalizedString*>(structRecord + offset)->Str)
                    str = emptyString;
            }
            else
                *reinterpret_cast<char const**>(structRecord + offset) = emptyString;
        }

        _indexTable[i] = structRecord;
    }

    // the texts stay where they are (_stringPool), only the records move
    delete[] _dataTable;
    delete[] _dataTableEx[0];
    delete[] _dataTableEx[1];
    _dataTable = dataTable;
    _dataTableEx[0] = nullptr;
    _dataTableEx[1] = nullptr;
}
