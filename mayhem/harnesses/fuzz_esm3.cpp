// TES3 plugins (.esm/.esp/.omwaddon): the record loop of apps/esmtool's `dump` mode, using
// esmtool's own record factory (EsmTool::RecordBase::create -> ESM::X::load for every TES3 record
// type), plus walking each CELL's references as esmtool's --loadcells does.
#include "common.hpp"

#include "../../apps/esmtool/record.hpp"

#include <components/esm3/cellref.hpp>
#include <components/esm3/esmreader.hpp>
#include <components/esm3/loadcell.hpp>
#include <components/toutf8/toutf8.hpp>

#include <exception>

extern "C" int LLVMFuzzerInitialize(int*, char***)
{
    FuzzOpenMW::quietLogs();
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    ESM::ESMReader esm;
    ToUTF8::Utf8Encoder encoder(ToUTF8::WINDOWS_1252);
    esm.setEncoder(&encoder);
    try
    {
        esm.open(FuzzOpenMW::memStream(data, size), "fuzz.esp");
        while (esm.hasMoreRecs())
        {
            const ESM::NAME n = esm.getRecName();
            uint32_t flags;
            esm.getRecHeader(flags);
            auto record = EsmTool::RecordBase::create(n);
            if (record == nullptr)
            {
                esm.skipRecord();
                continue;
            }
            record->setFlags(static_cast<int>(flags));
            record->load(esm);
            (void)record->getId();
            if (record->getType().toInt() == ESM::REC_CELL)
            {
                ESM::Cell& cell = record->cast<ESM::Cell>()->get();
                cell.restore(esm, 0);
                ESM::CellRef ref;
                bool deleted = false;
                ESM::MovedCellRef movedCellRef;
                bool moved = false;
                while (cell.getNextRef(esm, ref, deleted, movedCellRef, moved))
                {
                }
            }
        }
    }
    catch (const std::exception&)
    {
    }
    return 0;
}
