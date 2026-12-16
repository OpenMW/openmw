#include <components/fg/ctl.hpp>
#include <components/fg/egm.hpp>
#include <components/fg/shape.hpp>

#include <gtest/gtest.h>

#include <vector>

namespace Fg
{
    namespace
    {
        Egm makeEgm()
        {
            Egm egm;
            egm.mNumVertices = 2;
            egm.mSymMorphModes = { { { 1, 2, 3 }, { 4, 5, 6 } } };
            egm.mAsymMorphModes = { { { 1, 0, 0 }, { 0, 1, 0 } } };
            return egm;
        }

        osg::ref_ptr<osg::Vec3Array> makeVertices(const std::vector<osg::Vec3f>& vertices)
        {
            return new osg::Vec3Array(vertices.begin(), vertices.end());
        }

        TEST(FgShapeTest, shouldAddRaceAndNpcCoefficients)
        {
            EXPECT_EQ(addCoefficients({ 1, 2 }, { 3 }), (std::vector<float>{ 4, 2 }));
            EXPECT_EQ(addCoefficients({}, { 3 }), (std::vector<float>{ 3 }));
        }

        TEST(FgShapeTest, shouldAddModes)
        {
            osg::ref_ptr<osg::Vec3Array> vertices = makeVertices({ { 0, 0, 0 }, { 1, 1, 1 } });
            EXPECT_TRUE(morphVertices(*vertices, makeEgm(), { 2 }, { 3 }));
            EXPECT_EQ((*vertices)[0], osg::Vec3f(5, 4, 6));
            EXPECT_EQ((*vertices)[1], osg::Vec3f(9, 14, 13));
        }

        TEST(FgShapeTest, shouldNotMorphMoreVerticesThanTheEgmHas)
        {
            osg::ref_ptr<osg::Vec3Array> vertices = makeVertices({ { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } });
            EXPECT_FALSE(morphVertices(*vertices, makeEgm(), { 1 }, { 1 }));
            EXPECT_EQ((*vertices)[0], osg::Vec3f(0, 0, 0));
        }

        TEST(FgShapeTest, ageShouldBeLinearInTheCoefficients)
        {
            Ctl ctl;
            ctl.mRaceGroups[Ctl::RaceGroup_All].mAgeShape = { .mCoefficients = { 1, 2 }, .mOffset = 3 };
            EXPECT_EQ(getAge(ctl, { 10, 100 }), 213.f);
            EXPECT_EQ(getAge(ctl, {}), 3.f);
        }
    }
}
