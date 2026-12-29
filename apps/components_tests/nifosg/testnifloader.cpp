#include "../nif/node.hpp"

#include <components/nif/controller.hpp>
#include <components/nif/data.hpp>
#include <components/nif/node.hpp>
#include <components/nif/particle.hpp>
#include <components/nif/property.hpp>
#include <components/nif/texture.hpp>
#include <components/nifosg/nifloader.hpp>
#include <components/resource/bgsmfilemanager.hpp>
#include <components/resource/imagemanager.hpp>
#include <components/sceneutil/material.hpp>
#include <components/sceneutil/serialize.hpp>
#include <components/sceneutil/visitor.hpp>
#include <components/testing/util.hpp>
#include <components/vfs/manager.hpp>

#include <gmock/gmock.h>
#include <gtest/gtest.h>

#include <osgDB/Registry>
#include <osgParticle/ParticleSystem>

#include <array>
#include <limits>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace
{
    using namespace testing;
    using namespace NifOsg;
    using namespace Nif::Testing;

    constexpr VFS::Path::NormalizedView testNif("test.nif");

    struct BaseNifOsgLoaderTest
    {
        VFS::Manager mVfs;
        Resource::ImageManager mImageManager{ &mVfs, 0 };
        Resource::BgsmFileManager mMaterialManager{ &mVfs, 0 };
        const osgDB::ReaderWriter* mReaderWriter = osgDB::Registry::instance()->getReaderWriterForExtension("osgt");
        osg::ref_ptr<osgDB::Options> mOptions = new osgDB::Options;

        BaseNifOsgLoaderTest()
        {
            SceneUtil::registerSerializers();

            if (mReaderWriter == nullptr)
                throw std::runtime_error("osgt reader writer is not found");

            mOptions->setPluginStringData("fileType", "Ascii");
            mOptions->setPluginStringData("WriteImageHint", "UseExternal");
        }

        std::string serialize(const osg::Node& node) const
        {
            std::stringstream stream;
            mReaderWriter->writeNode(node, stream, mOptions);
            std::string result;
            for (std::string line; std::getline(stream, line);)
            {
                if (line.starts_with('#'))
                    continue;
                line.erase(line.find_last_not_of(" \t\n\r\f\v") + 1);
                result += line;
                result += '\n';
            }
            return result;
        }
    };

    struct NifOsgLoaderTest : Test, BaseNifOsgLoaderTest
    {
    };

    TEST_F(NifOsgLoaderTest, shouldLoadFileWithDefaultNode)
    {
        Nif::NiAVObject node;
        init(node);
        Nif::NIFFile file(testNif);
        file.mRoots.push_back(&node);
        auto result = Loader::load(file, &mImageManager, &mMaterialManager);
        EXPECT_EQ(serialize(*result), R"(
osg::Group {
  UniqueID 1
  DataVariance STATIC
  UserDataContainer TRUE {
    osg::DefaultUserDataContainer {
      UniqueID 2
      UDC_UserObjects 1 {
        osg::StringValueObject {
          UniqueID 3
          Name "fileHash"
        }
      }
    }
  }
  Children 1 {
    osg::Group {
      UniqueID 4
      DataVariance STATIC
      UserDataContainer TRUE {
        osg::DefaultUserDataContainer {
          UniqueID 5
          UDC_UserObjects 1 {
            osg::UIntValueObject {
              UniqueID 6
              Name "recordIndex"
              Value 4294967295
            }
          }
        }
      }
    }
  }
}
)");
    }

    std::string formatOsgNodeForBSShaderProperty(std::string_view shaderPrefix)
    {
        std::ostringstream oss;
        oss << R"(
osg::Group {
  UniqueID 1
  DataVariance STATIC
  UserDataContainer TRUE {
    osg::DefaultUserDataContainer {
      UniqueID 2
      UDC_UserObjects 1 {
        osg::StringValueObject {
          UniqueID 3
          Name "fileHash"
        }
      }
    }
  }
  Children 1 {
    osg::Group {
      UniqueID 4
      DataVariance STATIC
      UserDataContainer TRUE {
        osg::DefaultUserDataContainer {
          UniqueID 5
          UDC_UserObjects 2 {
            osg::UIntValueObject {
              UniqueID 6
              Name "recordIndex"
              Value 4294967295
            }
            osg::StringValueObject {
              UniqueID 7
              Name "shaderPrefix"
              Value ")"
            << shaderPrefix << R"("
            }
          }
        }
      }
      StateSet TRUE {
        osg::StateSet {
          UniqueID 8
        }
      }
    }
  }
}
)";
        return oss.str();
    }

    std::string formatOsgNodeForBSLightingShaderProperty(std::string_view shaderPrefix)
    {
        std::ostringstream oss;
        oss << R"(
osg::Group {
  UniqueID 1
  DataVariance STATIC
  UserDataContainer TRUE {
    osg::DefaultUserDataContainer {
      UniqueID 2
      UDC_UserObjects 1 {
        osg::StringValueObject {
          UniqueID 3
          Name "fileHash"
        }
      }
    }
  }
  Children 1 {
    osg::Group {
      UniqueID 4
      DataVariance STATIC
      UserDataContainer TRUE {
        osg::DefaultUserDataContainer {
          UniqueID 5
          UDC_UserObjects 2 {
            osg::UIntValueObject {
              UniqueID 6
              Name "recordIndex"
              Value 4294967295
            }
            osg::StringValueObject {
              UniqueID 7
              Name "shaderPrefix"
              Value ")"
            << shaderPrefix << R"("
            }
          }
        }
      }
      StateSet TRUE {
        osg::StateSet {
          UniqueID 8
          ModeList 1 {
            GL_DEPTH_TEST ON
          }
          AttributeList 1 {
            osg::Depth {
              UniqueID 9
              Function LEQUAL
            }
            Value OFF
          }
        }
      }
    }
  }
}
)";
        return oss.str();
    }

    struct ShaderPrefixParams
    {
        unsigned int mShaderType;
        std::string_view mExpectedShaderPrefix;
    };

    struct NifOsgLoaderBSShaderPrefixTest : TestWithParam<ShaderPrefixParams>, BaseNifOsgLoaderTest
    {
        static constexpr std::array sParams = {
            ShaderPrefixParams{ static_cast<unsigned int>(Nif::BSShaderType::ShaderType_Default), "bs/default" },
            ShaderPrefixParams{ static_cast<unsigned int>(Nif::BSShaderType::ShaderType_NoLighting), "bs/nolighting" },
            ShaderPrefixParams{ static_cast<unsigned int>(Nif::BSShaderType::ShaderType_Tile), "bs/default" },
            ShaderPrefixParams{ std::numeric_limits<unsigned int>::max(), "bs/default" },
        };
    };

    TEST_P(NifOsgLoaderBSShaderPrefixTest, shouldAddShaderPrefix)
    {
        Nif::NiAVObject node;
        init(node);
        Nif::BSShaderPPLightingProperty property;
        property.mRecordType = Nif::RC_BSShaderPPLightingProperty;
        property.mTextureSet = nullptr;
        property.mController = nullptr;
        property.mType = GetParam().mShaderType;
        node.mProperties.push_back(Nif::RecordPtrT<Nif::NiProperty>(&property));
        Nif::NIFFile file(testNif);
        file.mRoots.push_back(&node);
        auto result = Loader::load(file, &mImageManager, &mMaterialManager);
        EXPECT_EQ(serialize(*result), formatOsgNodeForBSShaderProperty(GetParam().mExpectedShaderPrefix));
    }

    INSTANTIATE_TEST_SUITE_P(Params, NifOsgLoaderBSShaderPrefixTest, ValuesIn(NifOsgLoaderBSShaderPrefixTest::sParams));

    struct NifOsgLoaderBSLightingShaderPrefixTest : TestWithParam<ShaderPrefixParams>, BaseNifOsgLoaderTest
    {
        static constexpr std::array sParams = {
            ShaderPrefixParams{
                static_cast<unsigned int>(Nif::BSLightingShaderType::ShaderType_Default), "bs/default" },
            ShaderPrefixParams{ static_cast<unsigned int>(Nif::BSLightingShaderType::ShaderType_Cloud), "bs/default" },
            ShaderPrefixParams{ std::numeric_limits<unsigned int>::max(), "bs/default" },
        };
    };

    TEST_P(NifOsgLoaderBSLightingShaderPrefixTest, shouldAddShaderPrefix)
    {
        Nif::NiAVObject node;
        init(node);
        Nif::BSLightingShaderProperty property;
        property.mRecordType = Nif::RC_BSLightingShaderProperty;
        property.mTextureSet = nullptr;
        property.mController = nullptr;
        property.mType = GetParam().mShaderType;
        property.mShaderFlags1 |= Nif::BSShaderFlags1::BSSFlag1_DepthTest;
        property.mShaderFlags2 |= Nif::BSShaderFlags2::BSSFlag2_DepthWrite;
        node.mProperties.push_back(Nif::RecordPtrT<Nif::NiProperty>(&property));
        Nif::NIFFile file(testNif);
        file.mRoots.push_back(&node);
        auto result = Loader::load(file, &mImageManager, &mMaterialManager);
        EXPECT_EQ(serialize(*result), formatOsgNodeForBSLightingShaderProperty(GetParam().mExpectedShaderPrefix));
    }

    INSTANTIATE_TEST_SUITE_P(
        Params, NifOsgLoaderBSLightingShaderPrefixTest, ValuesIn(NifOsgLoaderBSLightingShaderPrefixTest::sParams));

    TEST_F(NifOsgLoaderTest, shouldApplyAgeAffectorsToSavedParticlesOnLoad)
    {
        Nif::NiColorData colorData;
        colorData.mKeyMap = std::make_shared<Nif::Vector4KeyMap>();
        colorData.mKeyMap->mInterpolationType = Nif::InterpolationType_Linear;
        colorData.mKeyMap->mKeys.push_back({ 0.f, { osg::Vec4f(1.f, 1.f, 1.f, 1.f), {}, {} } });
        colorData.mKeyMap->mKeys.push_back({ 1.f, { osg::Vec4f(0.2f, 0.2f, 0.2f, 0.f), {}, {} } });

        Nif::NiParticleColorModifier color;
        color.mRecordType = Nif::RC_NiParticleColorModifier;
        color.mNext = nullptr;
        color.mController = nullptr;
        color.mData = &colorData;

        Nif::NiParticleGrowFade growFade;
        growFade.mRecordType = Nif::RC_NiParticleGrowFade;
        growFade.mNext = &color;
        growFade.mController = nullptr;
        growFade.mGrowTime = 1.f;
        growFade.mFadeTime = 0.f;

        Nif::NiParticlesData data;
        data.mNumParticles = 2;
        data.mActiveCount = 2;
        data.mVertices = { osg::Vec3f(0.f, 0.f, 0.f), osg::Vec3f(10.f, 0.f, 0.f) };
        data.mBoundingSphere = osg::BoundingSpheref(osg::Vec3f(), 10.f);

        for (const bool emits : { true, false })
        {
            SCOPED_TRACE(emits ? "emits" : "emits nothing");

            Nif::NiNode root;
            init(root);
            root.mRecordType = Nif::RC_NiNode;
            root.mRecordIndex = 0;

            Nif::NiParticleSystemController controller{};
            init(controller);
            controller.mRecordType = Nif::RC_NiParticleSystemController;
            controller.mFlags = Nif::NiTimeController::Flag_Active;
            controller.mInitialColor = osg::Vec4f(1.f, 1.f, 1.f, 1.f);
            controller.mInitialSize = 4.f;
            controller.mEmitter = emits ? &root : nullptr;
            controller.mModifier = &growFade;
            controller.mCollider = nullptr;
            for (const float age : { 0.5f, 1.5f })
            {
                Nif::NiParticleInfo& info = controller.mParticles.emplace_back();
                info.mAge = age;
                info.mLifespan = 2.f;
                info.mCode = static_cast<uint16_t>(controller.mParticles.size() - 1);
            }

            Nif::NiParticles particles;
            init(particles);
            particles.mRecordType = Nif::RC_NiParticles;
            particles.mRecordIndex = 1;
            particles.mData = Nif::NiGeometryDataPtr(&data);
            particles.mController = &controller;
            root.mChildren.push_back(Nif::NiAVObjectPtr(&particles));

            Nif::NIFFile file(testNif);
            file.mRoots.push_back(&root);
            auto result = Loader::load(file, &mImageManager, &mMaterialManager);

            SceneUtil::FindByClassVisitor find("ParticleSystem");
            result->accept(find);
            ASSERT_EQ(find.mFoundNodes.size(), 1u);
            const auto& system = static_cast<const osgParticle::ParticleSystem&>(*find.mFoundNodes.front());
            ASSERT_EQ(system.numParticles(), 2);

            // Age 0.5 of 2: colour 1 - 0.8 * 0.25 = 0.8, alpha 0.75, size 4 * 0.5 / 1 = 2
            const osgParticle::Particle& young = *system.getParticle(0);
            EXPECT_FLOAT_EQ(young.getCurrentColor().r(), 0.8f);
            EXPECT_FLOAT_EQ(young.getCurrentAlpha(), 0.75f);
            EXPECT_FLOAT_EQ(young.getCurrentSize(), 2.f);

            // Age 1.5 of 2: colour 1 - 0.8 * 0.75 = 0.4, alpha 0.25, fully grown so size 4
            const osgParticle::Particle& old = *system.getParticle(1);
            EXPECT_FLOAT_EQ(old.getCurrentColor().r(), 0.4f);
            EXPECT_FLOAT_EQ(old.getCurrentAlpha(), 0.25f);
            EXPECT_FLOAT_EQ(old.getCurrentSize(), 4.f);
        }
    }

    TEST_F(NifOsgLoaderTest, ppLightingShouldIgnoreVertexAlpha)
    {
        Nif::BSShaderPPLightingProperty property;
        property.mRecordType = Nif::RC_BSShaderPPLightingProperty;
        property.mTextureSet = nullptr;
        property.mController = nullptr;

        Nif::NiTriShapeData data;
        data.mRecordType = Nif::RC_NiTriShapeData;
        data.mVertices = { osg::Vec3f(0, 0, 0), osg::Vec3f(1, 0, 0), osg::Vec3f(0, 1, 0) };
        data.mColors.assign(3, osg::Vec4f(1.f, 1.f, 1.f, 0.5f));
        data.mNumTriangles = 1;
        data.mTriangles = { 0, 1, 2 };

        Nif::NiTriShape shape;
        init(shape);
        shape.mShaderProperty = Nif::BSShaderPropertyPtr(nullptr);
        shape.mAlphaProperty = Nif::NiAlphaPropertyPtr(nullptr);
        shape.mData = Nif::NiGeometryDataPtr(&data);
        shape.mProperties.push_back(Nif::RecordPtrT<Nif::NiProperty>(&property));

        Nif::NIFFile file(testNif);
        file.mRoots.push_back(&shape);
        auto result = Loader::load(file, &mImageManager, &mMaterialManager);

        const osg::StateSet* stateSet = result->asGroup()->getChild(0)->getStateSet();
        ASSERT_NE(stateSet, nullptr);
        const auto* material
            = static_cast<const SceneUtil::Material*>(stateSet->getAttribute(osg::StateAttribute::MATERIAL));
        ASSERT_NE(material, nullptr);
        EXPECT_EQ(material->getVertexColorMode(), SceneUtil::VertexColorModes::AmbientAndDiffuseNoAlpha);
    }

    struct NifOsgLoaderMaterialTest : NifOsgLoaderTest
    {
        TestingOpenMW::VFSTestFile mTexture{ "" };
        std::unique_ptr<VFS::Manager> mTextures = TestingOpenMW::createTestVFS({
            { VFS::Path::NormalizedView("textures/plain.dds"), &mTexture },
            { VFS::Path::NormalizedView("textures/bumpy.dds"), &mTexture },
            { VFS::Path::NormalizedView("textures/bumpy_n.dds"), &mTexture },
        });
        Resource::ImageManager mTextureManager{ mTextures.get(), 0 };

        osg::ref_ptr<const SceneUtil::Material> loadMaterial(const std::string& texture, std::uint32_t userVersion = 11,
            std::uint32_t bethVersion = 11, std::uint32_t version = Nif::NIFFile::VER_OB)
        {
            Nif::NiMaterialProperty material;
            material.mRecordType = Nif::RC_NiMaterialProperty;
            material.mController = nullptr;
            material.mAmbient = osg::Vec3f(0.f, 0.f, 0.f);
            material.mDiffuse = osg::Vec3f(0.f, 0.f, 0.f);
            material.mSpecular = osg::Vec3f(1.f, 0.f, 0.f);
            material.mEmissive = osg::Vec3f(0.f, 1.f, 0.f);
            material.mGlossiness = 30.f;
            material.mAlpha = 0.5f;

            Nif::NiSourceTexture source;
            source.mRecordType = Nif::RC_NiSourceTexture;
            source.mExternal = true;
            source.mFile = texture;

            Nif::NiTexturingProperty texturing;
            texturing.mRecordType = Nif::RC_NiTexturingProperty;
            texturing.mController = nullptr;
            texturing.mTextures.resize(1);
            texturing.mTextures[0].mEnabled = true;
            texturing.mTextures[0].mSourceTexture = Nif::NiSourceTexturePtr(&source);
            texturing.mTextures[0].mClamp = 3;
            texturing.mTextures[0].mUVSet = 0;

            Nif::NiTriShapeData data;
            data.mRecordType = Nif::RC_NiTriShapeData;
            data.mVertices = { osg::Vec3f(0, 0, 0), osg::Vec3f(1, 0, 0), osg::Vec3f(0, 1, 0) };
            data.mNumTriangles = 1;
            data.mTriangles = { 0, 1, 2 };

            Nif::NiTriShape shape;
            init(shape);
            shape.mShaderProperty = Nif::BSShaderPropertyPtr(nullptr);
            shape.mAlphaProperty = Nif::NiAlphaPropertyPtr(nullptr);
            shape.mData = Nif::NiGeometryDataPtr(&data);
            shape.mProperties.push_back(Nif::RecordPtrT<Nif::NiProperty>(&material));
            shape.mProperties.push_back(Nif::RecordPtrT<Nif::NiProperty>(&texturing));

            Nif::NIFFile file(testNif);
            file.mVersion = version;
            file.mUserVersion = userVersion;
            file.mBethVersion = bethVersion;
            file.mRoots.push_back(&shape);
            auto result = Loader::load(file, &mTextureManager, &mMaterialManager);

            const osg::StateSet* stateSet = result->asGroup()->getChild(0)->getStateSet();
            if (stateSet == nullptr)
                return nullptr;
            return static_cast<const SceneUtil::Material*>(stateSet->getAttribute(osg::StateAttribute::MATERIAL));
        }
    };

    TEST_F(NifOsgLoaderMaterialTest, oblivionShouldOnlyUseEmissiveGlossinessAndAlphaWithNormalMap)
    {
        const osg::ref_ptr<const SceneUtil::Material> material = loadMaterial("textures\\Bumpy.dds");
        ASSERT_NE(material, nullptr);
        EXPECT_EQ(material->getAmbient(), osg::Vec4f(1.f, 1.f, 1.f, 1.f));
        EXPECT_EQ(material->getDiffuse(), osg::Vec4f(1.f, 1.f, 1.f, 0.5f));
        EXPECT_EQ(material->getSpecular(), osg::Vec4f(1.f, 1.f, 1.f, 1.f));
        EXPECT_EQ(material->getEmission(), osg::Vec4f(0.f, 1.f, 0.f, 1.f));
        EXPECT_EQ(material->getShininess(), 30.f);
    }

    TEST_F(NifOsgLoaderMaterialTest, oblivionShouldUseAmbientAndDiffuseButNoSpecularWithoutNormalMap)
    {
        const osg::ref_ptr<const SceneUtil::Material> material = loadMaterial("textures\\plain.dds");
        ASSERT_NE(material, nullptr);
        EXPECT_EQ(material->getAmbient(), osg::Vec4f(0.f, 0.f, 0.f, 1.f));
        EXPECT_EQ(material->getDiffuse(), osg::Vec4f(0.f, 0.f, 0.f, 0.5f));
        EXPECT_EQ(material->getSpecular(), osg::Vec4f(0.f, 0.f, 0.f, 0.f));
        EXPECT_EQ(material->getEmission(), osg::Vec4f(0.f, 1.f, 0.f, 1.f));
    }

    TEST_F(NifOsgLoaderMaterialTest, postOblivionFileShouldUseItsMaterialWithNormalMap)
    {
        const osg::ref_ptr<const SceneUtil::Material> material
            = loadMaterial("textures\\bumpy.dds", 0, 0, Nif::NIFFile::VER_BGS);
        ASSERT_NE(material, nullptr);
        EXPECT_EQ(material->getAmbient(), osg::Vec4f(0.f, 0.f, 0.f, 1.f));
        EXPECT_EQ(material->getDiffuse(), osg::Vec4f(0.f, 0.f, 0.f, 0.5f));
        EXPECT_EQ(material->getSpecular(), osg::Vec4f(1.f, 0.f, 0.f, 1.f));
    }
}
