#include "loadsopm.hpp"

#include <stdexcept>

#include "reader.hpp"

void ESM4::SoundOutputModel::load(ESM4::Reader& reader)
{
    mId = reader.getFormIdFromHeader();
    mFlags = reader.hdr().record.flags;

    while (reader.getSubRecordHeader())
    {
        const ESM4::SubRecordHeader& subHdr = reader.subRecordHeader();
        switch (subHdr.typeId)
        {
            case ESM::fourCC("EDID"):
                reader.getZString(mEditorId);
                break;
            case ESM::fourCC("ANAM"): // only TES5
                reader.skipSubRecordData(4);
                reader.get(mMinDistance);
                reader.get(mMaxDistance);
                reader.skipSubRecordData(5); // curve
                reader.skipSubRecordData(3); // unknown
                break;
            case ESM::fourCC("ATTN"): // only FO4
                reader.get(mFadeInStart);
                reader.get(mFadeInEnd);
                reader.get(mMinDistance); // Note: closest equivalent to fadeout start
                reader.get(mMaxDistance); // Note: closest equivalent to fadeout end
                reader.skipSubRecordData(4); // fadein curve
                reader.skipSubRecordData(4); // fadeout curve
                break;
            case ESM::fourCC("NAM1"):
                reader.get(mOutputFlags);
                reader.skipSubRecordData(2); // unknown
                reader.get(mReverbSendPercent);
                break;
            case ESM::fourCC("VNAM"): // only FO4
                reader.get(mStaticAttenuation);
                break;
            case ESM::fourCC("MNAM"):
                reader.get(mOutputType);
                break;
            case ESM::fourCC("CNAM"): // TES5: unused
            case ESM::fourCC("FNAM"): // TES5: unknown
            case ESM::fourCC("SNAM"): // TES5: unknown
            case ESM::fourCC("ONAM"): // TES5, FO4: output values
            case ESM::fourCC("ENAM"): // FO4: effect chain
                reader.skipSubRecordData();
                break;
            default:
                throw std::runtime_error("ESM4::SOPM::load - Unknown subrecord " + ESM::printName(subHdr.typeId));
        }
    }
}
