#include "sptloader.hpp"

#include <osg/AlphaFunc>
#include <osg/Group>
#include <osg/Texture2D>

#include <components/resource/imagemanager.hpp>
#include <components/sceneutil/billboardgeometry.hpp>

namespace SptOsg
{
    unsigned int Loader::sBillboardNodeMask = ~0u;

    void Loader::setBillboardNodeMask(unsigned int mask)
    {
        sBillboardNodeMask = mask;
    }

    // The original engine generates the tree from the .spt at run time. Until that is reimplemented, stand in with
    // the tree's billboard image on a unit card, base at the origin. The objects shader turns it about Z to face the
    // camera, and object paging draws all copies of it in a chunk as one instanced draw. The TREE record's billboard
    // size scales it.
    osg::ref_ptr<osg::Node> Loader::load(
        const Spt::SPTFile& file, VFS::Path::NormalizedView path, Resource::ImageManager* imageManager)
    {
        VFS::Path::Normalized imagePath("textures/trees/billboards");
        imagePath /= std::string(path.stem()) + ".dds";
        osg::ref_ptr<osg::Texture2D> texture = new osg::Texture2D(imageManager->getImage(imagePath));
        texture->setWrap(osg::Texture::WRAP_S, osg::Texture::CLAMP_TO_EDGE);
        texture->setWrap(osg::Texture::WRAP_T, osg::Texture::CLAMP_TO_EDGE);

        osg::ref_ptr<SceneUtil::BillboardGeometry> card = new SceneUtil::BillboardGeometry;
        card->setNodeMask(sBillboardNodeMask);

        osg::StateSet* stateset = card->getOrCreateStateSet();
        stateset->setTextureAttribute(0, texture);
        stateset->setAttributeAndModes(new osg::AlphaFunc(osg::AlphaFunc::GEQUAL, 128.f / 255.f));

        // Placed copies of a model get their own copy of its root, so keep the card below it to share it between them
        osg::ref_ptr<osg::Group> root = new osg::Group;
        root->addChild(card);
        return root;
    }
}
