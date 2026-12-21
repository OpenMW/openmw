#include "esm4npcanimation.hpp"

#include <algorithm>
#include <array>

#include <components/esm4/loadarma.hpp>
#include <components/esm4/loadarmo.hpp>
#include <components/esm4/loadclot.hpp>
#include <components/esm4/loadcrea.hpp>
#include <components/esm4/loadhair.hpp>
#include <components/esm4/loadhdpt.hpp>
#include <components/esm4/loadnpc.hpp>
#include <components/esm4/loadrace.hpp>

#include <components/fg/face.hpp>
#include <components/fg/shape.hpp>
#include <components/misc/resourcehelpers.hpp>
#include <components/resource/resourcesystem.hpp>
#include <components/resource/scenemanager.hpp>
#include <components/sceneutil/visitor.hpp>

#include <osg/MatrixTransform>

#include "../mwbase/environment.hpp"
#include "../mwclass/esm4npc.hpp"
#include "../mwworld/esmstore.hpp"

namespace
{
    static constexpr std::array<VFS::Path::NormalizedView, 2> sTES4BodyMeshes[] = {
        { VFS::Path::NormalizedView("characters/_male/upperbody.nif"),
            VFS::Path::NormalizedView("characters/_male/femaleupperbody.nif") },
        { VFS::Path::NormalizedView("characters/_male/lowerbody.nif"),
            VFS::Path::NormalizedView("characters/_male/femalelowerbody.nif") },
        { VFS::Path::NormalizedView("characters/_male/hand.nif"),
            VFS::Path::NormalizedView("characters/_male/femalehand.nif") },
        { VFS::Path::NormalizedView("characters/_male/foot.nif"),
            VFS::Path::NormalizedView("characters/_male/femalefoot.nif") },
    };

    template <class Record>
    VFS::Path::NormalizedView chooseModel(const Record& rec, bool isFemale)
    {
        if (isFemale && !rec.mModelFemale.empty())
            return rec.mModelFemale.getNormalized();
        return rec.mModelMale.getNormalized();
    }

    osg::Group* makeUnrotatedHead(osg::Group& objectRoot, const SceneUtil::NodeMap& nodeMap, std::string_view headNode)
    {
        const auto head = nodeMap.find(headNode);
        if (head == nodeMap.end())
            return nullptr;

        const osg::NodePathList paths = head->second->getParentalNodePaths(&objectRoot);
        if (paths.empty())
            return nullptr;

        const osg::Quat rest = osg::computeLocalToWorld(paths[0]).getRotate();
        osg::ref_ptr<osg::MatrixTransform> resHead = new osg::MatrixTransform(osg::Matrix::rotate(rest.inverse()));
        head->second->addChild(resHead);
        return resHead.get();
    }

    std::vector<const ESM4::HeadPart*> resolveHeadParts(const std::vector<ESM::FormId>& partIds)
    {
        const MWWorld::Store<ESM4::HeadPart>& store = MWBase::Environment::get().getESMStore()->get<ESM4::HeadPart>();
        std::vector<ESM::FormId> searchList = partIds;
        std::vector<const ESM4::HeadPart*> foundParts;

        for (std::size_t i = 0; i < searchList.size(); ++i)
        {
            if (searchList[i].isZeroOrUnset())
                continue;
            if (std::find(searchList.begin(), searchList.begin() + i, searchList[i]) != searchList.begin() + i)
                continue;
            const ESM4::HeadPart* part = store.search(searchList[i]);
            if (part == nullptr)
            {
                Log(Debug::Error) << "Head part not found: " << ESM::RefId(searchList[i]);
                continue;
            }
            searchList.insert(searchList.end(), part->mExtraParts.begin(), part->mExtraParts.end());
            foundParts.push_back(part);
        }
        return foundParts;
    }

    Fg::FaceBlueprint makeFaceBlueprint(const ESM4::Npc& traits, const ESM4::Race& race, bool isFemale)
    {
        Fg::FaceBlueprint blueprint;
        const bool femaleFace = isFemale && !race.mSymShapeModeCoeffFemale.empty();
        blueprint.mSymShape
            = Fg::addCoefficients(femaleFace ? race.mSymShapeModeCoeffFemale : race.mSymShapeModeCoefficients,
                traits.mSymShapeModeCoefficients);
        blueprint.mAsymShape
            = Fg::addCoefficients(femaleFace ? race.mAsymShapeModeCoeffFemale : race.mAsymShapeModeCoefficients,
                traits.mAsymShapeModeCoefficients);

        const auto addPart = [&](VFS::Path::NormalizedView model) {
            if (!model.empty())
                blueprint.mParts.push_back({ Misc::ResourceHelpers::correctMeshPath(model) });
        };

        // Oblivion genders share head parts, but later games have female-specific
        const bool femaleHead = isFemale && !race.mHeadPartsFemale.empty();
        const std::vector<ESM4::Race::BodyPart>& raceHeadParts = femaleHead ? race.mHeadPartsFemale : race.mHeadParts;

        if (traits.mGameFormat != ESM::GameFormat::TES4)
        {
            for (const ESM4::Race::BodyPart& raceHeadPart : raceHeadParts)
                addPart(VFS::Path::Normalized(raceHeadPart.mMesh));
        }
        else
        {
            for (std::size_t i = 0; i < raceHeadParts.size(); ++i)
            {
                if (isFemale && i == ESM4::Race::TES4_EarMale)
                    continue;
                if (!isFemale && i == ESM4::Race::TES4_EarFemale)
                    continue;
                addPart(VFS::Path::Normalized(raceHeadParts[i].mMesh));
            }
        }

        for (const ESM4::HeadPart* npcHeadPart : resolveHeadParts(traits.mHeadParts))
            addPart(npcHeadPart->mModel.getNormalized());

        ESM::FormId hairId = traits.mHair;
        if (hairId.isZeroOrUnset())
        {
            // Oddly, TES4 skips the default hair even though it has the subrecord
            if (traits.mGameFormat == ESM::GameFormat::FO3 || traits.mGameFormat == ESM::GameFormat::FNV)
                hairId = race.mDefaultHair[isFemale];
            else if (!race.mHairChoices.empty())
                hairId = race.mHairChoices.front();
        }
        if (!hairId.isZeroOrUnset())
        {
            const MWWorld::ESMStore* store = MWBase::Environment::get().getESMStore();
            if (const ESM4::Hair* hair = store->get<ESM4::Hair>().search(hairId))
                addPart(hair->mModel.getNormalized());
            else
                Log(Debug::Error) << "Hair not found: " << ESM::RefId(hairId);
        }
        return blueprint;
    }
}

namespace MWRender
{
    std::unordered_set<VFS::Path::Normalized, VFS::Path::Hash, std::equal_to<>> getESM4ActorModels(
        const MWWorld::ESMStore& store)
    {
        std::unordered_set<VFS::Path::Normalized, VFS::Path::Hash, std::equal_to<>> modelPaths{};
        const auto getMeshPath
            = [](const auto& path) { return Misc::ResourceHelpers::correctMeshPath(VFS::Path::Normalized(path)); };

        const auto addModel = [&](const ESM::Path& model) {
            if (!model.empty())
                modelPaths.insert(getMeshPath(model.getNormalized()));
        };
        const auto addParts = [&](const std::vector<ESM4::Race::BodyPart>& parts) {
            for (const ESM4::Race::BodyPart& part : parts)
                if (!part.mMesh.empty())
                    modelPaths.insert(getMeshPath(part.mMesh));
        };

        for (const auto& meshes : sTES4BodyMeshes)
            for (const auto& mesh : meshes)
                modelPaths.insert(Misc::ResourceHelpers::correctMeshPath(mesh));
        for (const ESM4::Npc& npc : store.get<ESM4::Npc>())
            addModel(npc.mModel);
        for (const ESM4::Creature& creature : store.get<ESM4::Creature>())
            addModel(creature.mModel);
        for (const ESM4::Race& race : store.get<ESM4::Race>())
        {
            addModel(race.mModelMale);
            addModel(race.mModelFemale);
            addParts(race.mHeadParts);
            addParts(race.mHeadPartsFemale);
            addParts(race.mBodyPartsMale);
            addParts(race.mBodyPartsFemale);
        }
        for (const ESM4::Hair& hair : store.get<ESM4::Hair>())
            addModel(hair.mModel);
        for (const ESM4::HeadPart& headPart : store.get<ESM4::HeadPart>())
            addModel(headPart.mModel);

        return modelPaths;
    }

    ESM4NpcAnimation::ESM4NpcAnimation(
        const MWWorld::Ptr& ptr, osg::ref_ptr<osg::Group> parentNode, Resource::ResourceSystem* resourceSystem)
        : Animation(ptr, std::move(parentNode), resourceSystem)
    {
        setObjectRoot(mPtr.getClass().getCorrectedModel(mPtr), true, true, false);
        updateParts();
    }

    void ESM4NpcAnimation::updateParts()
    {
        if (mObjectRoot == nullptr)
            return;
        const ESM4::Npc* traits = MWClass::ESM4Npc::getTraitsRecord(mPtr);
        if (traits == nullptr)
            return;
        switch (traits->mGameFormat)
        {
            case ESM::GameFormat::TES4:
            case ESM::GameFormat::FO3:
            case ESM::GameFormat::FNV:
                updatePartsTES4(*traits);
                break;
            case ESM::GameFormat::TES5:
            case ESM::GameFormat::FO4:
                updatePartsTES5(*traits);
                break;
            default:
                break; // Skip
        }
    }

    void ESM4NpcAnimation::insertPart(VFS::Path::NormalizedView model)
    {
        if (model.empty())
            return;
        mResourceSystem->getSceneManager()->getInstance(
            Misc::ResourceHelpers::correctMeshPath(model), mObjectRoot.get());
    }

    void ESM4NpcAnimation::updatePartsTES4(const ESM4::Npc& traits)
    {
        const ESM4::Race* race = MWClass::ESM4Npc::getRace(mPtr);
        bool isFemale = MWClass::ESM4Npc::isFemale(mPtr);

        // TODO: Body and head parts are placed incorrectly, need to attach to bones

        const std::vector<ESM4::Race::BodyPart>& bodyParts = isFemale ? race->mBodyPartsFemale : race->mBodyPartsMale;
        if (traits.mGameFormat != ESM::GameFormat::TES4)
        {
            for (std::size_t i = 0; i < bodyParts.size(); ++i)
            {
                if (i == ESM4::Race::FO3_UpperBodyTexture)
                    continue;
                insertPart(VFS::Path::Normalized(bodyParts[i].mMesh));
            }
        }
        else
        {
            for (std::size_t i = 0; i < bodyParts.size(); ++i)
            {
                // TES4-specific fallback meshes
                VFS::Path::Normalized mesh(bodyParts[i].mMesh);
                if (mesh.empty() && i < std::size(sTES4BodyMeshes))
                    insertPart(sTES4BodyMeshes[i][isFemale]);
                else
                    insertPart(mesh);
            }
        }

        const ESM4::Npc* modelData = MWClass::ESM4Npc::getModelDataRecord(mPtr);
        Fg::FaceBlueprint blueprint;
        if (modelData != nullptr)
            blueprint = makeFaceBlueprint(*modelData, *race, isFemale);
        else
            blueprint = makeFaceBlueprint(traits, *race, isFemale);
        const Fg::Face face = Fg::buildFace(blueprint, *mResourceSystem);

        if (mHeadSpace == nullptr)
        {
            constexpr std::string_view headNode = "Bip01 Head"; // TES4,FO3,FNV
            mHeadSpace = makeUnrotatedHead(*mObjectRoot, getNodeMap(), headNode);
            if (mHeadSpace == nullptr)
                Log(Debug::Warning) << "ESM4 NPC " << mPtr.getCellRef().getRefId() << " couldn't find a head bone";
        }
        osg::Group* headSpace = mHeadSpace != nullptr ? mHeadSpace.get() : mObjectRoot.get();
        for (const Fg::Face::Part& part : face.mParts)
            (part.mSkinned ? mObjectRoot.get() : headSpace)->addChild(part.mNode);

        for (const ESM4::Armor* armor : MWClass::ESM4Npc::getEquippedArmor(mPtr))
            insertPart(chooseModel(*armor, isFemale));
        for (const ESM4::Clothing* clothing : MWClass::ESM4Npc::getEquippedClothing(mPtr))
            insertPart(chooseModel(*clothing, isFemale));
    }

    void ESM4NpcAnimation::insertHeadParts(
        const std::vector<ESM::FormId>& partIds, std::set<uint32_t>& usedHeadPartTypes)
    {
        const MWWorld::ESMStore* store = MWBase::Environment::get().getESMStore();
        std::vector<ESM::FormId> chosenIds;
        for (ESM::FormId partId : partIds)
        {
            if (partId.isZeroOrUnset())
                continue;
            const ESM4::HeadPart* part = store->get<ESM4::HeadPart>().search(partId);
            if (!part)
            {
                Log(Debug::Error) << "Head part not found: " << ESM::RefId(partId);
                continue;
            }
            if (usedHeadPartTypes.emplace(part->mType).second)
                chosenIds.push_back(partId);
        }
        for (const ESM4::HeadPart* part : resolveHeadParts(chosenIds))
            insertPart(part->mModel.getNormalized());
    }

    void ESM4NpcAnimation::updatePartsTES5(const ESM4::Npc& traits)
    {
        const MWWorld::ESMStore* store = MWBase::Environment::get().getESMStore();

        const ESM4::Race* race = MWClass::ESM4Npc::getRace(mPtr);
        bool isFemale = MWClass::ESM4Npc::isFemale(mPtr);

        std::vector<const ESM4::ArmorAddon*> armorAddons;

        auto findArmorAddons = [&](const ESM4::Armor* armor) {
            std::vector<std::pair<const ESM4::Armor::AddonRef*, const ESM4::ArmorAddon*>> compatibleAddons;

            // Reduce to the subset of compatible addons
            for (const ESM4::Armor::AddonRef& ref : armor->mAddonRefs)
            {
                const ESM::FormId armaId = ref.mId;
                if (armaId.isZeroOrUnset())
                    continue;
                const ESM4::ArmorAddon* arma = store->get<ESM4::ArmorAddon>().search(armaId);
                if (!arma)
                {
                    Log(Debug::Error) << "ArmorAddon not found: " << ESM::RefId(armaId);
                    continue;
                }
                bool compatibleRace = arma->mRacePrimary == traits.mRace;
                for (auto r : arma->mRaces)
                    if (r == traits.mRace)
                        compatibleRace = true;
                if (compatibleRace)
                    compatibleAddons.emplace_back(&ref, arma);
            }

            // FIXME: If the armor has an object mod, use its addon index instead of the
            // base index. There are armors that have a base of 0 and no group 0, so they
            // won't be shown until we get the index from a future OMOD record loader.
            const std::uint16_t targetIndex = armor->mBaseAddonIndex;
            std::uint16_t activeGroup = 0;
            if (targetIndex > 0)
            {
                for (const auto& [ref, arma] : compatibleAddons)
                {
                    if (ref->mIndex == targetIndex)
                    {
                        activeGroup = targetIndex;
                        break;
                    }
                    if (ref->mIndex < targetIndex && ref->mIndex > activeGroup)
                        activeGroup = ref->mIndex;
                }
            }

            // Find addons for group 0 and the active group, if any
            for (const auto& [ref, arma] : compatibleAddons)
                if (ref->mIndex == 0 || ref->mIndex == activeGroup)
                    armorAddons.push_back(arma);
        };

        for (const ESM4::Armor* armor : MWClass::ESM4Npc::getEquippedArmor(mPtr))
            findArmorAddons(armor);
        if (!traits.mWornArmor.isZeroOrUnset())
        {
            if (const ESM4::Armor* armor = store->get<ESM4::Armor>().search(traits.mWornArmor))
                findArmorAddons(armor);
            else
                Log(Debug::Error) << "Worn armor not found: " << ESM::RefId(traits.mWornArmor);
        }
        if (!race->mSkin.isZeroOrUnset())
        {
            if (const ESM4::Armor* armor = store->get<ESM4::Armor>().search(race->mSkin))
                findArmorAddons(armor);
            else
                Log(Debug::Error) << "Skin not found: " << ESM::RefId(race->mSkin);
        }

        if (isFemale)
            std::sort(armorAddons.begin(), armorAddons.end(),
                [](auto x, auto y) { return x->mFemalePriority > y->mFemalePriority; });
        else
            std::sort(armorAddons.begin(), armorAddons.end(),
                [](auto x, auto y) { return x->mMalePriority > y->mMalePriority; });

        uint32_t bodySlots, hairSlots, usedParts = 0;
        if (traits.mGameFormat == ESM::GameFormat::TES5)
        {
            bodySlots = ESM4::Armor::TES5_Body;
            hairSlots = ESM4::Armor::TES5_Hair;
        }
        else
        {
            bodySlots = ESM4::Armor::FO4_Body;
            hairSlots = ESM4::Armor::FO4_HairTop | ESM4::Armor::FO4_HairLong;
        }

        for (const ESM4::ArmorAddon* arma : armorAddons)
        {
            const uint32_t covers = arma->mBodyTemplate.bodyPart;
            // if body is already covered, skip to avoid clipping
            if (covers & usedParts & bodySlots)
                continue;
            // if covers at least something that wasn't covered before - add model
            if (covers & ~usedParts)
            {
                usedParts |= covers;
                insertPart(chooseModel(*arma, isFemale));
            }
        }

        std::set<uint32_t> usedHeadPartTypes;
        if (usedParts & hairSlots)
            usedHeadPartTypes.insert(ESM4::HeadPart::Type_Hair);
        insertHeadParts(traits.mHeadParts, usedHeadPartTypes);
        insertHeadParts(isFemale ? race->mHeadPartIdsFemale : race->mHeadPartIdsMale, usedHeadPartTypes);
    }
}
