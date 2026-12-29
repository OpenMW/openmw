#ifndef OPENMW_COMPONENTS_SCENEUTIL_TEXTURETYPE_H
#define OPENMW_COMPONENTS_SCENEUTIL_TEXTURETYPE_H

#include <osg/StateAttribute>

#include <algorithm>
#include <iterator>
#include <string_view>

namespace SceneUtil
{
    // The type bound to the given texture used by the ShaderVisitor to distinguish between them
    class TextureType : public osg::StateAttribute
    {
    public:
        TextureType() = default;

        TextureType(const std::string& name) { setName(name); }

        TextureType(const TextureType& copy, const osg::CopyOp& copyop = osg::CopyOp::SHALLOW_COPY)
            : StateAttribute(copy, copyop)
        {
        }

        static const osg::StateAttribute::Type AttributeType = static_cast<osg::StateAttribute::Type>(69);
        META_StateAttribute(SceneUtil, TextureType, AttributeType)

        bool isTextureAttribute() const override { return true; }

        int compare(const osg::StateAttribute& sa) const override
        {
            COMPARE_StateAttribute_Types(TextureType, sa);
            COMPARE_StateAttribute_Parameter(_name);
            return 0;
        }
    };

    // This list is used both for detecting known texture types and setting the shader defines.
    // Normal height maps get sent to the shader as a normal map, so they must be detected separately.
    inline constexpr std::string_view sDefaultTextureTypes[] = {
        "diffuseMap",
        "normalMap",
        "emissiveMap",
        "darkMap",
        "detailMap",
        "envMap",
        "specularMap",
        "decalMap",
        "bumpMap",
        "glossMap",
    };
    inline bool isTextureTypeRecognized(std::string_view type)
    {
        if (std::find(std::begin(sDefaultTextureTypes), std::end(sDefaultTextureTypes), type)
            != std::end(sDefaultTextureTypes))
            return true;
        else
            return type == "normalHeightMap";
    }
}
#endif
