#include "material.hpp"

#include <osg/State>
#include <osg/StateSet>
#include <osg/Uniform>
namespace SceneUtil
{
    Material::Material(const MaterialConfig& config)
        : osg::StateAttribute()
        , mConfig(config)
    {
    }

    Material::Material(const Material& other, const osg::CopyOp& copyop)
        : osg::StateAttribute(other, copyop)
        , mConfig(other.mConfig)
    {
    }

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

}