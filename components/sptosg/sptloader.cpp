#include "sptloader.hpp"

#include <osg/AlphaFunc>
#include <osg/Geometry>
#include <osg/Texture2D>

#include <components/resource/imagemanager.hpp>
#include <components/shader/shadermanager.hpp>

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

        osg::ref_ptr<osg::Vec3Array> vertices = new osg::Vec3Array;
        vertices->push_back(osg::Vec3f(-0.5f, 0.f, 0.f));
        vertices->push_back(osg::Vec3f(0.5f, 0.f, 0.f));
        vertices->push_back(osg::Vec3f(0.5f, 0.f, 1.f));
        vertices->push_back(osg::Vec3f(-0.5f, 0.f, 1.f));
        // Images are top-left origin, so the top edge samples t = 0
        osg::ref_ptr<osg::Vec2Array> texCoords = new osg::Vec2Array;
        texCoords->push_back(osg::Vec2f(0.f, 1.f));
        texCoords->push_back(osg::Vec2f(1.f, 1.f));
        texCoords->push_back(osg::Vec2f(1.f, 0.f));
        texCoords->push_back(osg::Vec2f(0.f, 0.f));
        const osg::Vec3f normal(0.f, -1.f, 0.f);
        const osg::Vec4f color(1.f, 1.f, 1.f, 1.f);
        const osg::Vec4f origin(0.f, 0.f, 0.f, 1.f);
        const osg::Vec3f up(0.f, 0.f, 1.f);
        const osg::Vec4f origins[4] = { origin, origin, origin, origin };
        const osg::Vec3f ups[4] = { up, up, up, up };

        osg::ref_ptr<osg::Geometry> card = new osg::Geometry;
        card->setVertexArray(vertices);
        card->setTexCoordArray(0, texCoords);
        card->setNormalArray(new osg::Vec3Array(osg::Array::BIND_OVERALL, 1, &normal));
        card->setColorArray(new osg::Vec4Array(osg::Array::BIND_OVERALL, 1, &color));
        // Base, width and up axis. Instancing gives each copy its own
        card->setVertexAttribArray(
            Shader::sBillboardOriginAttribute, new osg::Vec4Array(4, origins), osg::Array::BIND_PER_VERTEX);
        card->setVertexAttribArray(
            Shader::sBillboardUpAttribute, new osg::Vec3Array(4, ups), osg::Array::BIND_PER_VERTEX);
        card->addPrimitiveSet(new osg::DrawArrays(GL_TRIANGLE_FAN, 0, 4));
        // Whichever way it turns
        card->setInitialBound(osg::BoundingBox(-0.5f, -0.5f, 0.f, 0.5f, 0.5f, 1.f));
        card->setUserValue("billboard", true);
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
