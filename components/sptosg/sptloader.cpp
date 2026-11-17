#include "sptloader.hpp"

#include <osg/AlphaFunc>
#include <osg/Billboard>
#include <osg/Geometry>
#include <osg/Texture2D>

#include <components/resource/imagemanager.hpp>

namespace SptOsg
{
    unsigned int Loader::sBillboardNodeMask = ~0u;

    void Loader::setBillboardNodeMask(unsigned int mask)
    {
        sBillboardNodeMask = mask;
    }

    // The original engine generates the tree from the .spt at run time. Until that is reimplemented, stand in with
    // the tree's billboard image on a unit square, base at the origin, turned about Z to face the camera. The TREE
    // record's billboard size scales it.
    osg::ref_ptr<osg::Node> Loader::load(
        const Spt::SPTFile& file, VFS::Path::NormalizedView path, Resource::ImageManager* imageManager)
    {
        VFS::Path::Normalized imagePath("textures/trees/billboards");
        imagePath /= std::string(path.stem()) + ".dds";
        osg::ref_ptr<osg::Texture2D> texture = new osg::Texture2D(imageManager->getImage(imagePath));
        texture->setWrap(osg::Texture::WRAP_S, osg::Texture::CLAMP_TO_EDGE);
        texture->setWrap(osg::Texture::WRAP_T, osg::Texture::CLAMP_TO_EDGE);

        // Images are top-left origin, so the top edge samples t = 0
        osg::ref_ptr<osg::Geometry> quad = osg::createTexturedQuadGeometry(
            osg::Vec3f(-0.5f, 0.f, 0.f), osg::Vec3f(1.f, 0.f, 0.f), osg::Vec3f(0.f, 0.f, 1.f), 0.f, 1.f, 1.f, 0.f);
        osg::StateSet* stateset = quad->getOrCreateStateSet();
        stateset->setTextureAttribute(0, texture);
        stateset->setAttributeAndModes(new osg::AlphaFunc(osg::AlphaFunc::GEQUAL, 128.f / 255.f));

        osg::ref_ptr<osg::Billboard> billboard = new osg::Billboard;
        billboard->setMode(osg::Billboard::AXIAL_ROT);
        billboard->setAxis(osg::Vec3f(0.f, 0.f, 1.f));
        billboard->setNormal(osg::Vec3f(0.f, -1.f, 0.f));
        billboard->addDrawable(quad);
        billboard->setNodeMask(sBillboardNodeMask);

        // Object paging copies the children of the root, so the billboard can't be the root itself
        osg::ref_ptr<osg::Group> root = new osg::Group;
        root->addChild(billboard);
        return root;
    }
}
