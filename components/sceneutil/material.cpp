#include "material.hpp"

#include <algorithm>

#include <osg/State>
#include <osg/StateSet>
#include <osg/Uniform>
namespace SceneUtil
{
    Material::Material(const MaterialConfig& config)
        : osg::StateAttribute()
        , mConfig(config)
        , mDiffuse(new osg::Uniform("material.diffuse", mConfig.mDiffuse))
        , mAmbient(new osg::Uniform("material.ambient", mConfig.mAmbient))
        , mSpecular(new osg::Uniform("material.specular", mConfig.mSpecular))
        , mEmission(new osg::Uniform("material.emission", mConfig.mEmission))
        , mShininess(new osg::Uniform("material.shininess", mConfig.mShininess))
        , mEmissiveMult(new osg::Uniform("material.emissiveMult", mConfig.mEmissiveMult))
        , mSpecularStrength(new osg::Uniform("material.specStrength", mConfig.mSpecularStrength))
        , mVertexColorMode(new osg::Uniform("material.vertexColorMode", static_cast<int>(mConfig.mVertexColorMode)))
    {
    }

    Material::Material(const Material& other, const osg::CopyOp& copyop)
        : osg::StateAttribute(other, copyop)
        , mConfig(other.mConfig)
        , mDiffuse(new osg::Uniform("material.diffuse", mConfig.mDiffuse))
        , mAmbient(new osg::Uniform("material.ambient", mConfig.mAmbient))
        , mSpecular(new osg::Uniform("material.specular", mConfig.mSpecular))
        , mEmission(new osg::Uniform("material.emission", mConfig.mEmission))
        , mShininess(new osg::Uniform("material.shininess", mConfig.mShininess))
        , mEmissiveMult(new osg::Uniform("material.emissiveMult", mConfig.mEmissiveMult))
        , mSpecularStrength(new osg::Uniform("material.specStrength", mConfig.mSpecularStrength))
        , mVertexColorMode(new osg::Uniform("material.vertexColorMode", static_cast<int>(mConfig.mVertexColorMode)))
    {
    }

    Material::~Material() = default;

    void Material::apply(osg::State& state) const {}

    void Material::setStateSet(osg::StateSet* stateset, osg::StateAttribute::OverrideValue overrideValue) const
    {
        stateset->addUniform(mDiffuse, overrideValue);
        stateset->addUniform(mAmbient, overrideValue);
        stateset->addUniform(mSpecular, overrideValue);
        stateset->addUniform(mEmission, overrideValue);
        stateset->addUniform(mShininess, overrideValue);
        stateset->addUniform(mEmissiveMult, overrideValue);
        stateset->addUniform(mSpecularStrength, overrideValue);
        stateset->addUniform(mVertexColorMode, overrideValue);
    }

    void Material::updateStateSet(osg::StateSet* stateset) const
    {
        auto replace = [&](const osg::ref_ptr<osg::Uniform>& uniform) {
            osg::StateAttribute::OverrideValue overrideValue = osg::StateAttribute::ON;
            if (const osg::StateSet::RefUniformPair* replaced = stateset->getUniformPair(uniform->getName()))
                overrideValue = replaced->second;
            stateset->addUniform(uniform, overrideValue);
        };

        replace(mDiffuse);
        replace(mAmbient);
        replace(mSpecular);
        replace(mEmission);
        replace(mShininess);
        replace(mEmissiveMult);
        replace(mSpecularStrength);
        replace(mVertexColorMode);
    }

    int Material::compare(const StateAttribute& sa) const
    {
        COMPARE_StateAttribute_Types(Material, sa);
        COMPARE_StateAttribute_Parameter(mConfig.mDiffuse);
        COMPARE_StateAttribute_Parameter(mConfig.mAmbient);
        COMPARE_StateAttribute_Parameter(mConfig.mSpecular);
        COMPARE_StateAttribute_Parameter(mConfig.mEmission);
        COMPARE_StateAttribute_Parameter(mConfig.mShininess);
        COMPARE_StateAttribute_Parameter(mConfig.mEmissiveMult);
        COMPARE_StateAttribute_Parameter(mConfig.mSpecularStrength);
        COMPARE_StateAttribute_Parameter(mConfig.mVertexColorMode);

        return 0;
    }

    bool Material::operator==(const Material& other) const
    {
        return (mConfig.mDiffuse == other.mConfig.mDiffuse && mConfig.mAmbient == other.mConfig.mAmbient
            && mConfig.mSpecular == other.mConfig.mSpecular && mConfig.mEmission == other.mConfig.mEmission
            && mConfig.mShininess == other.mConfig.mShininess && mConfig.mEmissiveMult == other.mConfig.mEmissiveMult
            && mConfig.mSpecularStrength == other.mConfig.mSpecularStrength
            && mConfig.mVertexColorMode == other.mConfig.mVertexColorMode);
    }

    void Material::setDiffuse(const osg::Vec4f& diffuse)
    {
        mConfig.mDiffuse = diffuse;
        mDiffuse->set(diffuse);
    }

    void Material::setAmbient(const osg::Vec4f& ambient)
    {
        mConfig.mAmbient = ambient;
        mAmbient->set(ambient);
    }

    void Material::setSpecular(const osg::Vec4f& specular)
    {
        mConfig.mSpecular = specular;
        mSpecular->set(specular);
    }

    void Material::setEmission(const osg::Vec4f& emission)
    {
        mConfig.mEmission = emission;
        mEmission->set(emission);
    }

    void Material::setShininess(float shininess)
    {
        mConfig.mShininess = shininess;
        mShininess->set(shininess);
    }

    void Material::setEmissiveMultiplier(float mult)
    {
        mConfig.mEmissiveMult = mult;
        mEmissiveMult->set(mult);
    }

    void Material::setSpecularStrength(float strength)
    {
        mConfig.mSpecularStrength = strength;
        mSpecularStrength->set(strength);
    }

    void Material::setAlpha(float alpha)
    {
        float clamped = std::clamp(alpha, 0.f, 1.f);
        mConfig.mDiffuse[3] = clamped;
        mConfig.mAmbient[3] = clamped;
        mConfig.mSpecular[3] = clamped;
        mConfig.mEmission[3] = clamped;
        mDiffuse->set(mConfig.mDiffuse);
        mAmbient->set(mConfig.mAmbient);
        mSpecular->set(mConfig.mSpecular);
        mEmission->set(mConfig.mEmission);
    }

    void Material::setVertexColorMode(VertexColorModes mode)
    {
        mConfig.mVertexColorMode = mode;
        mVertexColorMode->set(static_cast<int>(mode));
    }

}